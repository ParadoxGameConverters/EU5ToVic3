#ifndef NATION_MERGE_MAPPER_H
#define NATION_MERGE_MAPPER_H
#include "MergeBlock.h"
#include "Parser.h"
#include <vector>

/* merge_nations.txt glues EU5 countries together before anything else happens to them. Each block names one master, and whom it eats:
 * slaves by tag, and every lesser country whose capital lies in one of its regions. merge_shogunate is special: it folds the
 * japanese_shogunate international organization (shogun, emperor, daimyos and all) into Japan.
 */

namespace mappers
{
class NationMergeMapper: commonItems::parser
{
  public:
	NationMergeMapper() = default;

	void loadNationMerge(const std::filesystem::path& filePath);
	void loadNationMerge(std::istream& theStream);

	[[nodiscard]] const auto& getMergeBlocks() const { return mergeBlocks; }
	[[nodiscard]] auto getMergeShogunate() const { return mergeShogunate; }
	[[nodiscard]] const auto& getShogunateMaster() const { return shogunateMaster; }

  private:
	void registerKeys();

	std::vector<MergeBlock> mergeBlocks;
	bool mergeShogunate = false;
	std::string shogunateMaster; // if it's alive. Otherwise the shogun's own country.
};
} // namespace mappers

#endif // NATION_MERGE_MAPPER_H
