#ifndef _SM_NET_RAWSOCKETFACTORY
#define _SM_NET_RAWSOCKETFACTORY
#include "Data/ArrayListNN.hpp"
#include "Net/RAWIPv4Interface.h"
#include "Sync/Thread.h"

namespace Net
{
	// IPv4 UDP sockets backed by a virtual MAC and a raw Ethernet interface.
	// The transport factory must outlive this object. Close all sockets and
	// stop their users before destroying this factory. SetStaticAddress must
	// be called before creating sockets and cannot change with open sockets.
	// Unsupported operations report ENOTSUP through SocketGetLastError.
	// SendTo blocks up to three seconds for ARP. UDP datagrams are queued
	// per port (up to 128); excess datagrams are dropped with ENOBUFS.
	class RAWSocketFactory : public Net::SocketFactory
	{
	private:
		struct Datagram;
		struct UDPState;
		Sync::Mutex stateMut;
		Sync::Mutex interfaceMut;
		Net::RAWIPv4Interface iface;
		Sync::Thread thread;
		Data::ArrayListNN<UDPState> sockets;
		UInt32 ip;
		UInt32 broadcastIP;
		UInt16 nextPort;
		UIntOS nextSocketId;
		Int32 lastError;
		Bool ready;
		static void __stdcall ReceiveThread(NN<Sync::Thread> thread);
		static void __stdcall OnUDP(AnyType obj, UInt32 sourceIP, UInt16 sourcePort, UInt32 destinationIP, UInt16 destinationPort, Data::ByteArrayR payload);
		void DeliverLocked(UInt32 sourceIP, UInt16 sourcePort, UInt16 destinationPort, Data::ByteArrayR payload);
		Bool BindLocked(NN<UDPState> state, UInt32 ip, UInt16 port);
		Optional<UDPState> FindLocked(NN<Socket> socket);
		void SetError(Int32 err);
		UIntOS SendUDPInternal(NN<Socket> socket, UnsafeArray<const UInt8> buff, UIntOS buffSize, NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, OutParam<Bool> sent);
	public:
		RAWSocketFactory(NN<Net::SocketFactory> transport, UIntOS ifIndex, UnsafeArray<const UInt8> mac, UIntOS mtu);
		virtual ~RAWSocketFactory();
		RAWSocketFactory(const RAWSocketFactory &other) = delete;
		RAWSocketFactory &operator=(const RAWSocketFactory &other) = delete;
		Bool IsError();
		Bool SetStaticAddress(UInt32 ip, UInt32 netmask, UInt32 gateway);

