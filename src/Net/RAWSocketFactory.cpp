#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "Data/SyncLinkedList.h"
#include "Manage/HiResClock.h"
#include "Net/RAWSocketFactory.h"
#include "Sync/MutexUsage.h"
#include "Sync/SimpleThread.h"
#include <errno.h>

#ifndef ESHUTDOWN
#define ESHUTDOWN ENOTCONN
#endif

struct Net::RAWSocketFactory::Datagram
{
	UInt32 ip;
	UInt16 port;
	UIntOS size;
	UInt8 data[1];
};

struct Net::RAWSocketFactory::UDPState
{
	UIntOS id;
	Bool stopped;
	Bool bound;
	Bool connected;
	Bool broadcast;
	UInt16 localPort;
	UInt32 remoteIP;
	UInt16 remotePort;
	Data::Duration timeout;
	Data::SyncLinkedList queue;
	UDPState(UIntOS id) : id(id), stopped(false), bound(false), connected(false), broadcast(false), localPort(0), remoteIP(0), remotePort(0), timeout(0) {}
};

void __stdcall Net::RAWSocketFactory::ReceiveThread(NN<Sync::Thread> thread)
{
	NN<Net::RAWSocketFactory> me = thread->GetUserObj().GetNN<Net::RAWSocketFactory>();
	while (!thread->IsStopping())
	{
		Net::RAWIPv4Interface::Result result;
		Int32 interfaceError = 0;
		{
			Sync::MutexUsage usage(me->interfaceMut);
			result = me->iface.Poll(0);
			if (result == Net::RAWIPv4Interface::Result::IOError)
				interfaceError = me->iface.GetLastError();
		}
		if (result == Net::RAWIPv4Interface::Result::IOError)
		{
			Sync::MutexUsage usage(me->stateMut);
			me->lastError = interfaceError;
			if (me->lastError == 0) me->lastError = EIO;
			me->ready = false;
			break;
		}
		if (result == Net::RAWIPv4Interface::Result::Idle || result == Net::RAWIPv4Interface::Result::NotReady)
			thread->Wait(5);
	}
}

void __stdcall Net::RAWSocketFactory::OnUDP(AnyType obj, UInt32 sourceIP, UInt16 sourcePort, UInt32 destinationIP, UInt16 destinationPort, Data::ByteArrayR payload)
{
	NN<Net::RAWSocketFactory> me = obj.GetNN<Net::RAWSocketFactory>();
	Sync::MutexUsage usage(me->stateMut);
	me->DeliverLocked(sourceIP, sourcePort, destinationPort, payload);
}

void Net::RAWSocketFactory::DeliverLocked(UInt32 sourceIP, UInt16 sourcePort, UInt16 destinationPort, Data::ByteArrayR payload)
{
	for (UIntOS i = 0; i < this->sockets.GetCount(); i++)
	{
		NN<UDPState> s = this->sockets.GetItemNoCheck(i);
		if (!s->stopped && s->bound && s->localPort == destinationPort &&
			(!s->connected || (s->remoteIP == sourceIP && s->remotePort == sourcePort)))
		{
			if (s->queue.GetCount() >= 128)
			{
				this->lastError = ENOBUFS;
				return;
			}
			Datagram *packet = (Datagram*)MAlloc(sizeof(Datagram) + payload.GetSize());
			packet->ip = sourceIP;
			packet->port = sourcePort;
			packet->size = payload.GetSize();
			MemCopyNO(packet->data, payload.Arr().Ptr(), payload.GetSize());
			s->queue.Put(packet);
			return;
		}
	}
}

Net::RAWSocketFactory::RAWSocketFactory(NN<Net::SocketFactory> transport, UIntOS ifIndex, UnsafeArray<const UInt8> mac, UIntOS mtu) :
	Net::SocketFactory(true), iface(transport, ifIndex, mac, mtu, OnUDP, this), thread(ReceiveThread, this, CSTR("RAWSocket"))
{
	this->ip = 0;
	this->broadcastIP = 0;
	this->nextPort = 49152;
	this->nextSocketId = 1;
	this->ready = !this->iface.IsError();
	this->lastError = this->ready ? 0 : this->iface.GetLastError();
	if (!this->ready && this->lastError == 0) this->lastError = EINVAL;
	if (this->ready && !this->thread.Start())
	{
		this->ready = false;
		this->lastError = EIO;
	}
}

