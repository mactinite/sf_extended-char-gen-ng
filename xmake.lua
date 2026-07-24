-- include subprojects
includes("lib/commonlibsf")

-- set project constants
set_project("CharGenExtended")
set_version("2.0.0")
set_license("GPL-3.0")
set_languages("c++23")

-- add common rules
add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")

-- third-party packages (clipboardxx + betterapi are vendored headers in src/)
add_requires("nlohmann_json", "microsoft-detours")
add_requires("spdlog v1.16.0", { configs = { header_only = false, wchar = true, std_format = true } })

-- define targets
target("CharGenExtended")
    add_rules("commonlibsf.plugin", {
        name = "CharGenExtended",
        author = "mactinite (based on ExtendedChargen by Deveris256)",
        description = "Next-generation character creation: custom morph sliders, AVM tints, presets and in-game chargen integration"
    })

    add_defines("NOMINMAX")
    add_packages("nlohmann_json", "spdlog", "microsoft-detours")

    -- add src files
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/PCH.h")