		virtual Optional<Socket> CreateTCPSocketv4();
		virtual Optional<Socket> CreateTCPSocketv6();
		virtual Optional<Socket> CreateUDPSocketv4();
		virtual Optional<Socket> CreateUDPSocketv6();
		virtual Optional<Socket> CreateICMPIPv4Socket(UInt32 ip);
		virtual Optional<Socket> CreateUDPRAWv4Socket(UInt32 ip);
		virtual Optional<Socket> CreateRAWIPv4Socket(UInt32 ip);
		virtual Optional<Socket> CreateARPSocket();
		virtual Optional<Socket> CreateRAWSocket();
		virtual void DestroySocket(NN<Socket> socket);
		virtual Bool SocketBindv4(NN<Socket> socket, UInt32 ip, UInt16 port);
		virtual Bool SocketBind(NN<Socket> socket, Optional<const Net::SocketUtil::AddressInfo> addr, UInt16 port);
		virtual Bool SocketBindRAWIf(NN<Socket> socket, UIntOS ifIndex);
		virtual Bool SocketListen(NN<Socket> socket);
		virtual Optional<Socket> SocketAccept(NN<Socket> socket);
		virtual Int32 SocketGetLastError();
		virtual Bool GetRemoteAddr(NN<Socket> socket, NN<Net::SocketUtil::AddressInfo> addr, OptOut<UInt16> port);
		virtual Bool GetLocalAddr(NN<Socket> socket, NN<Net::SocketUtil::AddressInfo> addr, OptOut<UInt16> port);
		virtual IntOS SocketGetFD(NN<Socket> socket);
		virtual Bool SocketWait(NN<Socket> socket, Data::Duration dur);
		virtual void SetDontLinger(NN<Socket> socket, Bool val);
		virtual void SetLinger(NN<Socket> socket, UInt32 ms);
		virtual void SetRecvBuffSize(NN<Socket> socket, Int32 buffSize);
		virtual void SetNoDelay(NN<Socket> socket, Bool val);
		virtual void SetRecvTimeout(NN<Socket> socket, Data::Duration timeout);
		virtual void SetReuseAddr(NN<Socket> socket, Bool val);
		virtual void SetIPv4TTL(NN<Socket> socket, Int32 ttl);
		virtual void SetBroadcast(NN<Socket> socket, Bool val);
		virtual void AddIPMembership(NN<Socket> socket, UInt32 ip);
		virtual UIntOS SendData(NN<Socket> socket, UnsafeArray<const UInt8> buff, UIntOS buffSize, OptOut<ErrorType> et);
		virtual UIntOS ReceiveData(NN<Socket> socket, UnsafeArray<UInt8> buff, UIntOS buffSize, OptOut<ErrorType> et);
		virtual Optional<SocketRecvSess> BeginReceiveData(NN<Socket> socket, UnsafeArray<UInt8> buff, UIntOS buffSize, NN<Sync::Event> evt, OptOut<ErrorType> et);
		virtual UIntOS EndReceiveData(NN<SocketRecvSess> reqData, Bool toWait, OutParam<Bool> incomplete);
		virtual void CancelReceiveData(NN<SocketRecvSess> reqData);
		virtual UIntOS UDPReceive(NN<Socket> socket, UnsafeArray<UInt8> buff, UIntOS buffSize, NN<Net::SocketUtil::AddressInfo> addr, OutParam<UInt16> port, OptOut<ErrorType> et);
		virtual UIntOS SendTo(NN<Socket> socket, UnsafeArray<const UInt8> buff, UIntOS buffSize, NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port);
		virtual UIntOS SendToIF(NN<Socket> socket, UnsafeArray<const UInt8> buff, UIntOS buffSize, UnsafeArray<const UTF8Char> ifName);
		virtual Bool IcmpSendEcho2(NN<const Net::SocketUtil::AddressInfo> addr, OutParam<UInt32> respTime_us, OutParam<UInt32> ttl);
		virtual Bool Connect(NN<Socket> socket, UInt32 ip, UInt16 port, Data::Duration timeout);
		virtual Bool Connect(NN<Socket> socket, NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, Data::Duration timeout);
		virtual void ShutdownSend(NN<Socket> socket);
		virtual void ShutdownSocket(NN<Socket> socket);
		virtual Bool SocketGetReadBuff(NN<Socket> socket, OutParam<UInt32> size);
		virtual Bool DNSResolveIPDef(UnsafeArray<const Char> host, NN<Net::SocketUtil::AddressInfo> addr);
		virtual Bool GetDefDNS(NN<Net::SocketUtil::AddressInfo> addr);
		virtual UIntOS GetDNSList(NN<Data::ArrayListNative<UInt32>> dnsList);
		virtual Bool LoadHosts(NN<Net::DNSHandler> dnsHdlr);
		virtual Bool ARPAddRecord(UIntOS ifIndex, UnsafeArray<const UInt8> hwAddr, UInt32 ipv4);
		virtual UIntOS GetConnInfoList(NN<Data::ArrayListNN<Net::ConnectionInfo>> connInfoList);
		virtual Bool GetIPInfo(NN<IPInfo> info);
		virtual Bool GetTCPInfo(NN<TCPInfo> info);
		virtual Bool GetUDPInfo(NN<UDPInfo> info);
		virtual UIntOS QueryPortInfos(NN<Data::ArrayListNN<PortInfo>> portInfoList, ProtocolType protoType, UInt16 procId);
		virtual void FreePortInfos(NN<Data::ArrayListNN<PortInfo>> portInfoList);
		virtual UIntOS QueryPortInfos2(NN<Data::ArrayListNN<PortInfo3>> portInfoList, ProtocolType protoType, UInt16 procId);
		virtual void FreePortInfos2(NN<Data::ArrayListNN<PortInfo3>> portInfoList);
	};
}
#endif