Net::RAWSocketFactory::~RAWSocketFactory()
{
	this->ReloadDNS();
	this->thread.Stop();
	for (UIntOS i = 0; i < this->sockets.GetCount(); i++)
	{
		NN<UDPState> s = this->sockets.GetItemNoCheck(i);
		NN<Datagram> packet;
		while (s->queue.Get().GetOpt<Datagram>().SetTo(packet))
			MemFreeNN(packet);
		s.Delete();
	}
}

Bool Net::RAWSocketFactory::IsError()
{
	Sync::MutexUsage usage(this->stateMut);
	return !this->ready;
}

Bool Net::RAWSocketFactory::SetStaticAddress(UInt32 ip, UInt32 netmask, UInt32 gateway)
{
	Sync::MutexUsage ifaceUsage(this->interfaceMut);
	Sync::MutexUsage usage(this->stateMut);
	if (!this->ready) { this->lastError = EIO; return false; }
	if (this->sockets.GetCount() != 0)
	{
		this->lastError = EBUSY;
		return false;
	}
	if (!this->iface.SetStaticAddress(ip, netmask, gateway))
	{
		this->lastError = EINVAL;
		return false;
	}
	this->ip = ip;
	this->broadcastIP = ip | ~netmask;
	this->lastError = 0;
	this->thread.Notify();
	return true;
}

void Net::RAWSocketFactory::SetError(Int32 err)
{
	Sync::MutexUsage usage(this->stateMut);
	this->lastError = err;
}

Optional<Net::RAWSocketFactory::UDPState> Net::RAWSocketFactory::FindLocked(NN<Socket> socket)
{
	for (UIntOS i = 0; i < this->sockets.GetCount(); i++)
	{
		NN<UDPState> s = this->sockets.GetItemNoCheck(i);
		if (s->id == (UIntOS)socket.Ptr())
		{
			if (s->stopped) { this->lastError = ESHUTDOWN; return nullptr; }
			return s;
		}
	}
	this->lastError = EBADF;
	return nullptr;
}

Bool Net::RAWSocketFactory::BindLocked(NN<UDPState> state, UInt32 ip, UInt16 port)
{
	if (state->bound || (ip != 0 && ip != this->ip))
	{
		this->lastError = EINVAL;
		return false;
	}
	for (UInt32 attempt = 0; attempt < 16384; attempt++)
	{
		UInt16 candidate = port;
		if (candidate == 0)
		{
			candidate = this->nextPort;
			this->nextPort = candidate == 65535 ? 49152 : (UInt16)(candidate + 1);
		}
		Bool used = false;
		for (UIntOS i = 0; i < this->sockets.GetCount(); i++)
		{
			NN<UDPState> s = this->sockets.GetItemNoCheck(i);
			if (s->bound && s->localPort == candidate)
			{
				used = true;
				break;
			}
		}
		if (!used)
		{
			state->localPort = candidate;
			state->bound = true;
			return true;
		}
		if (port != 0) break;
	}
	this->lastError = EADDRINUSE;
	return false;
}

Optional<Socket> Net::RAWSocketFactory::CreateTCPSocketv4() { this->SetError(ENOTSUP); return nullptr; }
Optional<Socket> Net::RAWSocketFactory::CreateTCPSocketv6() { this->SetError(ENOTSUP); return nullptr; }
Optional<Socket> Net::RAWSocketFactory::CreateUDPSocketv4()
{
	Sync::MutexUsage usage(this->stateMut);
	if (!this->ready || this->ip == 0) { this->lastError = ENETDOWN; return nullptr; }
	if (this->nextSocketId == 0) { this->lastError = EMFILE; return nullptr; }
	UIntOS id = this->nextSocketId++;
	NN<UDPState> state;
	NEW_CLASSNN(state, UDPState(id));
	this->sockets.Add(state);
	return (Socket*)id;
}
Optional<Socket> Net::RAWSocketFactory::CreateUDPSocketv6() { this->SetError(ENOTSUP); return nullptr; }
Optional<Socket> Net::RAWSocketFactory::CreateICMPIPv4Socket(UInt32 ip) { this->SetError(ENOTSUP); return nullptr; }
Optional<Socket> Net::RAWSocketFactory::CreateUDPRAWv4Socket(UInt32 ip) { this->SetError(ENOTSUP); return nullptr; }
Optional<Socket> Net::RAWSocketFactory::CreateRAWIPv4Socket(UInt32 ip) { this->SetError(ENOTSUP); return nullptr; }
Optional<Socket> Net::RAWSocketFactory::CreateARPSocket() { this->SetError(ENOTSUP); return nullptr; }
Optional<Socket> Net::RAWSocketFactory::CreateRAWSocket() { this->SetError(ENOTSUP); return nullptr; }

