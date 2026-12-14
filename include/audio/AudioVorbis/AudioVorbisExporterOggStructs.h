#pragma once

#include <vector>
#include <cstdint>
#include <string>
#include <cstring>

namespace WarframeExporter::Audio
{
	struct VorbisIdentificationHeader
	{
		uint8_t packetType = 1;
		uint32_t version = 0;
		uint8_t channels;
		uint32_t sampleRate;
		int32_t bitrateMaximum = 0;
		int32_t bitrateNominal = 0;
		int32_t bitrateMinimum = 0;
		uint8_t blockSizes = (11 << 4) | 8; // 2048 and 256
		uint8_t framing = 1;

		size_t serialize(char* dest) const;
		size_t getByteSize() const;
	};

	struct VorbisCommentHeader
	{
		uint8_t packetType = 3;
		std::string vendor;
		std::vector<std::string> comments;
		uint8_t framing = 1;

		size_t serialize(char* dest) const;
		size_t getByteSize() const;
	};
}
