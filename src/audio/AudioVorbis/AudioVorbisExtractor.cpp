#include "audio/AudioVorbis/AudioVorbisExtractor.h"

using namespace WarframeExporter::Audio;

AudioVorbisExtractor*
AudioVorbisExtractor::getInstance()
{
	static AudioVorbisExtractor* instance = new AudioVorbisExtractor();
	return instance;
}

void
AudioVorbisExtractor::extract(LotusLib::FileEntry& fileEntry, const LotusLib::PackageCollection& pkgs, const LotusLib::PackagesBin& pkgsBin, const std::filesystem::path& outputPath, const ExtractOptions options)
{
	AudioReader* reader = g_enumMapAudioVorbisReader[fileEntry.commonHeader.type];

	AudioHeader audioHeader;
	reader->readHeader(&fileEntry.header, fileEntry.commonHeader, audioHeader);

	// Catch in a dry run
	findVorbisSetupHeader(audioHeader.channelCount, audioHeader.samplesPerSec);

	AudioBody audioBody;
	reader->readBody(audioHeader, &fileEntry.footer, &fileEntry.body, audioBody);

	if (!options.dryRun)
	{
		std::ofstream out;
		out.open(outputPath, std::ios::binary | std::ios::out | std::ofstream::trunc);
		AudioVorbisExporterOGG::writeData(audioHeader, audioBody, out);
		out.close();
	}
}

void
AudioVorbisExtractor::extract(LotusLib::FileEntry& fileEntry, const LotusLib::PackageCollection& pkgs, const LotusLib::PackagesBin& pkgsBin, std::ostream& outStream, ExtractOptions options)
{
	AudioReader* reader = g_enumMapAudioVorbisReader[fileEntry.commonHeader.type];

	AudioHeader audioHeader;
	reader->readHeader(&fileEntry.header, fileEntry.commonHeader, audioHeader);

	AudioBody audioBody;
	reader->readBody(audioHeader, &fileEntry.footer, &fileEntry.body, audioBody);

	if (!options.dryRun)
		AudioVorbisExporterOGG::writeData(audioHeader, audioBody, outStream);
}