void Net::RAWSocketFactory::DestroySocket(NN<Socket> socket)
{
	Sync::MutexUsage usage(this->stateMut);
	for (UIntOS i = 0; i < this->sockets.GetCount(); i++)
	{
		NN<UDPState> s = this->sockets.GetItemNoCheck(i);
		if (s->id == (UIntOS)socket.Ptr())
		{
			this->sockets.RemoveAt(i);
			NN<Datagram> packet;
			while (s->queue.Get().GetOpt<Datagram>().SetTo(packet))
				MemFreeNN(packet);
			s.Delete();
			return;
		}
	}
	this->lastError = EBADF;
}

Bool Net::RAWSocketFactory::SocketBindv4(NN<Socket> socket, UInt32 ip, UInt16 port)
{
	Sync::MutexUsage usage(this->stateMut);
	NN<UDPState> s;
	return this->FindLocked(socket).SetTo(s) && this->BindLocked(s, ip, port);
}
Bool Net::RAWSocketFactory::SocketBind(NN<Socket> socket, Optional<const Net::SocketUtil::AddressInfo> addr, UInt16 port)
{
	NN<const Net::SocketUtil::AddressInfo> a;
	if (!addr.SetTo(a)) return this->SocketBindv4(socket, 0, port);
	if (a->addrType != Net::AddrType::IPv4) { this->SetError(EAFNOSUPPORT); return false; }
	return this->SocketBindv4(socket, ReadNUInt32(a->addr), port);
}
Bool Net::RAWSocketFactory::SocketBindRAWIf(NN<Socket> socket, UIntOS ifIndex) { this->SetError(ENOTSUP); return false; }
Bool Net::RAWSocketFactory::SocketListen(NN<Socket> socket) { this->SetError(ENOTSUP); return false; }
Optional<Socket> Net::RAWSocketFactory::SocketAccept(NN<Socket> socket) { this->SetError(ENOTSUP); return nullptr; }
Int32 Net::RAWSocketFactory::SocketGetLastError() { Sync::MutexUsage usage(this->stateMut); return this->lastError; }
Bool Net::RAWSocketFactory::GetRemoteAddr(NN<Socket> socket, NN<Net::SocketUtil::AddressInfo> addr, OptOut<UInt16> port)
{
	Sync::MutexUsage usage(this->stateMut);
	NN<UDPState> s;
	if (!this->FindLocked(socket).SetTo(s)) return false;
	if (!s->connected) { this->lastError = ENOTCONN; return false; }
	Net::SocketUtil::SetAddrInfoV4(addr, s->remoteIP);
	port.Set(s->remotePort);
	return true;
}
Bool Net::RAWSocketFactory::GetLocalAddr(NN<Socket> socket, NN<Net::SocketUtil::AddressInfo> addr, OptOut<UInt16> port)
{
	Sync::MutexUsage usage(this->stateMut);
	NN<UDPState> s;
	if (!this->FindLocked(socket).SetTo(s)) return false;
	Net::SocketUtil::SetAddrInfoV4(addr, s->bound ? this->ip : 0);
	port.Set(s->localPort);
	return true;
}
IntOS Net::RAWSocketFactory::SocketGetFD(NN<Socket> socket) { this->SetError(ENOTSUP); return -1; }

Bool Net::RAWSocketFactory::SocketWait(NN<Socket> socket, Data::Duration dur)
{
	if (dur.IsNegative()) { this->SetError(EINVAL); return false; }
	Int64 start;
	if (!Manage::HiResClock::GetMonotonicTimeNS(start)) { this->SetError(EIO); return false; }
	while (true)
	{
		NN<UDPState> s;
		{
			Sync::MutexUsage usage(this->stateMut);
			if (!this->FindLocked(socket).SetTo(s)) return false;
			if (s->queue.HasItems()) return true;
			if (!this->ready) { this->lastError = EIO; return false; }
		}
		Int64 now;
		if (!Manage::HiResClock::GetMonotonicTimeNS(now)) { this->SetError(EIO); return false; }
		Int64 elapsedMS = (now - start) / 1000000;
		Int64 limit = dur.GetTotalMS();
		if (elapsedMS >= limit) return false;
		Int64 wait = limit - elapsedMS;
		Sync::SimpleThread::Sleep((UInt32)(wait > 10 ? 10 : wait));
	}
}

