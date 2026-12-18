#include "audio/AudioVorbis/types/AudioVorbisReader139.h"

using namespace WarframeExporter::Audio;

AudioVorbisReader139*
AudioVorbisReader139::getInstance()
{
	static AudioVorbisReader139* instance = new AudioVorbisReader139();
	return instance;
}

void
AudioVorbisReader139::readBody(const AudioHeader& extHeader, BinaryReader::Buffered* fReader, BinaryReader::Buffered* bReader, AudioBody& outBody)
{
	bool hasFooter = fReader->getLength() > 0;

	size_t tableEnd = hasFooter ? bReader->getLength() : bReader->getLength() - extHeader.size;
	bReader->seek(tableEnd - extHeader.packetTableSize, std::ios::beg);

	uint16_t packetCount = bReader->readUInt16();
	uint16_t chunkCount = bReader->readUInt16();
	if (4 + 4 * chunkCount + 8 * packetCount != extHeader.packetTableSize)
		throw unknown_format_error("Vorbis packet table size does not match header");
	bReader->seek(4 * chunkCount, std::ios::cur);

	std::vector<uint32_t> offsets = bReader->readUInt32Array(packetCount);
	std::vector<uint32_t> granules = bReader->readUInt32Array(packetCount);

	BinaryReader::Buffered* dataReader = hasFooter ? fReader : bReader;
	dataReader->seek(dataReader->getLength() - extHeader.size, std::ios::beg);
	outBody.data.resize(extHeader.size);
	dataReader->readUInt8Array((uint8_t*)outBody.data.data(), extHeader.size);

	outBody.packets.resize(packetCount);
	for (size_t i = 0; i < packetCount; i++)
	{
		size_t end = i + 1 < packetCount ? offsets[i + 1] : extHeader.size;
		outBody.packets[i] = { offsets[i], end - offsets[i], granules[i] };
	}
}
