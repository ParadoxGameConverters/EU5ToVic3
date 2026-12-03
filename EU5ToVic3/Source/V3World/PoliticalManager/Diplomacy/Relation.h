#ifndef RELATION_H
#define RELATION_H
#include <algorithm>
#include <string>

namespace V3
{
class Relation
{
  public:
	Relation(std::string _target): target(std::move(_target)) {}

	void setRelations(int value) { relations = std::clamp(value, -100, 100); }
	void increaseRelations(int value) { relations = std::clamp(relations + value, -100, 100); } // Vic3 knows nothing beyond +-100.

	[[nodiscard]] const auto& getTarget() const { return target; }
	[[nodiscard]] auto getRelations() const { return relations; }

  private:
	std::string target;
	int relations = 0; // EU5 keeps no opinion worth a number, so we start from neutral and let agreements and rivalries do the talking.
};
} // namespace V3

#endif // RELATION_H
