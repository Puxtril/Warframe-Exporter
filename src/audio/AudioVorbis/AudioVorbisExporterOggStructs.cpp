#include "audio/AudioVorbis/AudioVorbisExporterOggStructs.h"

using namespace WarframeExporter::Audio;

size_t
VorbisIdentificationHeader::serialize(char* dest) const
{
	size_t offset = 0;

	memcpy(dest + offset, &packetType, 1);
	offset += 1;
	memcpy(dest + offset, "vorbis", 6);
	offset += 6;
	memcpy(dest + offset, &version, 4);
	offset += 4;
	memcpy(dest + offset, &channels, 1);
	offset += 1;
	memcpy(dest + offset, &sampleRate, 4);
	offset += 4;
	memcpy(dest + offset, &bitrateMaximum, 4);
	offset += 4;
	memcpy(dest + offset, &bitrateNominal, 4);
	offset += 4;
	memcpy(dest + offset, &bitrateMinimum, 4);
	offset += 4;
	memcpy(dest + offset, &blockSizes, 1);
	offset += 1;
	memcpy(dest + offset, &framing, 1);
	offset += 1;

	return offset;
}

size_t
VorbisIdentificationHeader::getByteSize() const
{
	return 30;
}

size_t
VorbisCommentHeader::serialize(char* dest) const
{
	size_t offset = 0;

	memcpy(dest + offset, &packetType, 1);
	offset += 1;
	memcpy(dest + offset, "vorbis", 6);
	offset += 6;
	uint32_t vendorStrLen = static_cast<uint32_t>(vendor.length());
	memcpy(dest + offset, &vendorStrLen, 4);
	offset += 4;
	memcpy(dest + offset, vendor.c_str(), vendorStrLen);
	offset += vendorStrLen;
	uint32_t strCount = static_cast<uint32_t>(comments.size());
	memcpy(dest + offset, &strCount, 4);
	offset += 4;
	for (size_t x = 0; x < comments.size(); x++)
	{
		uint32_t curComStrLen = static_cast<uint32_t>(comments[x].length());
		memcpy(dest + offset, &curComStrLen, 4);
		offset += 4;
		memcpy(dest + offset, comments[x].c_str(), curComStrLen);
		offset += curComStrLen;
	}
	memcpy(dest + offset, &framing, 1);
	offset += 1;

	return offset;
}

size_t
VorbisCommentHeader::getByteSize() const
{
	size_t size = 7;
	size += vendor.length() + 4;
	size += 4; // length of comments array
	for (const auto& x : comments)
		size += x.length() + 4;
	size += 1; // framing
	return size;
}
