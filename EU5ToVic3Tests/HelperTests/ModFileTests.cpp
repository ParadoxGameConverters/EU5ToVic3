#include "Helpers/ModFile.h"
#include "gtest/gtest.h"
#include <sstream>

namespace
{
std::string readAndRemove(const std::filesystem::path& modFolder, const std::filesystem::path& file)
{
	std::stringstream contents;
	std::ifstream input(modFolder / file);
	contents << input.rdbuf();
	input.close();
	std::filesystem::remove_all(modFolder);
	return contents.str();
}
} // namespace

TEST(Helpers_ModFileTests, FilesAreCreatedWithTheirFolders)
{
	auto output = helpers::createModFile("modFileTest", "some/folder/file.json");
	output << "text";
	output.close();

	EXPECT_EQ("text", readAndRemove("output/modFileTest", "some/folder/file.json"));
}

TEST(Helpers_ModFileTests, ScriptFilesOpenWithABOM)
{
	auto output = helpers::createScriptFile("scriptFileTest", "common/file.txt");
	output << "text";
	output.close();

	EXPECT_EQ(std::string(commonItems::utf8BOM) + "text", readAndRemove("output/scriptFileTest", "common/file.txt"));
}
