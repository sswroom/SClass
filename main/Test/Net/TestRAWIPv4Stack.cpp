#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "Net/RAWIPv4Stack.h"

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

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UInt8 macA[6] = {2, 0, 0, 0, 0, 1};
	UInt8 macB[6] = {2, 0, 0, 0, 0, 2};
	UInt8 ipABytes[4] = {192, 0, 2, 1};
	UInt8 ipBBytes[4] = {192, 0, 2, 2};
	UInt8 maskBytes[4] = {255, 255, 255, 0};
	UInt32 ipA;
	UInt32 ipB;
	UInt32 mask;
	MemCopyNO(&ipA, ipABytes, 4);
	MemCopyNO(&ipB, ipBBytes, 4);
	MemCopyNO(&mask, maskBytes, 4);
	Net::RAWIPv4Stack a(macA, ipA, mask);
	Net::RAWIPv4Stack b(macB, ipB, mask);
	UInt8 frame[1500];
	UInt8 reply[1500];
	UInt8 scratch[1500];
	Net::RAWIPv4Stack::FrameInfo info;
	UIntOS size = a.BuildARPRequest(ipB, Data::ByteArray(frame, sizeof(frame)));
	if (size != 42 || b.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::ARP || info.replySize != 42 || info.sourceIP != ipA)
		return 1;
	if (a.ProcessFrame(Data::ByteArrayR(reply, info.replySize), Data::ByteArray(scratch, sizeof(scratch)), info) != Net::RAWIPv4Stack::FrameType::ARP || info.sourceIP != ipB || info.replySize != 0)
		return 2;
	frame[22] ^= 1;
	if (b.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::Ignore)
		return 3;
	UInt8 payload[3] = {1, 2, 3};
	size = a.BuildUDP(macB, ipB, 1000, 2000, Data::ByteArrayR(payload, sizeof(payload)), Data::ByteArray(frame, sizeof(frame)));
	if (size != 45 || ReadMUInt16(&frame[40]) != 0x6c1a || b.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::UDP ||
		info.sourceIP != ipA || info.destinationIP != ipB || info.sourcePort != 1000 || info.destinationPort != 2000 ||
		info.payloadSize != 3 || info.payloadOffset != 42 || frame[info.payloadOffset + 2] != 3)
		return 4;
	frame[44] ^= 1;
	if (b.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::Ignore)
		return 5;
	frame[44] ^= 1;
	WriteMInt16(&frame[40], 0);
	if (b.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::UDP)
		return 6;
	if (b.ProcessFrame(Data::ByteArrayR(frame, size - 1), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::Ignore)
		return 7;
	for (UIntOS i = 0; i < size; i++)
	{
		if (b.ProcessFrame(Data::ByteArrayR(frame, i), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::Ignore)
			return 13;
	}
	WriteMInt16(&frame[20], 0x2000);
	WriteMInt16(&frame[24], 0);
	WriteMInt16(&frame[24], TestChecksum(frame + 14, 20));
	if (b.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::Ignore)
		return 8;
	if (a.BuildUDP(macB, ipB, 1000, 2000, Data::ByteArrayR(payload, sizeof(payload)), Data::ByteArray(frame, 44)) != 0)
		return 9;
	// Convert the IPv4 datagram into a valid ICMP echo request.
	size = a.BuildUDP(macB, ipB, 1000, 2000, Data::ByteArrayR(payload, sizeof(payload)), Data::ByteArray(frame, sizeof(frame)));
	frame[23] = 1;
	WriteMInt16(&frame[24], 0);
	WriteMInt16(&frame[24], TestChecksum(frame + 14, 20));
	frame[34] = 8;
	frame[35] = 0;
	WriteMInt16(&frame[36], 0);
	WriteMInt16(&frame[36], TestChecksum(frame + 34, size - 34));
	if (b.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::ICMP ||
		info.replySize != size || reply[34] != 0 || TestChecksum(reply + 14, 20) != 0 ||
		TestChecksum(reply + 34, size - 34) != 0 || ReadMUInt32(&reply[26]) != ReadMUInt32(ipBBytes) ||
		ReadMUInt32(&reply[30]) != ReadMUInt32(ipABytes))
		return 10;
	if (a.ProcessFrame(Data::ByteArrayR(reply, size), Data::ByteArray(scratch, sizeof(scratch)), info) != Net::RAWIPv4Stack::FrameType::ICMP || info.replySize != 0)
		return 11;
	frame[34] = 9;
	if (b.ProcessFrame(Data::ByteArrayR(frame, size), Data::ByteArray(reply, sizeof(reply)), info) != Net::RAWIPv4Stack::FrameType::Ignore)
		return 12;
	return 0;
}
