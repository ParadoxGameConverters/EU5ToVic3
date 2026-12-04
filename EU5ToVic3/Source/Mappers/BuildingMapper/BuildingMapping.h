#ifndef BUILDING_MAPPING_H
#define BUILDING_MAPPING_H
#include "Parser.h"

namespace mappers
{
class BuildingMapping: commonItems::parser
{
  public:
	explicit BuildingMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Buildings() const { return eu5Buildings; }
	[[nodiscard]] const auto& getRawMaterials() const { return rawMaterials; }
	[[nodiscard]] const auto& getVic3Buildings() const { return vic3Buildings; }

  private:
	void registerKeys();

	std::set<std::string> eu5Buildings;
	std::set<std::string> rawMaterials; // eu5 location raw materials (wheat, iron...) that nudge the same vic3 buildings.
	std::set<std::string> vic3Buildings;
};
} // namespace mappers

#endif // BUILDING_MAPPING_H