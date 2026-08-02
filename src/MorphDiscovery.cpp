#include "MorphDiscovery.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>

#include <nlohmann/json.hpp>

#include "LogWrapper.h"
#include "Utils.h"
#include "VanillaMorphNames.gen.h"

namespace
{
	constexpr std::uint32_t kMaxKeys = 128;   // 4x32-bit marker cap in the format
	constexpr std::uint32_t kMaxNameLen = 256;

	bool iequals(std::string_view a, std::string_view b)
	{
		return a.size() == b.size() &&
		       std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
			       return std::tolower(static_cast<unsigned char>(x)) ==
			              std::tolower(static_cast<unsigned char>(y));
		       });
	}

	// gender from the path: exact segment match only — "female" contains
	// "male", so substring tests are wrong by construction
	int genderFromPath(const std::filesystem::path& relative)
	{
		for (const auto& part : relative) {
			const auto s = part.string();
			if (iequals(s, "female"))
				return 2;
			if (iequals(s, "male"))
				return 1;
		}
		const auto stem = relative.parent_path().filename().string();
		if (stem.size() >= 2) {
			const auto tail = stem.substr(stem.size() - 2);
			if (iequals(tail, "_f"))
				return 2;
			if (iequals(tail, "_m"))
				return 1;
		}
		return 0;
	}
}

std::optional<std::vector<std::string>> discovery::ReadMorphDatNames(const std::filesystem::path& file)
{
	std::ifstream f(file, std::ios::binary);
	if (!f)
		return std::nullopt;

	char          magic[4] = {};
	std::uint32_t numAxis = 0, numVerts = 0, numKeys = 0;
	f.read(magic, 4);
	f.read(reinterpret_cast<char*>(&numAxis), 4);
	f.read(reinterpret_cast<char*>(&numVerts), 4);
	f.read(reinterpret_cast<char*>(&numKeys), 4);
	if (!f || std::memcmp(magic, "MDAT", 4) != 0 || numAxis != 3 || numKeys > kMaxKeys)
		return std::nullopt;

	std::vector<std::string> names;
	names.reserve(numKeys);
	for (std::uint32_t i = 0; i < numKeys; ++i) {
		std::uint32_t len = 0;
		f.read(reinterpret_cast<char*>(&len), 4);
		if (!f || len > kMaxNameLen)
			return std::nullopt;
		std::string name(len, '\0');
		f.read(name.data(), len);
		if (!f)
			return std::nullopt;
		names.push_back(std::move(name));
	}
	return names;  // record/offset sections intentionally never read
}

std::unordered_set<std::string> discovery::VanillaBaseline()
{
	std::unordered_set<std::string> baseline;
	for (const char* name : kVanillaChargenMorphNames)
		baseline.emplace(name);

	const auto overridesPath =
		std::filesystem::path(utils::GetPluginFolder()) / "DiscoveryOverrides.json";
	std::error_code ec;
	if (std::filesystem::is_regular_file(overridesPath, ec)) {
		try {
			std::ifstream  ifs(overridesPath);
			nlohmann::json j = nlohmann::json::parse(ifs);
			for (const auto& n : j.value("TreatAsVanilla", nlohmann::json::array()))
				baseline.emplace(n.get<std::string>());
			for (const auto& n : j.value("TreatAsCustom", nlohmann::json::array()))
				baseline.erase(n.get<std::string>());
		} catch (const std::exception& e) {
			logger::info("DiscoveryOverrides.json ignored: {}", e.what());
		}
	}
	return baseline;
}

discovery::DiscoveryResult discovery::ScanChargenMorphs(
	const std::filesystem::path&           dataRoot,
	const std::unordered_set<std::string>& vanillaNames,
	const std::unordered_set<std::string>& configListedNames)
{
	const auto      start = std::chrono::steady_clock::now();
	DiscoveryResult result;

	const auto      morphsRoot = dataRoot / "meshes" / "morphs";
	std::error_code ec;
	if (!std::filesystem::is_directory(morphsRoot, ec))
		return result;

	// collect + sort first: deterministic group order and dedupe winners
	std::vector<std::filesystem::path> files;
	for (auto it = std::filesystem::recursive_directory_iterator(
	         morphsRoot, std::filesystem::directory_options::skip_permission_denied, ec);
	     it != std::filesystem::end(it); it.increment(ec)) {
		if (ec) {
			ec.clear();
			continue;
		}
		if (!it->is_regular_file(ec))
			continue;
		if (!iequals(it->path().filename().string(), "morph.dat"))
			continue;
		const auto rel = std::filesystem::relative(it->path(), morphsRoot, ec);
		bool       inChargen = false;
		for (const auto& part : rel)
			if (iequals(part.string(), "chargen")) {
				inChargen = true;
				break;
			}
		if (inChargen)
			files.push_back(it->path());
	}
	std::sort(files.begin(), files.end());

	std::unordered_set<std::string> seen;
	for (const auto& file : files) {
		++result.filesScanned;
		auto names = ReadMorphDatNames(file);
		if (!names) {
			++result.filesFailed;
			logger::info("morph.dat unreadable: {}", file.string());
			continue;
		}
		DiscoveredGroup group;
		for (auto& name : *names) {
			if (vanillaNames.contains(name) || configListedNames.contains(name) ||
			    seen.contains(name))
				continue;
			seen.insert(name);
			group.morphs.push_back(std::move(name));
		}
		if (group.morphs.empty())
			continue;
		std::sort(group.morphs.begin(), group.morphs.end());
		const auto rel = std::filesystem::relative(file.parent_path(), morphsRoot, ec);
		group.label = rel.generic_string();
		group.gender = genderFromPath(std::filesystem::relative(file, morphsRoot, ec));
		result.groups.push_back(std::move(group));
	}

	result.elapsedMs = std::chrono::duration<double, std::milli>(
		std::chrono::steady_clock::now() - start).count();
	logger::info("morph discovery: {} files, {} groups, {:.1f} ms",
		result.filesScanned, result.groups.size(), result.elapsedMs);
	return result;
}
