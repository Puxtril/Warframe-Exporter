#pragma once

#include "audio/AudioStructs.h"
#include "audio/AudioOpus/AudioOpusExporterOggChecksum.h"
#include "audio/AudioOpus/AudioOpusExporterOggStructs.h"
#include "audio/AudioVorbis/AudioVorbisExporterOggStructs.h"
#include "audio/AudioVorbis/VorbisSetupHeaders.h"

#include "ExporterExceptions.h"

#include <ostream>
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>

namespace WarframeExporter::Audio
{
	class AudioVorbisExporterOGG
	{
		static constexpr uint32_t m_streamSerialNumber = 531113124;
		static constexpr size_t m_maxPageBytes = 8192;

		struct PacketSlice
		{
			const char* data;
			size_t len;
			uint64_t granulePosition;
		};

	public:
		static void writeData(const AudioHeader& header, const AudioBody& body, std::ostream& outFile);

	private:
		static std::vector<char> createIdentificationPacket(const AudioHeader& header);
		static std::vector<char> createCommentPacket();

		static void writePage(const std::vector<PacketSlice>& packets, uint64_t granulePosition, uint32_t pageIndex, uint8_t headerType, std::ostream& outFile);
	};
}