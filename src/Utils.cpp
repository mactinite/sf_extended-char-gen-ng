#include "Utils.h"
#include "LogWrapper.h"

std::string utils::GetPluginFolder()
{
	char    path[MAX_PATH];
	HMODULE hModule = nullptr;  // nullptr == the game EXECUTABLE, not this DLL

	GetModuleFileNameA(hModule, path, MAX_PATH);

	std::string fullPath = path;
	size_t      lastSlash = fullPath.find_last_of("\\/");
	std::string folder = fullPath.substr(0, lastSlash) + "\\Data\\SFSE\\Plugins\\" + std::string(GetPluginName());

	return folder;
}

std::string utils::GetGameDataFolder()
{
	char path[MAX_PATH];
	GetModuleFileNameA(nullptr, path, MAX_PATH);  // game executable path

	std::string fullPath = path;
	size_t      lastSlash = fullPath.find_last_of("\\/");
	return fullPath.substr(0, lastSlash) + "\\Data";
}

std::string utils::GetPluginIniFile()
{
	std::string iniFile = utils::GetPluginFolder() + std::format("\\{}.ini", GetPluginName());
	return iniFile;
}

std::string utils::GetPluginLogFile()
{
	// returned by value — the previous string_view of a temporary only worked
	// because the consumer copied it during static init
	return std::format("{}/{}.log", GetPluginFolder(), GetPluginName());
}

std::string utils::GetCurrentTimeString(std::string fmt)
{
	auto now = std::chrono::system_clock::now();

	std::time_t now_time = std::chrono::system_clock::to_time_t(now);

	std::tm local_time = *std::localtime(&now_time);

	std::ostringstream oss;
	oss << std::put_time(&local_time, fmt.c_str());

	return oss.str();
}

//
// Console reference getters
//

// TODO(v2-ids): these three raw REL::IDs are Address Library V1 (pre-1.15.216)
// and have no V2 mapping yet — the V2 library regenerated the whole ID space.
// Until they are remapped (tools/remap_ids.py, or a debugger session), console
// selection is disabled and everything targets the player.
RE::NiPointer<RE::TESObjectREFR> GetRefrFromHandle(uint32_t handle)
{
	RE::NiPointer<RE::TESObjectREFR> result;
	(void)handle;
	// REL::Relocation<void(RE::NiPointer<RE::TESObjectREFR>&, uint32_t*)> func(REL::ID(72399));  // V1 id
	// func(result, &handle);
	return result;
}

RE::NiPointer<RE::TESObjectREFR> GetConsoleRefr()
{
	// REL::Relocation<uint64_t**>                      consoleReferencesManager(REL::ID(879512));  // V1 id
	// REL::Relocation<uint32_t*(uint64_t*, uint32_t*)> GetConsoleHandle(REL::ID(166314));          // V1 id
	return {};
}

RE::Actor* utils::GetSelActorOrPlayer()
{
	auto sel = GetConsoleRefr();

	if (sel != nullptr and sel.get()->IsActor()) {
		return sel->As<RE::Actor>();
	}

	return RE::PlayerCharacter::GetSingleton();
}

//
// Saving data
//

void utils::saveDataJSON(nlohmann::json data, std::string subfolder, std::string name)
{
	std::string pluginFolder = utils::GetPluginFolder();
	std::string iniFilePath = utils::GetPluginIniFile();

	std::string resPath = pluginFolder + "\\" + subfolder;

	if (!std::filesystem::exists(resPath)) {
		std::filesystem::create_directories(resPath);
	}

	resPath += "\\" + name;

	std::ofstream dataFile(resPath);
	auto          prettyData = data.dump(4);
	dataFile << prettyData;

	dataFile.close();
}

bool utils::caseInsensitiveCompare(const std::string& str, const char* cstr)
{
	size_t strLen = str.size();
	size_t cstrLen = std::strlen(cstr);

	if (strLen != cstrLen) {
		return false;
	}

	for (size_t i = 0; i < strLen; ++i) {
		if (std::tolower(static_cast<unsigned char>(str[i])) !=
			std::tolower(static_cast<unsigned char>(cstr[i]))) {
			return false;
		}
	}
	return true;
}

std::vector<utils::NamedJson> utils::getJsonConfigs(const std::string& subfolderName)
{
	// read-only scan: never create directories here — under MO2 that would
	// materialize empty folders in overwrite on every run
	const auto configDir = std::filesystem::path(utils::GetPluginFolder()) / subfolderName;

	std::vector<NamedJson> configs;

	std::error_code ec;
	if (!std::filesystem::is_directory(configDir, ec)) {
		return configs;
	}

	for (const auto& entry : std::filesystem::directory_iterator(configDir, ec)) {
		if (!entry.is_regular_file(ec)) {
			continue;
		}
		std::string ext = entry.path().extension().string();
		if (!caseInsensitiveCompare(ext, ".json")) {
			continue;
		}
		std::string fileName = entry.path().filename().string();
		try {
			std::ifstream ifs(entry.path());
			configs.push_back({ fileName, nlohmann::json::parse(ifs) });
		} catch (const std::exception& e) {
			logger::info("config {} failed to load: {}", fileName, e.what());
			nlohmann::json dummy;
			dummy["Name"] = fileName + " PARSING ERROR";
			configs.push_back({ fileName, std::move(dummy) });
		}
	}

	std::sort(configs.begin(), configs.end(),
		[](const NamedJson& a, const NamedJson& b) { return a.fileName < b.fileName; });
	return configs;
}
