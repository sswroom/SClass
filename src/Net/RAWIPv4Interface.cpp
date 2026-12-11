#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "Manage/HiResClock.h"
#include "Net/RAWIPv4Interface.h"

Net::RAWIPv4Interface::RAWIPv4Interface(NN<Net::SocketFactory> sockf, UIntOS ifIndex, UnsafeArray<const UInt8> mac, UIntOS mtu, UDPHandler udpHandler, AnyType userObj) :
	sockf(sockf), socket(nullptr), stack(mac, 0, 0)
{
	MemCopyNO(this->mac, mac.Ptr(), 6);
	this->ip = 0;
	this->netmask = 0;
	this->gateway = 0;
	this->mtu = mtu;
	this->lastError = 0;
	this->initStatus = InitStatus::InvalidArgument;
	this->udpHandler = udpHandler;
	this->userObj = userObj;
	this->ClearARP();
	if (ifIndex == 0 || mtu < 68 || mtu > 65535 || (mac[0] & 1) != 0 ||
		(mac[0] | mac[1] | mac[2] | mac[3] | mac[4] | mac[5]) == 0)
		return;
	NN<Socket> s;
	if (!sockf->CreateRAWSocket().SetTo(s))
	{
		this->initStatus = InitStatus::SocketCreateFailed;
		this->lastError = sockf->SocketGetLastError();
		return;
	}
	if (!sockf->SocketBindRAWIf(s, ifIndex))
	{
		this->initStatus = InitStatus::InterfaceBindFailed;
		this->lastError = sockf->SocketGetLastError();
		sockf->DestroySocket(s);
		return;
	}
	this->socket = s;
	this->initStatus = InitStatus::OK;
}

Net::RAWIPv4Interface::~RAWIPv4Interface()
{
	NN<Socket> s;
	if (this->socket.SetTo(s))
		this->sockf->DestroySocket(s);
}

Bool Net::RAWIPv4Interface::IsError() const
{
	return this->socket.IsNull();
}

Net::RAWIPv4Interface::InitStatus Net::RAWIPv4Interface::GetInitStatus() const
{
	return this->initStatus;
}

Int32 Net::RAWIPv4Interface::GetLastError() const
{
	return this->lastError;
}

void Net::RAWIPv4Interface::ClearARP()
{
	MemClear(this->arp, sizeof(this->arp));
}

Bool Net::RAWIPv4Interface::ValidHost(UInt32 addr) const
{
	UInt32 first = ReadMUInt32(&addr) >> 24;
	return first != 0 && first != 127 && first < 224 && addr != (this->ip & this->netmask) &&
		addr != (this->ip | ~this->netmask);
}

Bool Net::RAWIPv4Interface::SetStaticAddress(UInt32 ip, UInt32 netmask, UInt32 gateway)
{
	if (!IsStaticAddressValid(ip, netmask, gateway))
		return false;
	this->ip = ip;
	this->netmask = netmask;
	this->gateway = gateway;
	this->stack.SetAddress(ip, netmask);
	this->ClearARP();
	return true;
}

Bool Net::RAWIPv4Interface::IsStaticAddressValid(UInt32 ip, UInt32 netmask, UInt32 gateway)
{
	UInt32 m = ReadMUInt32(&netmask);
	UInt32 host = ReadMUInt32(&ip);
	if (m == 0 || m > 0xfffffffc || ((~m & (~m + 1)) != 0) ||
		(host >> 24) == 0 || (host >> 24) == 127 || (host >> 24) >= 224 ||
		(host & ~m) == 0 || (host & ~m) == ~m)
		return false;
	UInt32 gw = ReadMUInt32(&gateway);
	if (gateway != 0 && ((gw >> 24) == 0 || (gw >> 24) == 127 || (gw >> 24) >= 224 ||
		(gw & m) != (host & m) || (gw & ~m) == 0 ||
		(gw & ~m) == ~m || gw == host))
		return false;
	return true;
}

Bool Net::RAWIPv4Interface::SendFrame(Data::ByteArrayR frame)
{
	NN<Socket> s;
	if (!this->socket.SetTo(s))
		return false;
	Net::SocketFactory::ErrorType err;
	if (this->sockf->SendData(s, frame.Arr(), frame.GetSize(), err) != frame.GetSize())
	{
		this->lastError = this->sockf->SocketGetLastError();
		return false;
	}
	return true;
}

