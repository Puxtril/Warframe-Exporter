#pragma once

#include <vector>
#include <cstdint>
#include <string>

#include "ExporterExceptions.h"

namespace WarframeExporter::Audio
{
	const std::vector<uint8_t>* findVorbisSetupHeader(int channels, int sampleRate);
}