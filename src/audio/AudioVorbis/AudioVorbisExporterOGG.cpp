#include "audio/AudioVorbis/AudioVorbisExporterOGG.h"

using namespace WarframeExporter::Audio;

void
AudioVorbisExporterOGG::writeData(const AudioHeader& header, const AudioBody& body, std::ostream& outFile)
{
	const std::vector<uint8_t>* setupPacket = findVorbisSetupHeader(header.channelCount, header.samplesPerSec);

	uint32_t pageIndex = 0;

	// Header packets
	std::vector<char> identificationPacket = createIdentificationPacket(header);
	std::vector<char> commentPacket = createCommentPacket();
	writePage({ { identificationPacket.data(), identificationPacket.size(), 0 } }, 0, pageIndex++, (uint8_t)OggHeaderTypeFlags::FIRST, outFile);
	writePage({ { commentPacket.data(), commentPacket.size(), 0 }, { (const char*)setupPacket->data(), setupPacket->size(), 0 } }, 0, pageIndex++, 0, outFile);

	// Audio packets
	// Packets are grouped into pages until either the segment or byte limit is hit
	std::vector<PacketSlice> page;
	size_t pageBytes = 0;
	size_t pageSegments = 0;
	for (const AudioPacket& packet : body.packets)
	{
		size_t segments = packet.len / 255 + 1;

		if (!page.empty() && (pageSegments + segments > 255 || pageBytes + packet.len > m_maxPageBytes))
		{
			writePage(page, page.back().granulePosition, pageIndex++, 0, outFile);
			page.clear();
			pageBytes = 0;
			pageSegments = 0;
		}

		page.push_back({ body.data.data() + packet.offset, packet.len, packet.granulePosition });
		pageBytes += packet.len;
		pageSegments += segments;
	}

	writePage(page, page.back().granulePosition, pageIndex++, (uint8_t)OggHeaderTypeFlags::LAST, outFile);
}

std::vector<char>
AudioVorbisExporterOGG::createIdentificationPacket(const AudioHeader& header)
{
	VorbisIdentificationHeader identificationHeader;
	identificationHeader.channels = header.channelCount;
	identificationHeader.sampleRate = header.samplesPerSec;

	std::vector<char> data(identificationHeader.getByteSize());
	identificationHeader.serialize(data.data());
	return data;
}

std::vector<char>
AudioVorbisExporterOGG::createCommentPacket()
{
	VorbisCommentHeader commentHeader;
	commentHeader.vendor = "Warframe";

	std::vector<char> data(commentHeader.getByteSize());
	commentHeader.serialize(data.data());
	return data;
}

void
AudioVorbisExporterOGG::writePage(const std::vector<PacketSlice>& packets, uint64_t granulePosition, uint32_t pageIndex, uint8_t headerType, std::ostream& outFile)
{
	OggHeader oggHeader;
	oggHeader.version = 0;
	oggHeader.headerType = headerType;
	oggHeader.granulePosition = granulePosition;
	oggHeader.streamSerialNumber = m_streamSerialNumber;
	oggHeader.pageSequenceNumber = pageIndex;
	oggHeader.checksum = 0;

	size_t dataLen = 0;
	for (const PacketSlice& packet : packets)
	{
		for (size_t x = 0; x < packet.len / 255; x++)
			oggHeader.segmentTable.push_back(255);
		oggHeader.segmentTable.push_back(packet.len % 255);
		dataLen += packet.len;
	}
	oggHeader.pageSegments = static_cast<uint8_t>(oggHeader.segmentTable.size());

	std::vector<char> pageBytes(oggHeader.getByteSize() + dataLen);
	size_t offset = oggHeader.serialize(pageBytes.data());
	for (const PacketSlice& packet : packets)
	{
		memcpy(pageBytes.data() + offset, packet.data, packet.len);
		offset += packet.len;
	}

	// Find checksum, then re-write
	oggHeader.checksum = AudioOpusExporterOggChecksum::calculateHash((unsigned char*)pageBytes.data(), static_cast<uint32_t>(pageBytes.size()));
	oggHeader.serialize(pageBytes.data());

	outFile.write(pageBytes.data(), pageBytes.size());
}
