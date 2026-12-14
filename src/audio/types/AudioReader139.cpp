#include "audio/types/AudioReader139.h"

using namespace WarframeExporter::Audio;

void
AudioReader139::readHeader(BinaryReader::Buffered* headerReader, const LotusLib::CommonHeader& header, AudioHeader& outHeader)
{
	outHeader.compression = (AudioCompression)headerReader->readUInt32();
	headerReader->seek(28, std::ios::cur);
	outHeader.samplesPerSec = headerReader->readUInt32();
	outHeader.bitsPerSample = headerReader->readUInt8();
	outHeader.channelCount = headerReader->readUInt8();
	outHeader.sampleCount = headerReader->readUInt32();
	outHeader.averageBytesPerSecond = headerReader->readUInt32();
	outHeader.blockAllign = headerReader->readUInt16();
	outHeader.samplesPerBlock = headerReader->readUInt16();
	headerReader->seek(8, std::ios::cur);
	outHeader.packetTableSize = headerReader->readUInt32() * 4;
	outHeader.size = headerReader->readUInt32();
}
