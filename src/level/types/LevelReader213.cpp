#include "level/types/LevelReader213.h"

using namespace WarframeExporter::Level;

void
LevelReader213::readHeader(BinaryReader::Buffered& reader, LevelHeaderExternal& outHeader) const
{
	LevelReader212::getInstance()->readHeader(reader, outHeader);

	uint32_t attributeChunkCount = reader.readUInt32();
	for (uint32_t x = 0; x < attributeChunkCount; x++)
		reader.readUInt32(0, 0x40000, "Attribute chunk size");

	reader.readUInt32(0, 0, "Unknown 2");

	if (reader.tell() != reader.getLength())
		throw unknown_format_error("Did not reach end of header");
}

void
LevelReader213::readBody(BinaryReader::Buffered& reader, const LevelHeaderExternal& extHeader, LevelBodyExternal& outBody) const
{
	LevelReader212::getInstance()->readBody(reader, extHeader, outBody);
}
