#ifndef COA_SUBSTITUTION_MAPPING_H
#define COA_SUBSTITUTION_MAPPING_H
#include "Parser.h"
#include <set>
#include <string>

namespace mappers
{
class CoASubstitutionMapping: commonItems::parser
{
  public:
	CoASubstitutionMapping() = default;
	explicit CoASubstitutionMapping(std::istream& theStream);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] const auto& getEU5Textures() const { return eu5Textures; }
	[[nodiscard]] const auto& getVic3Texture() const { return vic3Texture; }

  private:
	void registerKeys();

	std::set<std::string> eu5Textures;
	std::string vic3Texture;
};
} // namespace mappers

#endif // COA_SUBSTITUTION_MAPPING_H
