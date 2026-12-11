#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "Net/OSSocketFactory.h"
#include "Net/RAWIPv4Interface.h"
#if defined(__linux__)
#include <net/if.h>

struct Received
{
	UInt32 source;
	UInt32 destination;
	UInt16 sourcePort;
	UInt16 destinationPort;
	UIntOS size;
	UInt8 bytes[3];
	UIntOS count;
};

static void __stdcall OnUDP(AnyType obj, UInt32 source, UInt16 sourcePort, UInt32 destination, UInt16 destinationPort, Data::ByteArrayR payload)
{
	NN<Received> r = obj.GetNN<Received>();
	r->source = source;
	r->destination = destination;
	r->sourcePort = sourcePort;
	r->destinationPort = destinationPort;
	r->size = payload.GetSize();
	if (r->size == 3)
		MemCopyNO(r->bytes, payload.Arr().Ptr(), 3);
	r->count++;
}

static UInt16 TestChecksum(UnsafeArray<const UInt8> data, UIntOS size)
{
	UInt32 sum = 0;
	while (size >= 2)
	{
		sum += ReadMUInt16(data);
		data += 2;
		size -= 2;
	}
	if (size)
		sum += (UInt32)data[0] << 8;
	while (sum >> 16)
		sum = (sum & 0xffff) + (sum >> 16);
	return (UInt16)~sum;
}

