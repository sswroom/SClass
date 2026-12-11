#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "Net/RAWIPv4Stack.h"

namespace
{
	UInt32 SumBytes(UnsafeArray<const UInt8> data, UIntOS size, UInt32 sum)
	{
		while (size >= 2)
		{
			sum += ((UInt32)data[0] << 8) | data[1];
			data += 2;
			size -= 2;
		}
		if (size)
			sum += (UInt32)data[0] << 8;
		return sum;
	}

	UInt16 FinishSum(UInt32 sum)
	{
		while (sum >> 16)
			sum = (sum & 0xffff) + (sum >> 16);
		return (UInt16)~sum;
	}

	UInt16 Checksum(UnsafeArray<const UInt8> data, UIntOS size)
	{
		return FinishSum(SumBytes(data, size, 0));
	}

	UInt16 UDPChecksum(UnsafeArray<const UInt8> ip, UnsafeArray<const UInt8> udp, UInt16 size)
	{
		UInt32 sum = SumBytes(ip + 12, 8, 0);
		sum += 17 + size;
		return FinishSum(SumBytes(udp, size, sum));
	}

	Bool EqualBytes(UnsafeArray<const UInt8> a, UnsafeArray<const UInt8> b, UIntOS size)
	{
		while (size-- > 0)
		{
			if (*a++ != *b++)
				return false;
		}
		return true;
	}

	Bool IsBroadcastMAC(UnsafeArray<const UInt8> mac)
	{
		UIntOS i = 0;
		while (i < 6)
		{
			if (mac[i++] != 0xff)
				return false;
		}
		return true;
	}
}

Net::RAWIPv4Stack::RAWIPv4Stack(UnsafeArray<const UInt8> mac, UInt32 ip, UInt32 netmask)
{
	MemCopyNO(this->mac, mac.Ptr(), 6);
	this->SetAddress(ip, netmask);
}

void Net::RAWIPv4Stack::SetAddress(UInt32 ip, UInt32 netmask)
{
	this->ip = ip;
	this->netmask = netmask;
}

Net::RAWIPv4Stack::FrameType Net::RAWIPv4Stack::ProcessFrame(Data::ByteArrayR frame, Data::ByteArray reply, NN<FrameInfo> info) const
{
	info->type = FrameType::Ignore;
	info->replySize = 0;
	info->payloadOffset = 0;
	info->payloadSize = 0;
	info->sourceIP = 0;
	info->destinationIP = 0;
	info->sourcePort = 0;
	info->destinationPort = 0;
	MemClear(info->sourceMAC, 6);
	UIntOS size = frame.GetSize();
	UnsafeArray<const UInt8> data = frame.Arr();
	if (size < 14 || (!EqualBytes(data, this->mac, 6) && !IsBroadcastMAC(data)))
		return FrameType::Ignore;
	if (EqualBytes(data + 6, this->mac, 6))
		return FrameType::Ignore;
	UInt16 etherType = ReadMUInt16(&data[12]);
	if (etherType == 0x0806)
	{
		if (size < 42 || ReadMUInt16(&data[14]) != 1 || ReadMUInt16(&data[16]) != 0x0800 ||
			data[18] != 6 || data[19] != 4 ||
			(ReadMUInt16(&data[20]) != 1 && ReadMUInt16(&data[20]) != 2) ||
			!EqualBytes(data + 6, data + 22, 6))
			return FrameType::Ignore;
		MemCopyNO(info->sourceMAC, &data[22], 6);
		MemCopyNO(&info->sourceIP, &data[28], 4);
		MemCopyNO(&info->destinationIP, &data[38], 4);
		info->type = FrameType::ARP;
		if (ReadMUInt16(&data[20]) == 1 && this->ip != 0 && info->destinationIP == this->ip && reply.GetSize() >= 42)
		{
			UnsafeArray<UInt8> out = reply.Arr();
			MemCopyNO(out.Ptr(), &data[22], 6);
			MemCopyNO(&out[6], this->mac, 6);
			WriteMInt16(&out[12], 0x0806);
			WriteMInt16(&out[14], 1);
			WriteMInt16(&out[16], 0x0800);
			out[18] = 6;
			out[19] = 4;
			WriteMInt16(&out[20], 2);
			MemCopyNO(&out[22], this->mac, 6);
			MemCopyNO(&out[28], &this->ip, 4);
			MemCopyNO(&out[32], &data[22], 6);
			MemCopyNO(&out[38], &data[28], 4);
			info->replySize = 42;
		}
		return info->type;
	}
	if (etherType != 0x0800 || size < 34)
		return FrameType::Ignore;
	UnsafeArray<const UInt8> iphdr = data + 14;
	UIntOS ihl = (UIntOS)(iphdr[0] & 15) * 4;
	UIntOS total = ReadMUInt16(&iphdr[2]);
	if ((iphdr[0] >> 4) != 4 || ihl < 20 || ihl > size - 14 || total < ihl ||
		total > size - 14 || (ReadMUInt16(&iphdr[6]) & 0x3fff) != 0 ||
		Checksum(iphdr, ihl) != 0)
		return FrameType::Ignore;
	UInt32 destinationIP;
	MemCopyNO(&destinationIP, &iphdr[16], 4);
	UInt32 broadcastIP = this->ip | ~this->netmask;
	if (this->ip == 0 || (destinationIP != this->ip && destinationIP != 0xffffffff &&
		(this->netmask == 0 || destinationIP != broadcastIP)))
		return FrameType::Ignore;
	MemCopyNO(info->sourceMAC, &data[6], 6);
	MemCopyNO(&info->sourceIP, &iphdr[12], 4);
	info->destinationIP = destinationIP;
	UnsafeArray<const UInt8> body = iphdr + ihl;
	UIntOS bodySize = total - ihl;
	if (iphdr[9] == 1)
	{
		if (bodySize < 8 || Checksum(body, bodySize) != 0)
			return FrameType::Ignore;
		info->type = FrameType::ICMP;
		if (body[0] == 8 && body[1] == 0 && ihl == 20 && destinationIP == this->ip &&
			info->sourceIP != 0 && info->sourceIP != 0xffffffff && info->sourceIP != broadcastIP &&
			(iphdr[12] & 0xf0) != 0xe0 && (data[6] & 1) == 0 && reply.GetSize() >= 14 + total)
		{
			UnsafeArray<UInt8> out = reply.Arr();
			MemCopyNO(out.Ptr(), &data[6], 6);
			MemCopyNO(&out[6], this->mac, 6);
			WriteMInt16(&out[12], 0x0800);
			MemCopyNO(&out[14], iphdr.Ptr(), total);
			MemCopyNO(&out[26], &this->ip, 4);
			MemCopyNO(&out[30], &iphdr[12], 4);
			out[22] = 64;
			WriteMInt16(&out[24], 0);
			WriteMInt16(&out[24], Checksum(out + 14, ihl));
			out[14 + ihl] = 0;
			WriteMInt16(&out[14 + ihl + 2], 0);
			WriteMInt16(&out[14 + ihl + 2], Checksum(out + 14 + ihl, bodySize));
			info->replySize = 14 + total;
		}
		return info->type;
	}
	if (iphdr[9] == 17)
	{
		if (bodySize < 8)
			return FrameType::Ignore;
		UInt16 udpSize = ReadMUInt16(&body[4]);
		if (udpSize < 8 || udpSize != bodySize ||
			(ReadMUInt16(&body[6]) != 0 && UDPChecksum(iphdr, body, udpSize) != 0))
			return FrameType::Ignore;
		info->sourcePort = ReadMUInt16(body);
		info->destinationPort = ReadMUInt16(&body[2]);
		info->payloadOffset = 14 + ihl + 8;
		info->payloadSize = udpSize - 8;
		info->type = FrameType::UDP;
		return info->type;
	}
	return FrameType::Ignore;
}

