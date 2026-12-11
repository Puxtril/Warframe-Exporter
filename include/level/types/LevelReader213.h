#pragma once

#include "level/LevelStructs.h"
#include "level/LevelReader.h"
#include "level/types/LevelReader212.h"
#include "BinaryReader/Buffered.h"
#include "ExporterExceptions.h"

#include <string>
#include <cstdint>

namespace WarframeExporter::Level
{
	class LevelReader213 : public LevelReader
	{
	protected:
		LevelReader213() = default;
		
	public:
		inline static LevelReader213* getInstance()
		{
			static LevelReader213* instance = new LevelReader213();
			return instance;
		}

		inline std::vector<int> getEnumMapKeys() const override
		{
			std::vector<int> extTypes = {
				(int)LevelType::LEVEL_213,
			};
			return extTypes;
		}
	
		void readHeader(BinaryReader::Buffered& reader, LevelHeaderExternal& outHeader) const override;
		void readBody(BinaryReader::Buffered& reader, const LevelHeaderExternal& extHeader, LevelBodyExternal& outBody) const override;

	};
};