void Net::RAWSocketFactory::SetDontLinger(NN<Socket> socket, Bool val) { this->SetError(ENOTSUP); }
void Net::RAWSocketFactory::SetLinger(NN<Socket> socket, UInt32 ms) { this->SetError(ENOTSUP); }
void Net::RAWSocketFactory::SetRecvBuffSize(NN<Socket> socket, Int32 buffSize) { this->SetError(ENOTSUP); }
void Net::RAWSocketFactory::SetNoDelay(NN<Socket> socket, Bool val) { this->SetError(ENOTSUP); }
void Net::RAWSocketFactory::SetRecvTimeout(NN<Socket> socket, Data::Duration timeout)
{
	Sync::MutexUsage usage(this->stateMut);
	NN<UDPState> s;
	if (!this->FindLocked(socket).SetTo(s)) return;
	if (timeout.IsNegative()) { this->lastError = EINVAL; return; }
	s->timeout = timeout;
}
void Net::RAWSocketFactory::SetReuseAddr(NN<Socket> socket, Bool val) { if (val) this->SetError(ENOTSUP); }
void Net::RAWSocketFactory::SetIPv4TTL(NN<Socket> socket, Int32 ttl) { this->SetError(ENOTSUP); }
void Net::RAWSocketFactory::SetBroadcast(NN<Socket> socket, Bool val)
{
	Sync::MutexUsage usage(this->stateMut);
	NN<UDPState> s;
	if (this->FindLocked(socket).SetTo(s)) s->broadcast = val;
}
void Net::RAWSocketFactory::AddIPMembership(NN<Socket> socket, UInt32 ip) { this->SetError(ENOTSUP); }

UIntOS Net::RAWSocketFactory::SendData(NN<Socket> socket, UnsafeArray<const UInt8> buff, UIntOS buffSize, OptOut<ErrorType> et)
{
	Net::SocketUtil::AddressInfo addr;
	UInt16 port;
	if (!this->GetRemoteAddr(socket, addr, port)) { et.Set(ET_UNKNOWN); return 0; }
	Bool sent;
	UIntOS size = this->SendUDPInternal(socket, buff, buffSize, addr, port, sent);
	et.Set(sent ? ET_NO_ERROR : ET_UNKNOWN);
	return size;
}
UIntOS Net::RAWSocketFactory::ReceiveData(NN<Socket> socket, UnsafeArray<UInt8> buff, UIntOS buffSize, OptOut<ErrorType> et)
{
	Net::SocketUtil::AddressInfo addr;
	UInt16 port;
	return this->UDPReceive(socket, buff, buffSize, addr, port, et);
}
Optional<Net::SocketRecvSess> Net::RAWSocketFactory::BeginReceiveData(NN<Socket> socket, UnsafeArray<UInt8> buff, UIntOS buffSize, NN<Sync::Event> evt, OptOut<ErrorType> et) { this->SetError(ENOTSUP); et.Set(ET_UNKNOWN); return nullptr; }
UIntOS Net::RAWSocketFactory::EndReceiveData(NN<SocketRecvSess> reqData, Bool toWait, OutParam<Bool> incomplete) { this->SetError(ENOTSUP); incomplete.Set(false); return 0; }
void Net::RAWSocketFactory::CancelReceiveData(NN<SocketRecvSess> reqData) { this->SetError(ENOTSUP); }

UIntOS Net::RAWSocketFactory::UDPReceive(NN<Socket> socket, UnsafeArray<UInt8> buff, UIntOS buffSize, NN<Net::SocketUtil::AddressInfo> addr, OutParam<UInt16> port, OptOut<ErrorType> et)
{
	Int64 start;
	if (!Manage::HiResClock::GetMonotonicTimeNS(start)) { this->SetError(EIO); et.Set(ET_UNKNOWN); return 0; }
	while (true)
	{
		NN<UDPState> s;
		Int64 timeout;
		{
			Sync::MutexUsage usage(this->stateMut);
			if (!this->FindLocked(socket).SetTo(s)) { et.Set(ET_SHUTDOWN); return 0; }
			if (!this->ready) { this->lastError = EIO; et.Set(ET_UNKNOWN); return 0; }
			if (!s->bound && !this->BindLocked(s, 0, 0)) { et.Set(ET_UNKNOWN); return 0; }
			NN<Datagram> packet;
			if (s->queue.Get().GetOpt<Datagram>().SetTo(packet))
			{
				Net::SocketUtil::SetAddrInfoV4(addr, packet->ip);
				port.Set(packet->port);
				UIntOS count = packet->size < buffSize ? packet->size : buffSize;
				MemCopyNO(buff.Ptr(), packet->data, count);
				MemFreeNN(packet);
				et.Set(ET_NO_ERROR);
				return count;
			}
			timeout = s->timeout.GetTotalMS();
		}
		if (timeout > 0)
		{
			Int64 now;
			if (!Manage::HiResClock::GetMonotonicTimeNS(now)) { this->SetError(EIO); et.Set(ET_UNKNOWN); return 0; }
			if ((now - start) / 1000000 >= timeout) { this->SetError(EAGAIN); et.Set(ET_UNKNOWN); return 0; }
		}
		Sync::SimpleThread::Sleep(10);
	}
}

