#ifndef MERGE_BLOCK_H
#define MERGE_BLOCK_H
#include "Parser.h"
#include <set>
#include <vector>

namespace mappers
{
class MergeBlock: commonItems::parser
{
  public:
	MergeBlock() = default;
	explicit MergeBlock(std::istream& theStream);

	using commonItems::parser::foundScalar;								  // a lone value instead of a block
	[[nodiscard]] const auto& getMasters() const { return masters; } // the first one alive is the master
	[[nodiscard]] const auto& getSlaves() const { return slaves; }
	[[nodiscard]] const auto& getRegions() const { return regions; }
	[[nodiscard]] auto shouldMerge() const { return merge; }

  private:
	void registerKeys();

	std::vector<std::string> masters; // Partitions and renames: Bavaria may well be Upper Bavaria by now.
	std::set<std::string> slaves;
	std::set<std::string> regions; // EU5 provinces, areas, regions, subcontinents or continents: whoever has a capital in there.
	bool merge = false;
};
} // namespace mappers

#endif // MERGE_BLOCK_H
