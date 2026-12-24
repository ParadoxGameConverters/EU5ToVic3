#include "Helpers/DefinitionOperation.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <sstream>

namespace
{
using enum helpers::DefinitionOperation;

struct Thing
{
	std::string name;
	int value = 0;
};

// Things add up when injected.
std::map<std::string, Thing> apply(const helpers::DefinitionOperation operation, const std::string& name)
{
	std::map<std::string, Thing> things{{"old", {"old", 1}}};
	Thing thing;
	thing.name = name;
	thing.value = 10;
	helpers::applyDefinition(
		 things,
		 operation,
		 thing,
		 [](Thing& target, const Thing& source) {
			 target.value += source.value;
		 },
		 "thing");
	return things;
}
} // namespace

TEST(Helpers_DefinitionOperationTests, keysSplitIntoOperationAndName)
{
	EXPECT_EQ(std::pair(Assign, std::string("old")), helpers::splitDefinitionKey("old"));
	EXPECT_EQ(std::pair(Inject, std::string("old")), helpers::splitDefinitionKey("INJECT:old"));
	EXPECT_EQ(std::pair(Replace, std::string("old")), helpers::splitDefinitionKey("REPLACE:old"));
	EXPECT_EQ(std::pair(TryInject, std::string("old")), helpers::splitDefinitionKey("TRY_INJECT:old"));
	EXPECT_EQ(std::pair(TryReplace, std::string("old")), helpers::splitDefinitionKey("TRY_REPLACE:old"));
	EXPECT_EQ(std::pair(InjectOrCreate, std::string("old")), helpers::splitDefinitionKey("INJECT_OR_CREATE:old"));
	EXPECT_EQ(std::pair(ReplaceOrCreate, std::string("old")), helpers::splitDefinitionKey("REPLACE_OR_CREATE:old"));
}

TEST(Helpers_DefinitionOperationTests, existingDefinitionsAreReplacedOrInjectedInto)
{
	for (const auto operation: {Assign, Replace, TryReplace, ReplaceOrCreate})
		EXPECT_EQ(10, apply(operation, "old").at("old").value);
	for (const auto operation: {Inject, TryInject, InjectOrCreate})
		EXPECT_EQ(11, apply(operation, "old").at("old").value);
}

TEST(Helpers_DefinitionOperationTests, missingDefinitionsAreMadeOnlyOnRequest)
{
	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	for (const auto operation: {Assign, ReplaceOrCreate, InjectOrCreate})
		EXPECT_EQ(10, apply(operation, "new").at("new").value);
	for (const auto operation: {TryInject, TryReplace})
		EXPECT_FALSE(apply(operation, "new").contains("new"));
	EXPECT_TRUE(log.str().empty());

	for (const auto operation: {Inject, Replace})
		EXPECT_FALSE(apply(operation, "new").contains("new"));
	std::cout.rdbuf(cout_buffer);
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] INJECT requested for missing thing new."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] REPLACE requested for missing thing new."));
}