UIntOS Net::RAWSocketFactory::SendTo(NN<Socket> socket, UnsafeArray<const UInt8> buff, UIntOS buffSize, NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port)
{
	Bool sent;
	return this->SendUDPInternal(socket, buff, buffSize, addr, port, sent);
}

UIntOS Net::RAWSocketFactory::SendUDPInternal(NN<Socket> socket, UnsafeArray<const UInt8> buff, UIntOS buffSize, NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, OutParam<Bool> sent)
{
	sent.Set(false);
	if (addr->addrType != Net::AddrType::IPv4) { this->SetError(EAFNOSUPPORT); return 0; }
	UInt32 target = ReadNUInt32(addr->addr);
	UInt16 localPort;
	{
		Sync::MutexUsage usage(this->stateMut);
		NN<UDPState> s;
		if (!this->FindLocked(socket).SetTo(s)) return 0;
		if (!this->ready) { this->lastError = ENETDOWN; return 0; }
		if ((target == 0xffffffff || target == this->broadcastIP) && !s->broadcast) { this->lastError = EACCES; return 0; }
		if (!s->bound && !this->BindLocked(s, 0, 0)) return 0;
		localPort = s->localPort;
		if (port == 0) { this->lastError = EINVAL; return 0; }
		if (target == this->ip)
		{
			if (buffSize > 65507) { this->lastError = EMSGSIZE; return 0; }
			this->lastError = 0;
			this->DeliverLocked(this->ip, localPort, port, Data::ByteArrayR(buff, buffSize));
			sent.Set(true);
			return buffSize;
		}
	}
	Int64 start;
	if (!Manage::HiResClock::GetMonotonicTimeNS(start)) { this->SetError(EIO); return 0; }
	while (true)
	{
		Net::RAWIPv4Interface::Result r;
		Int32 interfaceError;
		{
			Sync::MutexUsage usage(this->interfaceMut);
			Sync::MutexUsage stateUsage(this->stateMut);
			NN<UDPState> s;
			if (!this->FindLocked(socket).SetTo(s)) return 0;
			if (!this->ready) { this->lastError = ENETDOWN; return 0; }
			r = this->iface.SendUDP(target, localPort, port, Data::ByteArrayR(buff, buffSize));
			interfaceError = this->iface.GetLastError();
		}
		if (r == Net::RAWIPv4Interface::Result::OK) { this->SetError(0); sent.Set(true); return buffSize; }
		if (r != Net::RAWIPv4Interface::Result::PendingARP)
		{
			Int32 err = r == Net::RAWIPv4Interface::Result::NoRoute ? ENETUNREACH :
				r == Net::RAWIPv4Interface::Result::PacketTooLarge ? EMSGSIZE :
				r == Net::RAWIPv4Interface::Result::InvalidArgument ? EINVAL :
				r == Net::RAWIPv4Interface::Result::IOError && interfaceError != 0 ? interfaceError : EIO;
			this->SetError(err);
			return 0;
		}
		Int64 now;
		if (!Manage::HiResClock::GetMonotonicTimeNS(now)) { this->SetError(EIO); return 0; }
		if (now - start >= 3000000000LL) { this->SetError(EHOSTUNREACH); return 0; }
		{
			Sync::MutexUsage usage(this->stateMut);
			NN<UDPState> s;
			if (!this->FindLocked(socket).SetTo(s)) return 0;
			if (!this->ready) { this->lastError = ENETDOWN; return 0; }
		}
		Sync::SimpleThread::Sleep(5);
	}
}
UIntOS Net::RAWSocketFactory::SendToIF(NN<Socket> socket, UnsafeArray<const UInt8> buff, UIntOS buffSize, UnsafeArray<const UTF8Char> ifName) { this->SetError(ENOTSUP); return 0; }
Bool Net::RAWSocketFactory::IcmpSendEcho2(NN<const Net::SocketUtil::AddressInfo> addr, OutParam<UInt32> respTime_us, OutParam<UInt32> ttl) { this->SetError(ENOTSUP); return false; }
Bool Net::RAWSocketFactory::Connect(NN<Socket> socket, UInt32 ip, UInt16 port, Data::Duration timeout)
{
	if (ip == 0 || port == 0) { this->SetError(EINVAL); return false; }
	Sync::MutexUsage usage(this->stateMut);
	NN<UDPState> s;
	if (!this->FindLocked(socket).SetTo(s)) return false;
	if (!s->bound && !this->BindLocked(s, 0, 0)) return false;
	s->connected = true;
	s->remoteIP = ip;
	s->remotePort = port;
	return true;
}
Bool Net::RAWSocketFactory::Connect(NN<Socket> socket, NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, Data::Duration timeout)
{
	if (addr->addrType != Net::AddrType::IPv4) { this->SetError(EAFNOSUPPORT); return false; }
	return this->Connect(socket, ReadNUInt32(addr->addr), port, timeout);
}
void Net::RAWSocketFactory::ShutdownSend(NN<Socket> socket) { this->SetError(ENOTSUP); }
void Net::RAWSocketFactory::ShutdownSocket(NN<Socket> socket)
{
	Sync::MutexUsage usage(this->stateMut);
	NN<UDPState> s;
	if (!this->FindLocked(socket).SetTo(s)) return;
	s->stopped = true;
	NN<Datagram> packet;
	while (s->queue.Get().GetOpt<Datagram>().SetTo(packet))
		MemFreeNN(packet);
}
Bool Net::RAWSocketFactory::SocketGetReadBuff(NN<Socket> socket, OutParam<UInt32> size)
{
	Sync::MutexUsage usage(this->stateMut);
	NN<UDPState> s;
	if (!this->FindLocked(socket).SetTo(s)) return false;
	NN<Datagram> p;
	size.Set(s->queue.GetNoRemove().GetOpt<Datagram>().SetTo(p) ? (UInt32)p->size : 0);
	return true;
}
Bool Net::RAWSocketFactory::DNSResolveIPDef(UnsafeArray<const Char> host, NN<Net::SocketUtil::AddressInfo> addr) { this->SetError(ENOTSUP); return false; }
Bool Net::RAWSocketFactory::GetDefDNS(NN<Net::SocketUtil::AddressInfo> addr) { this->SetError(ENOTSUP); return false; }
UIntOS Net::RAWSocketFactory::GetDNSList(NN<Data::ArrayListNative<UInt32>> dnsList) { this->SetError(ENOTSUP); return 0; }
Bool Net::RAWSocketFactory::LoadHosts(NN<Net::DNSHandler> dnsHdlr) { this->SetError(ENOTSUP); return false; }
Bool Net::RAWSocketFactory::ARPAddRecord(UIntOS ifIndex, UnsafeArray<const UInt8> hwAddr, UInt32 ipv4) { this->SetError(ENOTSUP); return false; }
UIntOS Net::RAWSocketFactory::GetConnInfoList(NN<Data::ArrayListNN<Net::ConnectionInfo>> connInfoList) { this->SetError(ENOTSUP); return 0; }
Bool Net::RAWSocketFactory::GetIPInfo(NN<IPInfo> info) { this->SetError(ENOTSUP); return false; }
Bool Net::RAWSocketFactory::GetTCPInfo(NN<TCPInfo> info) { this->SetError(ENOTSUP); return false; }
Bool Net::RAWSocketFactory::GetUDPInfo(NN<UDPInfo> info) { this->SetError(ENOTSUP); return false; }
UIntOS Net::RAWSocketFactory::QueryPortInfos(NN<Data::ArrayListNN<PortInfo>> portInfoList, ProtocolType protoType, UInt16 procId) { this->SetError(ENOTSUP); return 0; }
void Net::RAWSocketFactory::FreePortInfos(NN<Data::ArrayListNN<PortInfo>> portInfoList) { this->SetError(ENOTSUP); }
UIntOS Net::RAWSocketFactory::QueryPortInfos2(NN<Data::ArrayListNN<PortInfo3>> portInfoList, ProtocolType protoType, UInt16 procId) { this->SetError(ENOTSUP); return 0; }
void Net::RAWSocketFactory::FreePortInfos2(NN<Data::ArrayListNN<PortInfo3>> portInfoList) { this->SetError(ENOTSUP); }
