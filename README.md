# ExtendedChargen (1.16+ fork)

SFSE plugin for **Starfield 1.16.244 and later**: a live character-appearance
editor rendered as a [BetterConsole](https://www.nexusmods.com/starfield/mods/3683)
overlay — morph sliders (including the body weight triangle and custom
named body morphs), facebones, AVM tints (eye/hair/skin), headparts, and
JSON presets.

This is a maintained fork of
[deveris256/sf_extended_chargen](https://github.com/deveris256/sf_extended_chargen),
ported to the actively developed [libxse CommonLibSF](https://github.com/libxse/commonlibsf).
The original supported game ≤ 1.14.74 and stopped loading when the
1.15.216 update regenerated the SFSE Address Library (V2, new ID space).
This fork:

- declares **Address Library V2** version independence — it loads on any game
  version the installed Address Library covers, including future patches,
  instead of hardcoding a runtime whitelist
- builds against current [libxse/commonlibsf](https://github.com/libxse/commonlibsf)
  headers (1.16.244 struct layouts)
- drops the TBB runtime dependency (the original's `tbb12.dll` import fails
  inside the game process) — the plugin has **no bundled runtime DLLs**

## Runtime requirements

- [SFSE](https://github.com/ianpatt/sfse) for your game version
- [Address Library for SFSE Plugins](https://www.nexusmods.com/starfield/mods/3256)
  (must include the versionlib bin for your game version)
- [BetterConsole](https://www.nexusmods.com/starfield/mods/3683) — hosts the
  overlay UI (open with the console key / F1)

Install like any SFSE plugin: `Data\SFSE\Plugins\ExtendedChargen.dll`
(mod-manager friendly). Custom slider configs and presets live next to the
DLL under `Chargen\` and `Presets\`.

## Current limitations (work in progress)

The V2 Address Library regenerated every function ID; a few functions the
original used have no known V2 ID yet. They are cleanly disabled (marked
`TODO(v2-ids)` in the source) rather than guessed:

- **console-selected NPC targeting** — the editor currently targets the
  player only
- **actor-loaded / set3d auto-refresh events** and the **actor-update hook**

`tools/remap_ids.py` is the in-progress V1→V2 ID remapping tool (parses both
versionlib bin formats, mines anchor pairs from libxse's headers).

## Building

Requirements:

- [XMake](https://xmake.io) 3.0+
- Visual Studio 2022 with the Desktop C++ workload (C++23; MSVC or Clang-CL)

```bat
git clone --recurse-submodules <this repo>
cd sf_extended_chargen_ng
xmake f -m releasedbg -y
xmake -y
```

Output: `build\windows\x64\releasedbg\ExtendedChargen.dll`.

Dependencies are pulled automatically by xmake/xrepo:

| library | how | notes |
| --- | --- | --- |
| [libxse/commonlibsf](https://github.com/libxse/commonlibsf) | git submodule (`lib/commonlibsf`) | includes `commonlib-shared` (nested submodule) |
| [nlohmann_json](https://github.com/nlohmann/json) | xrepo | configs + presets |
| [spdlog](https://github.com/gabime/spdlog) | xrepo, pinned **v1.16.0** (std_format, wchar) | must match commonlib-shared's pin |
| [Microsoft Detours](https://github.com/microsoft/Detours) | xrepo (`microsoft-detours`) | function hooking |
| [betterapi.h](https://github.com/SomeCrazyGuy/Starfield-Console-Replacer) | vendored in `src/` | BetterConsole plugin API |
| [clipboardxx](https://github.com/arian-dashti/clipboard-xx) | vendored in `src/` (+ `src/detail/`) | clipboard support |

## Credits

- **[Deveris256](https://github.com/deveris256)** — the original ExtendedChargen;
  all core features are theirs
- **[libxse](https://github.com/libxse)** — the maintained CommonLibSF /
  commonlib-shared this fork builds on
- **[SomeCrazyGuy](https://github.com/SomeCrazyGuy)** — BetterConsole and the
  betterapi plugin API
- **[ianpatt](https://github.com/ianpatt)** — SFSE
- the Starfield Address Library maintainers

## License

GPL-3.0 with the CommonLibSF modding/linking exceptions — see
[LICENSE](LICENSE) and [EXCEPTIONS](EXCEPTIONS). When you distribute binaries
of this plugin you must provide access to the corresponding source.