static Bool TestEcho(NN<Net::SocketFactory> sockf, UIntOS ifIndex, NN<Net::RAWIPv4Interface> peer, UnsafeArray<const UInt8> macA, UnsafeArray<const UInt8> macB, UInt32 ipA, UInt32 ipB, UInt32 mask)
{
	NN<Socket> socket;
	if (!sockf->CreateRAWSocket().SetTo(socket))
		return false;
	if (!sockf->SocketBindRAWIf(socket, ifIndex))
	{
		sockf->DestroySocket(socket);
		return false;
	}
	Net::RAWIPv4Stack stack(macA, ipA, mask);
	UInt8 frame[1500];
	UInt8 reply[1500];
	UInt8 payload[3] = {4, 5, 6};
	UIntOS size = stack.BuildUDP(macB, ipB, 1000, 2000, Data::ByteArrayR(payload, 3), Data::ByteArray(frame, sizeof(frame)));
	frame[23] = 1;
	WriteMInt16(&frame[24], 0);
	WriteMInt16(&frame[24], TestChecksum(frame + 14, 20));
	frame[34] = 8;
	frame[35] = 0;
	WriteMInt16(&frame[36], 0);
	WriteMInt16(&frame[36], TestChecksum(frame + 34, size - 34));
	Bool success = false;
	Net::SocketFactory::ErrorType err;
	if (sockf->SendData(socket, frame, size, err) == size)
	{
		for (UIntOS i = 0; i < 50 && !success; i++)
		{
			peer->Poll(10);
			if (sockf->SocketWait(socket, 10))
			{
				UIntOS received = sockf->ReceiveData(socket, frame, sizeof(frame), err);
				Net::RAWIPv4Stack::FrameInfo info;
				if (stack.ProcessFrame(Data::ByteArrayR(frame, received), Data::ByteArray(reply, sizeof(reply)), info) == Net::RAWIPv4Stack::FrameType::ICMP &&
					info.sourceIP == ipB && received >= 42 && frame[34] == 0)
					success = true;
			}
		}
	}
	sockf->DestroySocket(socket);
	return success;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UIntOS indexA = if_nametoindex("rawtesta");
	UIntOS indexB = if_nametoindex("rawtestb");
	if (!indexA || !indexB)
		return 1;
	UInt8 macA[6] = {2, 0, 0, 0, 1, 1};
	UInt8 macB[6] = {2, 0, 0, 0, 1, 2};
	UInt8 aBytes[4] = {192, 0, 2, 1};
	UInt8 bBytes[4] = {192, 0, 2, 2};
	UInt8 maskBytes[4] = {255, 255, 255, 0};
	UInt8 remoteBytes[4] = {203, 0, 113, 9};
	UInt32 ipA, ipB, mask, remote;
	MemCopyNO(&ipA, aBytes, 4);
	MemCopyNO(&ipB, bBytes, 4);
	MemCopyNO(&mask, maskBytes, 4);
	MemCopyNO(&remote, remoteBytes, 4);
	Net::OSSocketFactory sockf(true);
	Received rec = {};
	Net::RAWIPv4Interface a(sockf, indexA, macA, 1500, OnUDP, &rec);
	UIntOS argc;
	progCtrl->GetCommandLines(progCtrl, argc);
	if (argc == 2)
		return a.GetInitStatus() == Net::RAWIPv4Interface::InitStatus::SocketCreateFailed && a.GetLastError() != 0 ? 0 : 16;
	Net::RAWIPv4Interface b(sockf, indexB, macB, 1500, OnUDP, &rec);
	Net::RAWIPv4Interface invalid(sockf, 0, macA, 1500, OnUDP, &rec);
	if (!invalid.IsError() || invalid.GetInitStatus() != Net::RAWIPv4Interface::InitStatus::InvalidArgument)
		return 14;
	if (a.IsError() || b.IsError())
		return 2;
	if (!Net::RAWIPv4Interface::IsStaticAddressValid(ipA, mask, 0) ||
		Net::RAWIPv4Interface::IsStaticAddressValid(ipA, 0, 0) ||
		Net::RAWIPv4Interface::IsStaticAddressValid(ipA, mask, ipA) ||
		Net::RAWIPv4Interface::IsStaticAddressValid(ipA, mask, remote) ||
		!a.SetStaticAddress(ipA, mask, 0) || !b.SetStaticAddress(ipB, mask, 0) ||
		a.SetStaticAddress(ipA, 0, 0) || a.SetStaticAddress(ipA, mask, ipA) ||
		a.SetStaticAddress(ipA, mask, remote))
		return 3;
	UInt8 data[3] = {1, 2, 3};
	UInt8 largeData[1473] = {};
	if (a.SendUDP(remote, 1000, 2000, Data::ByteArrayR(data, 3)) != Net::RAWIPv4Interface::Result::NoRoute ||
		a.SendUDP(ipB, 1000, 2000, Data::ByteArrayR(largeData, sizeof(largeData))) != Net::RAWIPv4Interface::Result::PacketTooLarge ||
		a.SendUDP(ipB, 1000, 2000, Data::ByteArrayR(data, 3)) != Net::RAWIPv4Interface::Result::PendingARP)
		return 4;
	for (UIntOS i = 0; i < 50; i++)
	{
		if (b.Poll(10) == Net::RAWIPv4Interface::Result::IOError || a.Poll(10) == Net::RAWIPv4Interface::Result::IOError)
			return 5;
		Net::RAWIPv4Interface::Result r = a.SendUDP(ipB, 1000, 2000, Data::ByteArrayR(data, 3));
		if (r == Net::RAWIPv4Interface::Result::OK)
			break;
		if (r != Net::RAWIPv4Interface::Result::PendingARP || i == 49)
			return 6;
	}
	for (UIntOS i = 0; i < 50 && rec.count == 0; i++)
	{
		if (b.Poll(10) == Net::RAWIPv4Interface::Result::IOError)
			return 7;
	}
	if (rec.count != 1 || rec.source != ipA || rec.destination != ipB ||
		rec.sourcePort != 1000 || rec.destinationPort != 2000 || rec.size != 3 ||
		rec.bytes[0] != 1 || rec.bytes[1] != 2 || rec.bytes[2] != 3)
		return 8;
	if (a.SendUDP(0xffffffff, 3000, 4000, Data::ByteArrayR(data, 3)) != Net::RAWIPv4Interface::Result::OK)
		return 12;
	for (UIntOS i = 0; i < 50 && rec.count < 2; i++)
		b.Poll(10);
	if (rec.count != 2 || rec.destination != 0xffffffff || rec.destinationPort != 4000)
		return 13;
	if (!TestEcho(sockf, indexA, b, macA, macB, ipA, ipB, mask))
		return 15;
	if (!a.SetStaticAddress(ipA, mask, ipB) ||
		a.SendUDP(remote, 1000, 2000, Data::ByteArrayR(data, 3)) != Net::RAWIPv4Interface::Result::PendingARP)
		return 9;
	for (UIntOS i = 0; i < 50; i++)
	{
		b.Poll(10);
		a.Poll(10);
		Net::RAWIPv4Interface::Result r = a.SendUDP(remote, 1000, 2000, Data::ByteArrayR(data, 3));
		if (r == Net::RAWIPv4Interface::Result::OK)
			return 0;
		if (r != Net::RAWIPv4Interface::Result::PendingARP)
			return 10;
	}
	return 11;
}
#else
Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	return 1;
}
#endif
