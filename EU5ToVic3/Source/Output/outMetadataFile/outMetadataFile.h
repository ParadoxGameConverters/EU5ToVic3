#ifndef OUT_METADATA_FILE_H
#define OUT_METADATA_FILE_H
#include "ConverterVersion.h"
#include <filesystem>
#include <ostream>

namespace OUT
{
void outMetadataFile(std::ostream& output, const std::filesystem::path& outName, const commonItems::ConverterVersion& converterVersion);
void exportMetadataFile(const std::filesystem::path& outputName, const commonItems::ConverterVersion& converterVersion);

} // namespace OUT

#endif // OUT_METADATA_FILE_H