Net::RAWIPv4Interface::Result Net::RAWIPv4Interface::Poll(Data::Duration timeout)
{
	NN<Socket> s;
	if (!this->socket.SetTo(s) || this->ip == 0)
		return Result::NotReady;
	if (timeout.IsNegative())
		return Result::InvalidArgument;
	if (!this->sockf->SocketWait(s, timeout))
		return Result::Idle;
	UnsafeArray<UInt8> frame = MemAllocArr(UInt8, 65550);
	UnsafeArray<UInt8> reply = MemAllocArr(UInt8, 65550);
	Net::SocketFactory::ErrorType err;
	UIntOS size = this->sockf->ReceiveData(s, frame, 65550, err);
	if (size == 0)
	{
		this->lastError = this->sockf->SocketGetLastError();
		MemFreeArr(reply);
		MemFreeArr(frame);
		return Result::IOError;
	}
	Net::RAWIPv4Stack::FrameInfo info;
	Net::RAWIPv4Stack::FrameType type = this->stack.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, 65550), info);
	Result ret = Result::OK;
	if (info.replySize && !this->SendFrame(Data::ByteArrayR(reply, info.replySize)))
		ret = Result::IOError;
	if (type == Net::RAWIPv4Stack::FrameType::ARP && size >= 42 &&
		ReadMUInt16(&frame[20]) == 2 && info.destinationIP == this->ip &&
		ReadMUInt32(&frame[32]) == ReadMUInt32(this->mac) &&
		ReadMUInt16(&frame[36]) == ReadMUInt16(&this->mac[4]) &&
		(info.sourceMAC[0] & 1) == 0 &&
		(info.sourceMAC[0] | info.sourceMAC[1] | info.sourceMAC[2] | info.sourceMAC[3] | info.sourceMAC[4] | info.sourceMAC[5]) != 0 &&
		this->ValidHost(info.sourceIP))
	{
		Int64 now;
		if (!Manage::HiResClock::GetMonotonicTimeNS(now))
		{
			MemFreeArr(reply);
			MemFreeArr(frame);
			return Result::IOError;
		}
		now /= 1000;
		for (UIntOS i = 0; i < 32; i++)
		{
			if (this->arp[i].ip == info.sourceIP && !this->arp[i].resolved && this->arp[i].expires > now)
			{
				MemCopyNO(this->arp[i].mac, info.sourceMAC, 6);
				this->arp[i].resolved = true;
				this->arp[i].expires = now + 60000000;
				break;
			}
		}
	}
	if (type == Net::RAWIPv4Stack::FrameType::UDP && this->udpHandler)
		this->udpHandler(this->userObj, info.sourceIP, info.sourcePort, info.destinationIP, info.destinationPort, Data::ByteArrayR(frame + info.payloadOffset, info.payloadSize));
	MemFreeArr(reply);
	MemFreeArr(frame);
	return ret;
}

Net::RAWIPv4Interface::Result Net::RAWIPv4Interface::SendUDP(UInt32 destinationIP, UInt16 sourcePort, UInt16 destinationPort, Data::ByteArrayR payload)
{
	if (this->socket.IsNull() || this->ip == 0)
		return Result::NotReady;
	if (destinationIP == 0 || destinationIP == this->ip || sourcePort == 0 || destinationPort == 0)
		return Result::InvalidArgument;
	if (payload.GetSize() > this->mtu - 28 || payload.GetSize() > 65507)
		return Result::PacketTooLarge;
	UInt8 destMAC[6];
	if (destinationIP == 0xffffffff || destinationIP == (this->ip | ~this->netmask))
	{
		MemFillB(destMAC, 6, 0xff);
	}
	else
	{
		UInt32 first = ReadMUInt32(&destinationIP) >> 24;
		if (first == 0 || first == 127 || first >= 224)
			return Result::InvalidArgument;
		UInt32 nextHop;
		if ((destinationIP & this->netmask) == (this->ip & this->netmask))
		{
			if (!this->ValidHost(destinationIP))
				return Result::InvalidArgument;
			nextHop = destinationIP;
		}
		else
		{
			if (this->gateway == 0)
				return Result::NoRoute;
			nextHop = this->gateway;
		}
		Int64 now;
		if (!Manage::HiResClock::GetMonotonicTimeNS(now))
			return Result::IOError;
		now /= 1000;
		UIntOS slot = 0;
		Bool found = false;
		for (UIntOS i = 0; i < 32; i++)
		{
			if (this->arp[i].ip == nextHop && this->arp[i].expires > now)
			{
				if (!this->arp[i].resolved)
					return Result::PendingARP;
				slot = i;
				found = true;
				break;
			}
			if (this->arp[i].expires < this->arp[slot].expires)
				slot = i;
		}
		if (!found)
		{
			UInt8 request[42];
			UIntOS size = this->stack.BuildARPRequest(nextHop, Data::ByteArray(request, sizeof(request)));
			if (size == 0 || !this->SendFrame(Data::ByteArrayR(request, size)))
				return Result::IOError;
			this->arp[slot].ip = nextHop;
			this->arp[slot].resolved = false;
			this->arp[slot].expires = now + 1000000;
			return Result::PendingARP;
		}
		MemCopyNO(destMAC, this->arp[slot].mac, 6);
	}
	UIntOS frameSize = 42 + payload.GetSize();
	UnsafeArray<UInt8> frame = MemAllocArr(UInt8, frameSize);
	UIntOS size = this->stack.BuildUDP(destMAC, destinationIP, sourcePort, destinationPort, payload, Data::ByteArray(frame, frameSize));
	Bool sent = size != 0 && this->SendFrame(Data::ByteArrayR(frame, size));
	MemFreeArr(frame);
	return sent ? Result::OK : Result::IOError;
}
