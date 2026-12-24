#ifndef MOD_FILE_H
#define MOD_FILE_H
#include "CommonFunctions.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace helpers
{
// Creates a file of the mod we're writing, output/<mod>/<path>, along with its folder.
[[nodiscard]] inline std::ofstream createModFile(const std::filesystem::path& outputName, const std::filesystem::path& filePath)
{
	const auto fullPath = "output" / outputName / filePath;
	std::filesystem::create_directories(fullPath.parent_path());
	std::ofstream output(fullPath);
	if (!output.is_open())
		throw std::runtime_error("Could not create " + fullPath.string() + "! Is the output folder writable?");
	return output;
}

// Script and localization files open with a BOM.
[[nodiscard]] inline std::ofstream createScriptFile(const std::filesystem::path& outputName, const std::filesystem::path& filePath)
{
	auto output = createModFile(outputName, filePath);
	output << commonItems::utf8BOM;
	return output;
}
} // namespace helpers

#endif // MOD_FILE_H
