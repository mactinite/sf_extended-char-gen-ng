-- include subprojects
includes("lib/commonlibsf")

-- set project constants
set_project("ExtendedChargen")
set_version("1.2.0")
set_license("GPL-3.0")
set_languages("c++23")

-- add common rules
add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")

-- third-party packages (clipboardxx + betterapi are vendored headers in src/)
add_requires("nlohmann_json", "tbb", "microsoft-detours")
add_requires("spdlog v1.16.0", { configs = { header_only = false, wchar = true, std_format = true } })

-- define targets
target("ExtendedChargen")
    add_rules("commonlibsf.plugin", {
        name = "ExtendedChargen",
        author = "Deveris256 (1.16+ fork by mactinite)",
        description = "Extended character generation: body/face morph sliders, AVM tints and presets via BetterConsole"
    })

    add_defines("NOMINMAX")
    add_packages("nlohmann_json", "spdlog", "tbb", "microsoft-detours")

    -- add src files
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/PCH.h")
