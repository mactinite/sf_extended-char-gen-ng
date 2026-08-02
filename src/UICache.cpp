#include "UICache.h"

#include <nlohmann/json.hpp>

#include "LogWrapper.h"

namespace
{
	void collectListedMorphs(const nlohmann::json& config,
	                         std::unordered_set<std::string>& out)
	{
		for (const char* key : { "HiddenMorphs" }) {
			if (config.contains(key) && config[key].is_array())
				for (const auto& n : config[key])
					if (n.is_string())
						out.insert(n.get<std::string>());
		}
		if (!config.contains("Layout") || !config["Layout"].is_array())
			return;
		for (const auto& part : config["Layout"]) {
			for (const char* key : { "Morph", "MorphMin", "MorphMax" }) {
				const auto name = part.value(key, std::string());
				if (!name.empty())
					out.insert(name);
			}
		}
	}
}

void UICache::Rebuild()
{
	chargenConfigs = utils::getJsonConfigs("Chargen");
	presets = utils::getJsonConfigs("Presets");

	configListedMorphs.clear();
	for (const auto& config : chargenConfigs)
		collectListedMorphs(config.data, configListedMorphs);

	discovered = discovery::ScanChargenMorphs(
		utils::GetGameDataFolder(), discovery::VanillaBaseline(), configListedMorphs);

	tabLabels.clear();
	tabLabels.reserve(chargenConfigs.size() + 1);
	tabLabels.emplace_back("Discovered");
	for (const auto& config : chargenConfigs) {
		auto name = config.data.value("Name", std::string());
		if (name.empty())
			name = config.fileName;
		// "##<fileName>" keeps ImGui IDs unique when configs share a Name
		tabLabels.push_back(name + "##" + config.fileName);
	}
	tabHeaderPtrs.clear();
	tabHeaderPtrs.reserve(tabLabels.size());
	for (const auto& label : tabLabels)
		tabHeaderPtrs.push_back(label.c_str());

	logger::info("UI cache: {} configs, {} presets, {} discovered groups",
		chargenConfigs.size(), presets.size(), discovered.groups.size());
}

void UICache::ReloadPresets()
{
	presets = utils::getJsonConfigs("Presets");
}
