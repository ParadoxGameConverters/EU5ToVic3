#include "outDiplomacy.h"
#include "CommonFunctions.h"
#include "PoliticalManager/Country/Country.h"
#include <fstream>
#include <ranges>

namespace
{
void outAgreement(std::ostream& output, const V3::Agreement& agreement)
{
	output << "\tc:" << agreement.first << " ?= {\n";
	output << "\t\tcreate_diplomatic_pact = {\n";
	output << "\t\t\tcountry = c:" << agreement.second << "\n";
	output << "\t\t\ttype = " << agreement.type << "\n";
	output << "\t\t}\n";
	output << "\t}\n";
	if (agreement.libertyDesire)
	{
		output << "\tc:" << agreement.second << " ?= {\n";
		output << "\t\tadd_liberty_desire = " << *agreement.libertyDesire << "\n";
		output << "\t}\n";
	}
}

void outCountryRelations(std::ostream& output, const std::string& tag, const std::map<std::string, V3::Relation>& relations)
{
	output << "\tc:" << tag << " ?= {\n";
	for (const auto& [target, relation]: relations)
		output << "\t\tset_relations = { country = c:" << target << " value = " << relation.getRelations() << " }\n";
	output << "\t}\n";
}

void outCountryRivals(std::ostream& output, const std::string& tag, const std::set<std::string>& rivals)
{
	output << "\tc:" << tag << " ?= {\n";
	for (const auto& rival: rivals)
	{
		output << "\t\tcreate_diplomatic_pact = {\n";
		output << "\t\t\tcountry = c:" << rival << "\n";
		output << "\t\t\ttype = rivalry\n";
		output << "\t\t}\n";
	}
	output << "\t}\n";
}

void outCountryTruces(std::ostream& output, const std::string& tag, const std::map<std::string, int>& truces)
{
	output << "\tc:" << tag << " ?= {\n";
	for (const auto& [target, duration]: truces)
	{
		output << "\t\tcreate_bidirectional_truce = {\n";
		output << "\t\t\tcountry = c:" << target << "\n";
		output << "\t\t\tmonths = " << duration << "\n";
		output << "\t\t}\n";
	}
	output << "\t}\n";
}

void outTreaty(std::ostream& output, const V3::Treaty& treaty, const std::string& indent)
{
	output << indent << "create_treaty = {\n";
	output << indent << "\tfirst_country = c:" << treaty.first << "\n";
	output << indent << "\tsecond_country = c:" << treaty.second << "\n";
	output << "\n";
	output << indent << "\tis_draft = no\n";
	output << indent << "\tentered_into_force_on = " << treaty.start_date << "\n";
	output << indent << "\tbinding_period = { years = " << treaty.bindingYears << " }\n";
	output << "\n";
	output << indent << "\tarticles_to_create = {\n";
	for (const auto& article: treaty.articles)
	{
		output << indent << "\t\t{\n";
		output << indent << "\t\t\tarticle = " << article.article << "\n";
		if (!article.source.empty())
			output << indent << "\t\t\tsource_country = c:" << article.source << "\n";
		if (!article.target.empty())
			output << indent << "\t\t\ttarget_country = c:" << article.target << "\n";
		if (!article.state.empty())
			output << indent << "\t\t\tinputs = { { state = s:" << article.state << ".region_state:" << article.source << " } }\n";
		output << indent << "\t\t}\n";
	}
	output << indent << "\t}\n";
	output << indent << "}\n";
}

void outPowerBloc(std::ostream& output, const V3::PowerBloc& bloc)
{
	output << "\tc:" << bloc.owner << " ?= {\n";
	output << "\t\tcreate_power_bloc = {\n";
	output << "\t\t\tname = " << bloc.name << "\n";
	if (bloc.color)
		output << "\t\t\tmap_color " << *bloc.color << "\n";
	output << "\t\t\tfounding_date = " << bloc.start_date << "\n";
	output << "\t\t\tidentity = " << bloc.identity << "\n";
	output << "\t\t\tprinciple = " << bloc.principle << "\n";
	output << "\t\t\t\n";
	for (const auto& member: bloc.members)
	{
		output << "\t\t\tmember = c:" << member << "\n";
	}
	output << "\t\t}\n";
	// Further principles only with Sphere of Influence, the way vanilla does it.
	if (!bloc.dlcPrinciples.empty())
	{
		output << "\t\tif = {\n";
		output << "\t\t\tlimit = {\n";
		output << "\t\t\t\thas_dlc_feature = power_bloc_features\n";
		output << "\t\t\t}\n";
		output << "\t\t\tpower_bloc = {\n";
		for (const auto& principle: bloc.dlcPrinciples)
			output << "\t\t\t\tadd_principle = " << principle << "\n";
		output << "\t\t\t}\n";
		output << "\t\t}\n";
	}
	output << "\t}\n\n";
}

void outDiplomaticPlay(std::ostream& output, const V3::DiplomaticPlay& play)
{
	output << "\tc:" << play.initiator << " ?= {\n";
	output << "\t\tcreate_diplomatic_play = {\n";
	if (play.isOverState())
		output << "\t\t\ttarget_state = c:" << play.target << ".capital\n";
	else
		output << "\t\t\ttarget_country = c:" << play.target << "\n";
	output << "\t\t\twar = yes\n";
	if (play.isRevolution())
		output << "\t\t\tannex_as_civil_war = yes\n";
	output << "\t\t\ttype = " << play.type << "\n";
	output << "\t\t}\n";
	if (!play.initiatorBackers.empty() || !play.targetBackers.empty())
	{
		output << "\t\trandom_diplomatic_play = {\n";
		output << "\t\t\tlimit = { initiator = c:" << play.initiator << " target = c:" << play.target << " }\n";
		for (const auto& backer: play.initiatorBackers)
			output << "\t\t\tadd_initiator_backers = { c:" << backer << " }\n";
		for (const auto& backer: play.targetBackers)
			output << "\t\t\tadd_target_backers = { c:" << backer << " }\n";
		output << "\t\t}\n";
	}
	output << "\t}\n";
}

std::ofstream openHistoryFile(const std::filesystem::path& outputName, const std::string& folder, const std::string& fileName)
{
	std::filesystem::create_directories("output" / outputName / "common/history" / folder);
	std::ofstream output("output" / outputName / "common/history" / folder / fileName);
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/history/" + folder + "/" + fileName);
	output << commonItems::utf8BOM;
	return output;
}
} // namespace

