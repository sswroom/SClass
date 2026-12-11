#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "Net/OSSocketFactory.h"
#include "Net/RAWSocketFactory.h"
#include "Sync/Thread.h"
#if defined(__linux__)
#include <net/if.h>

struct ReceiveContext
{
	NN<Net::RAWSocketFactory> factory;
	NN<Socket> socket;
	Sync::Event started;
	Net::SocketFactory::ErrorType result;
};

static void __stdcall ReceiveBlocked(NN<Sync::Thread> thread)
{
	NN<ReceiveContext> ctx = thread->GetUserObj().GetNN<ReceiveContext>();
	UInt8 data[8];
	Net::SocketUtil::AddressInfo addr;
	UInt16 port;
	ctx->started.Set();
	ctx->factory->UDPReceive(ctx->socket, data, sizeof(data), addr, port, ctx->result);
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UIntOS indexA = if_nametoindex("rawtesta");
	UIntOS indexB = if_nametoindex("rawtestb");
	if (!indexA || !indexB) return 1;
	UInt8 macA[6] = {2, 0, 0, 0, 2, 1};
	UInt8 macB[6] = {2, 0, 0, 0, 2, 2};
	UInt8 aBytes[4] = {192, 0, 2, 1};
	UInt8 bBytes[4] = {192, 0, 2, 2};
	UInt8 maskBytes[4] = {255, 255, 255, 0};
	UInt32 ipA, ipB, mask;
	MemCopyNO(&ipA, aBytes, 4);
	MemCopyNO(&ipB, bBytes, 4);
	MemCopyNO(&mask, maskBytes, 4);
	Net::OSSocketFactory transport(true);
	Net::RAWSocketFactory a(transport, indexA, macA, 1500);
	UIntOS argc;
	progCtrl->GetCommandLines(progCtrl, argc);
	if (argc == 2)
		return a.IsError() && a.SocketGetLastError() != 0 ? 0 : 17;
	Net::RAWSocketFactory b(transport, indexB, macB, 1500);
	if (a.IsError() || b.IsError() || !a.SetStaticAddress(ipA, mask, 0) || !b.SetStaticAddress(ipB, mask, 0))
		return 2;
	if (a.CreateTCPSocketv4().NotNull() || a.CreateUDPSocketv6().NotNull())
		return 3;
	NN<Socket> sa, sb, extra;
	if (!a.CreateUDPSocketv4().SetTo(sa) || !b.CreateUDPSocketv4().SetTo(sb) || !b.CreateUDPSocketv4().SetTo(extra))
		return 4;
	if (!a.SocketBindv4(sa, 0, 12345) || !b.SocketBindv4(sb, ipB, 54321) || b.SocketBindv4(extra, 0, 54321))
		return 5;
	if (a.SetStaticAddress(ipA, mask, 0))
		return 6;
	UInt8 data[3] = {10, 20, 30};
	Net::SocketUtil::AddressInfo target, source;
	Net::SocketUtil::SetAddrInfoV4(target, ipB);
	if (a.SendTo(sa, data, 3, target, 54321) != 3 || !b.SocketWait(sb, 1000))
		return 7;
	UInt8 received[8];
	UInt16 port;
	Net::SocketFactory::ErrorType err;
	UInt32 pending;
	if (!b.SocketGetReadBuff(sb, pending) || pending != 3 ||
		b.UDPReceive(sb, received, sizeof(received), source, port, err) != 3 || err != Net::SocketFactory::ET_NO_ERROR ||
		source.addrType != Net::AddrType::IPv4 || ReadNUInt32(source.addr) != ipA || port != 12345 ||
		received[0] != 10 || received[1] != 20 || received[2] != 30)
		return 8;
	Net::SocketUtil::SetAddrInfoV4(target, ipA);
	if (a.SendTo(sa, data, 3, target, 12345) != 3 || !a.SocketWait(sa, 1000) ||
		a.UDPReceive(sa, received, sizeof(received), source, port, err) != 3 || port != 12345)
		return 19;
	if (!a.Connect(sa, ipA, 12345, 0) || a.SendData(sa, data, 0, err) != 0 ||
		err != Net::SocketFactory::ET_NO_ERROR || !a.SocketWait(sa, 1000) ||
		a.UDPReceive(sa, received, sizeof(received), source, port, err) != 0 || err != Net::SocketFactory::ET_NO_ERROR)
		return 20;
	if (!a.Connect(sa, ipB, 54321, 0))
		return 21;
	b.SetRecvTimeout(sb, 30);
	if (b.UDPReceive(sb, received, sizeof(received), source, port, err) != 0 || err == Net::SocketFactory::ET_NO_ERROR)
		return 9;
	if (!b.Connect(sb, ipA, 12345, 0) || b.SendData(sb, data, 3, err) != 3 || err != Net::SocketFactory::ET_NO_ERROR ||
		!a.SocketWait(sa, 1000) || a.ReceiveData(sa, received, sizeof(received), err) != 3)
		return 10;
	Net::SocketUtil::SetAddrInfoV4(target, 0xffffffff);
	if (a.SendTo(sa, data, 3, target, 54321) != 0)
		return 11;
	a.SetBroadcast(sa, true);
	if (a.SendTo(sa, data, 3, target, 54321) != 3 || !b.SocketWait(sb, 1000) ||
		b.UDPReceive(sb, received, sizeof(received), source, port, err) != 3)
		return 12;
	Net::SocketUtil::AddressInfo dnsResults[2];
	if (a.DNSResolveIP(CSTR("nonexistent.example"), source) ||
		a.DNSResolveIPs(CSTR("nonexistent.example"), Data::DataArray<Net::SocketUtil::AddressInfo>(dnsResults, 2)) != 0 ||
		a.DNSResolveIPv4(CSTR("nonexistent.example")) != 0)
		return 13;
	ReceiveContext ctx = {b, extra, Sync::Event(), Net::SocketFactory::ET_NO_ERROR};
	Sync::Thread recvThread(ReceiveBlocked, &ctx, CSTR("RAWRecvTest"));
	if (!recvThread.Start()) return 15;
	ctx.started.Wait();
	b.ShutdownSocket(extra);
	recvThread.WaitForEnd();
	if (ctx.result != Net::SocketFactory::ET_SHUTDOWN) return 16;
	b.DestroySocket(extra);
	if (b.SocketBindv4(extra, 0, 1000))
		return 18;
	b.DestroySocket(sb);
	a.DestroySocket(sa);
	if (!a.SetStaticAddress(ipA, mask, 0))
		return 14;
	return 0;
}
#else
Int32 MyMain(NN<Core::ProgControl> progCtrl) { return 1; }
#endif