UIntOS Net::RAWIPv4Stack::BuildARPRequest(UInt32 targetIP, Data::ByteArray output) const
{
	if (output.GetSize() < 42 || targetIP == 0)
		return 0;
	UnsafeArray<UInt8> out = output.Arr();
	MemFillB(out.Ptr(), 6, 0xff);
	MemCopyNO(&out[6], this->mac, 6);
	WriteMInt16(&out[12], 0x0806);
	WriteMInt16(&out[14], 1);
	WriteMInt16(&out[16], 0x0800);
	out[18] = 6;
	out[19] = 4;
	WriteMInt16(&out[20], 1);
	MemCopyNO(&out[22], this->mac, 6);
	MemCopyNO(&out[28], &this->ip, 4);
	MemClear(&out[32], 6);
	MemCopyNO(&out[38], &targetIP, 4);
	return 42;
}

UIntOS Net::RAWIPv4Stack::BuildUDP(UnsafeArray<const UInt8> destinationMAC, UInt32 destinationIP, UInt16 sourcePort, UInt16 destinationPort, Data::ByteArrayR payload, Data::ByteArray output) const
{
	UIntOS payloadSize = payload.GetSize();
	if (this->ip == 0 || destinationIP == 0 || sourcePort == 0 || destinationPort == 0 ||
		payloadSize > 65507 || output.GetSize() < 42 + payloadSize)
		return 0;
	UnsafeArray<UInt8> out = output.Arr();
	MemCopyNO(out.Ptr(), destinationMAC.Ptr(), 6);
	MemCopyNO(&out[6], this->mac, 6);
	WriteMInt16(&out[12], 0x0800);
	MemClear(&out[14], 28);
	out[14] = 0x45;
	WriteMInt16(&out[16], (UInt16)(28 + payloadSize));
	out[22] = 64;
	out[23] = 17;
	MemCopyNO(&out[26], &this->ip, 4);
	MemCopyNO(&out[30], &destinationIP, 4);
	WriteMInt16(&out[24], Checksum(out + 14, 20));
	WriteMInt16(&out[34], sourcePort);
	WriteMInt16(&out[36], destinationPort);
	UInt16 udpSize = (UInt16)(8 + payloadSize);
	WriteMInt16(&out[38], udpSize);
	MemCopyNO(&out[42], payload.Arr().Ptr(), payloadSize);
	UInt16 sum = UDPChecksum(out + 14, out + 34, udpSize);
	WriteMInt16(&out[40], sum == 0 ? 0xffff : sum);
	return 42 + payloadSize;
}