void OUT::outSubjects(std::ostream& output, const std::vector<V3::Agreement>& agreements, const std::set<std::string>& subjectTypes)
{
	output << "DIPLOMACY = {\n";
	for (const auto& agreement: agreements)
		if (subjectTypes.contains(agreement.type))
			outAgreement(output, agreement);
	output << "}\n";
}

void OUT::outEmbargoes(std::ostream& output, const std::vector<V3::Agreement>& agreements)
{
	output << "DIPLOMACY = {\n";
	for (const auto& agreement: agreements)
		if (agreement.type == "embargo")
			outAgreement(output, agreement);
	output << "}\n";
}

void OUT::outRelations(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	output << "DIPLOMACY = {\n";
	for (const auto& country: countries | std::views::values)
		if (!country->getRelations().empty())
			outCountryRelations(output, country->getTag(), country->getRelations());
	output << "}\n";
}

void OUT::outRivals(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	output << "DIPLOMACY = {\n";
	for (const auto& country: countries | std::views::values)
		if (!country->getRivals().empty())
			outCountryRivals(output, country->getTag(), country->getRivals());
	output << "}\n";
}

void OUT::outTruces(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	output << "DIPLOMACY = {\n";
	for (const auto& country: countries | std::views::values)
		if (!country->getTruces().empty())
			outCountryTruces(output, country->getTag(), country->getTruces());
	output << "}\n";
}

void OUT::outTreaties(std::ostream& output, const std::vector<V3::Treaty>& treaties)
{
	output << "TREATIES = {\n";
	for (const auto& treaty: treaties)
	{
		if (treaty.articles.empty())
			continue;
		if (treaty.dlcFeatures.empty())
		{
			outTreaty(output, treaty, "\t");
			continue;
		}
		// Some articles only exist with DLC. Vanilla wraps such treaties like so.
		output << "\tif = {\n";
		output << "\t\tlimit = {\n";
		output << "\t\t\tOR = {\n";
		for (const auto& feature: treaty.dlcFeatures)
			output << "\t\t\t\thas_dlc_feature = " << feature << "\n";
		output << "\t\t\t}\n";
		output << "\t\t}\n";
		outTreaty(output, treaty, "\t\t");
		output << "\t}\n";
	}
	output << "}\n";
}

void OUT::outPowerBlocs(std::ostream& output, const std::vector<V3::PowerBloc>& powerBlocs)
{
	output << "POWER_BLOCS = {\n";
	for (const auto& bloc: powerBlocs)
		outPowerBloc(output, bloc);
	output << "}\n";
}

void OUT::outDiplomaticPlays(std::ostream& output, const std::vector<V3::DiplomaticPlay>& diplomaticPlays)
{
	output << "DIPLOMATIC_PLAYS = {\n";
	for (const auto& play: diplomaticPlays)
		outDiplomaticPlay(output, play);
	output << "}\n";
}

void OUT::exportDiplomacy(const std::filesystem::path& outputName, const V3::PoliticalManager& politicalManager)
{
	auto subjects = openHistoryFile(outputName, "diplomacy", "00_subject_relationships.txt");
	outSubjects(subjects, politicalManager.getAgreements(), politicalManager.getSubjectTypes());
	subjects.close();

	auto embargoes = openHistoryFile(outputName, "diplomacy", "00_embargos.txt");
	outEmbargoes(embargoes, politicalManager.getAgreements());
	embargoes.close();

	auto relations = openHistoryFile(outputName, "diplomacy", "00_relations.txt");
	outRelations(relations, politicalManager.getCountries());
	relations.close();

	auto rivals = openHistoryFile(outputName, "diplomacy", "00_rivalries.txt");
	outRivals(rivals, politicalManager.getCountries());
	rivals.close();

	auto truces = openHistoryFile(outputName, "diplomacy", "00_truces.txt");
	outTruces(truces, politicalManager.getCountries());
	truces.close();

	auto treaties = openHistoryFile(outputName, "treaties", "00_treaties.txt");
	outTreaties(treaties, politicalManager.getTreaties());
	treaties.close();

	auto blocs = openHistoryFile(outputName, "power_blocs", "00_power_blocs.txt");
	outPowerBlocs(blocs, politicalManager.getPowerBlocs());
	blocs.close();

	auto plays = openHistoryFile(outputName, "diplomatic_plays", "00_diplomatic_plays.txt");
	outDiplomaticPlays(plays, politicalManager.getDiplomaticPlays());
	plays.close();
}
