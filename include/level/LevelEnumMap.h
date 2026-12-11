#pragma once

#include "EnumMap.h"
#include "level/LevelReader.h"
#include "level/types/LevelReader20x.h"
#include "level/types/LevelReader212.h"
#include "level/types/LevelReader213.h"

namespace WarframeExporter::Level
{
	const static EnumMap<LevelReader> g_enumMapLevel = EnumMap<LevelReader>()
		.registerClass(LevelReader20x::getInstance())
		.registerClass(LevelReader212::getInstance())
		.registerClass(LevelReader213::getInstance());
}
