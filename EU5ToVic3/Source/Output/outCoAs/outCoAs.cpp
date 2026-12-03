#include "outCoAs.h"
#include "CommonFunctions.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include <fstream>

namespace
{
void outDoubles(std::ostream& output, const std::string& key, const std::vector<double>& values)
{
	if (values.empty())
		return;
	output << key << " = { ";
	for (const auto& value: values)
		output << value << " ";
	output << "} ";
}

void outInstance(std::ostream& output, const std::string& indent, const V3::EmblemInstance& instance)
{
	output << indent << "instance = { ";
	outDoubles(output, "position", instance.position);
	outDoubles(output, "scale", instance.scale);
	outDoubles(output, "offset", instance.offset);
	if (instance.rotation)
		output << "rotation = " << *instance.rotation << " ";
	if (instance.depth)
		output << "depth = " << *instance.depth << " ";
	output << "}\n";
}

void outColors(std::ostream& output, const std::string& indent, const std::map<std::string, std::string>& colors)
{
	for (const auto& [colorKey, color]: colors)
		output << indent << colorKey << " = " << color << "\n";
}

void outEmblem(std::ostream& output, const std::string& indent, const std::string& key, const V3::Emblem& emblem)
{
	output << indent << key << " = {\n";
	output << indent << "\ttexture = \"" << emblem.texture << "\"\n";
	outColors(output, indent + "\t", emblem.colors);
	if (!emblem.mask.empty())
	{
		output << indent << "\tmask = { ";
		for (const auto& mask: emblem.mask)
			output << mask << " ";
		output << "}\n";
	}
	for (const auto& instance: emblem.instances)
		outInstance(output, indent + "\t", instance);
	output << indent << "}\n";
}

void outCoatOfArms(std::ostream& output, const std::string& indent, const V3::CoatOfArms& coa)
{
	if (!coa.parent.empty())
		output << indent << "parent = \"" << coa.parent << "\"\n";
	if (!coa.pattern.empty())
		output << indent << "pattern = \"" << coa.pattern << "\"\n";
	outColors(output, indent, coa.colors);
	for (const auto& emblem: coa.texturedEmblems)
		outEmblem(output, indent, "textured_emblem", emblem);
	for (const auto& emblem: coa.coloredEmblems)
		outEmblem(output, indent, "colored_emblem", emblem);
	for (const auto& sub: coa.subs)
	{
		output << indent << "sub = {\n";
		outCoatOfArms(output, indent + "\t", sub);
		output << indent << "}\n";
	}
	for (const auto& instance: coa.instances)
		outInstance(output, indent, instance);
}
} // namespace

void OUT::outCoatsOfArms(std::ostream& output, const std::map<std::string, V3::CoatOfArms>& coatsOfArms)
{
	for (const auto& [key, coa]: coatsOfArms)
	{
		output << key << " = {\n";
		outCoatOfArms(output, "\t", coa);
		output << "}\n";
	}
}

void OUT::exportCoAs(const std::filesystem::path& outputName, const std::map<std::string, V3::CoatOfArms>& coatsOfArms)
{
	std::filesystem::create_directories("output" / outputName / "common/coat_of_arms/coat_of_arms");
	std::ofstream output("output" / outputName / "common/coat_of_arms/coat_of_arms/99_converted_coas.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/coat_of_arms/coat_of_arms/99_converted_coas.txt");
	output << commonItems::utf8BOM;
	outCoatsOfArms(output, coatsOfArms);
	output.close();
	Log(LogLevel::Info) << "<< " << coatsOfArms.size() << " coats of arms written.";

	// Decentralized World's tribes bring their own.
	const std::filesystem::path dwCoAs = "configurables/decentralized_world/common/coat_of_arms/coat_of_arms";
	if (commonItems::DoesFolderExist(dwCoAs))
		for (const auto& file: commonItems::GetAllFilesInFolder(dwCoAs))
			std::filesystem::copy_file(dwCoAs / file,
				 "output" / outputName / "common/coat_of_arms/coat_of_arms" / file,
				 std::filesystem::copy_options::overwrite_existing);
}

void OUT::copyCoATextures(const std::filesystem::path& outputName, const std::map<std::filesystem::path, std::filesystem::path>& textures)
{
	auto counter = 0;
	for (const auto& [target, source]: textures)
	{
		const auto targetPath = "output" / outputName / target;
		std::filesystem::create_directories(targetPath.parent_path());
		try
		{
			if (std::filesystem::copy_file(source, targetPath, std::filesystem::copy_options::overwrite_existing))
				++counter;
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Could not copy " << source.string() << " to " << targetPath.string() << ": " << e.what();
		}
	}
	Log(LogLevel::Info) << "<< " << counter << " coat of arms textures copied from EU5.";
}
