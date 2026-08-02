#pragma once
#include <string>
#include <unordered_set>
#include <vector>

#include "MorphDiscovery.h"
#include "Utils.h"

// Everything the per-frame draw callback renders from, loaded off the hot
// path. Threading invariant: Rebuild() is first called at kPostDataLoad
// BEFORE hasLoaded is published (release store); after that first
// publication every mutation happens on the draw thread itself (Rescan /
// preset save), so no lock is needed. Never touch the filesystem per frame.
struct UICache
{
	std::vector<utils::NamedJson>   chargenConfigs;  // Chargen/*.json, sorted
	std::vector<utils::NamedJson>   presets;         // Presets/*.json, sorted
	discovery::DiscoveryResult      discovered;
	std::unordered_set<std::string> configListedMorphs;

	// Custom-chargen tab bar: index 0 = "Discovered", i+1 = chargenConfigs[i].
	// tabLabels own the strings ("Name" or fileName, "##<fileName>"-suffixed
	// for ImGui ID uniqueness); tabHeaderPtrs stay stable between Rebuilds.
	std::vector<std::string> tabLabels;
	std::vector<const char*> tabHeaderPtrs;

	void Rebuild();         // configs -> listed morphs -> discovery -> headers
	void ReloadPresets();   // presets only (after a save)
};
