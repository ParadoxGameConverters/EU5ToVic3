#ifndef COLONIAL_CLEANUP_MAPPER_H
#define COLONIAL_CLEANUP_MAPPER_H
#include "Parser.h"
#include <set>

/* colonial_cleanup.txt names the EU5 regions (of any size, usually sub_continents) where colonial powers give up their direct
 * holdings to their own colonies. Each region is a "continent" of its own: a colony only takes land on the one it sits on.
 */

namespace mappers
{
class ColonialCleanupMapper: commonItems::parser
{
  public:
	ColonialCleanupMapper() = default;

	void loadColonialCleanup(const std::filesystem::path& filePath);
	void loadColonialCleanup(std::istream& theStream);

	[[nodiscard]] const auto& getRegions() const { return regions; }

  private:
	void registerKeys();

	std::set<std::string> regions;
};
} // namespace mappers

#endif // COLONIAL_CLEANUP_MAPPER_H
