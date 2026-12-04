#ifndef OUT_METADATA_FILE_H
#define OUT_METADATA_FILE_H
#include <filesystem>
#include <ostream>

namespace OUT
{
void outMetadataFile(std::ostream& output, const std::filesystem::path& outName);
void exportMetadataFile(const std::filesystem::path& outputName);

} // namespace OUT

#endif // OUT_METADATA_FILE_H
