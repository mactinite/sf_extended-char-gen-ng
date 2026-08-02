#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

namespace discovery
{
	// One morph.dat's worth of non-vanilla morphs.
	struct DiscoveredGroup
	{
		std::string              label;   // path relative to Data/meshes/morphs, forward slashes
		int                      gender;  // config-schema semantics: 0 both, 1 male, 2 female
		std::vector<std::string> morphs;  // non-vanilla, globally deduped, sorted
	};

	struct DiscoveryResult
	{
		std::vector<DiscoveredGroup> groups;
		std::size_t                  filesScanned = 0;
		std::size_t                  filesFailed = 0;
		double                       elapsedMs = 0.0;
	};

	// Names-only MDAT header parse (never touches record data).
	// nullopt on malformed/unreadable files.
	std::optional<std::vector<std::string>> ReadMorphDatNames(const std::filesystem::path& file);

	// The embedded vanilla baseline (VanillaMorphNames.gen.h) adjusted by the
	// optional Data/SFSE/Plugins/CharGenExtended/DiscoveryOverrides.json
	// ({"TreatAsVanilla": [...], "TreatAsCustom": [...]}).
	std::unordered_set<std::string> VanillaBaseline();

	// Scan Data/meshes/morphs/**/chargen/*/morph.dat (loose files; MO2's VFS
	// overlays enabled mods). configListedNames = morphs any Chargen config
	// already curates — those never appear in Discovered.
	DiscoveryResult ScanChargenMorphs(const std::filesystem::path&           dataRoot,
	                                  const std::unordered_set<std::string>& vanillaNames,
	                                  const std::unordered_set<std::string>& configListedNames);
}
