#ifndef EU5_AGREEMENT_H
#define EU5_AGREEMENT_H
#include "Date.h"
#include "Parser.h"
#include <optional>

/* EU5 keeps its pacts in diplomacy_manager as a flat list of
 *		dependency={ first=897 second=1951 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }
 *		scripted_mutual={ first=333 second=294 named_targets={ { flag=scripted_relation_type target={ type=relation_type object=alliance } } } }
 *		scripted_oneway={ first=761 second=1019 named_targets={ ... object=guarantee ... } start_date=1337.4.1 }
 *		royal_marriage={ first=308 second=289 named_targets={ { flag=first target={ type=char identity=66 } } ... } }
 * First and second are country IDs. For dependencies the first is the overlord and the second the subject. The agreement type is
 * the subject type or relation type in named_targets, or the class of the agreement itself if there's nothing better.
 */

namespace EU5
{
class Agreement: commonItems::parser
{
  public:
	Agreement() = default;
	Agreement(std::istream& theStream, std::string theAgreementClass);

	[[nodiscard]] const auto& getAgreementClass() const { return agreementClass; } // dependency, scripted_mutual...
	[[nodiscard]] const auto& getAgreementType() const { return agreementType; }	 // vassal, alliance, guarantee...
	[[nodiscard]] const auto& getFirstID() const { return firstID; }
	[[nodiscard]] const auto& getSecondID() const { return secondID; }
	[[nodiscard]] const auto& getStartDate() const { return startDate; }

	// linked data
	[[nodiscard]] const auto& getFirstTag() const { return firstTag; }
	[[nodiscard]] const auto& getSecondTag() const { return secondTag; }

	void setFirstTag(const std::string& theTag) { firstTag = theTag; }
	void setSecondTag(const std::string& theTag) { secondTag = theTag; }

  private:
	void registerKeys();
	void parseNamedTarget(std::istream& theStream);

	std::string agreementClass;
	std::string agreementType;
	std::optional<int> firstID;
	std::optional<int> secondID;
	date startDate;

	std::string firstTag;
	std::string secondTag;
};
} // namespace EU5

#endif // EU5_AGREEMENT_H
