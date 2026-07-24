# CharGenExtended

Next-generation character creation for **Starfield 1.16.244+**. An SFSE
plugin aiming to be a full replacement for CharGenMenu + ExtendedChargen:
custom morph sliders, AVM tints, headparts, JSON presets — and, eventually,
those custom sliders integrated directly into the vanilla in-game character
creation screen.

This project continues from the
[ExtendedChargen 1.16+ fork](https://github.com/mactinite/sf_extended-char-gen-xse)
(itself a port of
[deveris256/sf_extended_chargen](https://github.com/deveris256/sf_extended_chargen)
to the maintained [libxse CommonLibSF](https://github.com/libxse/commonlibsf)).
The fork stays as-is as a stable port; new feature work happens here.

## Roadmap

- [ ] **Revamped UI** — restructure the BetterConsole overlay editor
- [ ] **More features** — expanded slider/config system beyond the original
  ExtendedChargen feature set
- [ ] **In-game chargen integration** — surface custom sliders inside the
  vanilla character creation menu, replacing CharGenMenu
- [ ] restore console-selected NPC targeting and actor-refresh events
  (V2 Address Library IDs pending, marked `TODO(v2-ids)` in source)

## Current state

Feature parity with the ExtendedChargen 1.16+ fork: a live
character-appearance editor rendered as a
[BetterConsole](https://www.nexusmods.com/starfield/mods/3683) overlay —
morph sliders (including the body weight triangle and custom named body
morphs), facebones, AVM tints (eye/hair/skin), headparts, and JSON presets.
Declares Address Library V2 version independence, so it loads on any game
version the installed Address Library covers.

## Runtime requirements

- [SFSE](https://github.com/ianpatt/sfse) for your game version
- [Address Library for SFSE Plugins](https://www.nexusmods.com/starfield/mods/3256)
  (must include the versionlib bin for your game version)
- [BetterConsole](https://www.nexusmods.com/starfield/mods/3683) — hosts the
  overlay UI (open with the console key / F1)

Install like any SFSE plugin: `Data\SFSE\Plugins\CharGenExtended.dll`
(mod-manager friendly). Custom slider configs and presets live next to the
DLL under `Chargen\` and `Presets\`.

## Building

Requirements:

- [XMake](https://xmake.io) 3.0+
- Visual Studio 2022 with the Desktop C++ workload (C++23; MSVC or Clang-CL)

```bat
git clone --recurse-submodules https://github.com/mactinite/CharGenExtended
cd CharGenExtended
xmake f -m releasedbg -y
xmake -y
```

Output: `build\windows\x64\releasedbg\CharGenExtended.dll`.

Dependencies are pulled automatically by xmake/xrepo:

| library | how | notes |
| --- | --- | --- |
| [libxse/commonlibsf](https://github.com/libxse/commonlibsf) | git submodule (`lib/commonlibsf`) | includes `commonlib-shared` (nested submodule) |
| [nlohmann_json](https://github.com/nlohmann/json) | xrepo | configs + presets |
| [spdlog](https://github.com/gabime/spdlog) | xrepo, pinned **v1.16.0** (std_format, wchar) | must match commonlib-shared's pin |
| [Microsoft Detours](https://github.com/microsoft/Detours) | xrepo (`microsoft-detours`) | function hooking |
| [betterapi.h](https://github.com/SomeCrazyGuy/Starfield-Console-Replacer) | vendored in `src/` | BetterConsole plugin API |
| [clipboardxx](https://github.com/Arian8j2/ClipboardXX) | vendored in `src/` (+ `src/detail/`) | clipboard support |

## Credits

- **[Deveris256](https://github.com/deveris256)** — the original ExtendedChargen;
  the core editor features originate there
- **[libxse](https://github.com/libxse)** — the maintained CommonLibSF /
  commonlib-shared this plugin builds on
- **[SomeCrazyGuy](https://github.com/SomeCrazyGuy)** — BetterConsole and the
  betterapi plugin API
- **[ianpatt](https://github.com/ianpatt)** — SFSE
- the Starfield Address Library maintainers

## License

GPL-3.0 with the CommonLibSF modding/linking exceptions — see
[LICENSE](LICENSE) and [EXCEPTIONS](EXCEPTIONS). When you distribute binaries
of this plugin you must provide access to the corresponding source.
