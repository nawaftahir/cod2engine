> **Work in progress.**

C and C++ source of the Call of Duty 2 engine and its mod tools. One source tree, `src/`, builds 13 programs. Built with the original
compilers it gives the original binaries, byte for byte.

## Status

| Target | Binary | Compiler | State |
|---|---|---|---|
| `targets/lnxded-1.3` | Linux dedicated server 1.3 | GCC 3.3.6 | identical |
| `targets/mp-1.3` | Call of Duty 2 multiplayer client 1.3 (Windows, CoD2MP_s.exe) | MSVC 7.1 /GL + /LTCG | identical |
| `targets/mp-1.3` | Call of Duty 2 multiplayer renderer 1.3 (Windows, gfx_d3d_mp_x86_s.dll) | MSVC 7.1 /GL + /LTCG | identical |
| `targets/sp-1.3` | Call of Duty 2 singleplayer 1.3 (Windows, CoD2SP_s.exe, compared [without copy protection](targets/sp-1.3/README.md)) | MSVC 7.1 /GL + /LTCG | identical |
| `targets/sp-1.3` | Call of Duty 2 singleplayer renderer 1.3 (Windows, gfx_d3d_x86_s.dll) | MSVC 7.1 /GL + /LTCG | identical |
| `targets/cod2radiant` | Call of Duty 2 map editor 1.0 (Windows, CoD2Radiant.exe) | MSVC 7.1 /GL + /LTCG | identical |
| `targets/gfxtools` | Call of Duty 2 tools renderer (Windows, gfx_d3d_tools.dll, loaded by CoD2Radiant and EffectsEd) | MSVC 7.1 /O2 | identical |
| `targets/cod2map` | Call of Duty 2 map compiler 1.0 (Windows, cod2map.exe) | MSVC 7.1 /O2 | identical |
| `targets/cod2rad` | Call of Duty 2 light compiler 1.0 (Windows, cod2rad.exe) | MSVC 7.1 /O2 | identical |
| `targets/cod2rad64` | Call of Duty 2 light compiler 1.0, 64-bit (Windows x64, cod2rad64.exe) | MSVC 8.0 Beta 2 x64 /O2 | identical |
| `targets/effectsed` | Call of Duty 2 effects editor 1.0 (Windows, CoD2_EffectsEd.exe) | MSVC 7.1 /O2 | identical |
| `targets/asset_manager` | Call of Duty 2 asset manager 1.0 (Windows, asset_manager.exe) | MSVC 7.1 /O2 | identical |
| `targets/converter` | Call of Duty 2 asset converter 1.0 (Windows, converter.exe) | MSVC 7.1 /O2 | identical |
| `archive/lnxded-1.0` | Linux dedicated server 1.0 | GCC 3.3.4 | identical |
| `archive/lnxded-1.2c` | Linux dedicated server 1.2c | GCC 3.3.6 | identical |
| `archive/mp-1.0` | Call of Duty 2 multiplayer client 1.0 (Windows, CoD2MP_s.exe) | MSVC 7.1 /GL + /LTCG | identical |
| `archive/mp-1.0` | Call of Duty 2 multiplayer renderer 1.0 (Windows, gfx_d3d_mp_x86_s.dll) | MSVC 7.1 /GL + /LTCG | identical |

MSVC 7.1 is Visual C++ .NET 2003, MSVC 8.0 Beta 2 is Visual C++ 2005 Beta 2. Identical means that the
SHA-256 of the build is the one of the original file, recorded in `targets/<name>/checksums.yml`.

## Layout

All source is in `src/`. The file paths stored in the binaries show that the original tree (`cod2src/`) had the tools next to
`src/`; `tools/stage.py` lays the files out that way before a build.

Singleplayer and multiplayer share one tree. The game code of multiplayer is in the folders and files that end in `_mp`.

| Folder in `src/` | Holds |
|---|---|
| `game/`, `cgame/`, `client/`, `server/`, `ui/` | singleplayer: game rules and AI, the player's view, client, server, menus. Some files are used by multiplayer too |
| `game_mp/`, `cgame_mp/`, `client_mp/`, `server_mp/`, `ui_mp/` | the same for multiplayer |
| `bgame/` | movement, weapons and animation rules that game and client share |
| `universal/` | math, memory, files, parsing, settings, asserts: the code nearly every program uses |
| `qcommon/` | commands, collision, network messages, threads |
| `script/`, `xanim/`, `EffectsCore/`, `stringed/` | script compiler and virtual machine, models and animation, effects, translated text |
| `gfx_d3d/`, `renderer/` | the Direct3D 9 renderer, and headers for its interface |
| `win32/`, `unix/` | code for one operating system |
| `botlib/`, `devgui/`, `groupvoice/`, `punkbuster/` | script text reader, developer menu, voice chat, PunkBuster. The last two are only in multiplayer |
| `common/`, `libs/` | code shared by the tools |
| `radiant/`, `cod2map/`, `cod2rad/`, `EffectsEd/`, `asset_manager/` | the mod tools. `cod2rad/` builds both light compilers, `asset_manager/` holds Asset Manager and the converter |
| `jpeg-6/`, `zlib/`, `speex/`, `libwww/` | libraries of others: libjpeg 6b, zlib and unzip, Speex, the W3C library of the 1.3 multiplayer client |
| `compat/`, `lib/` | `compat/` is new, not from the game: small files that let one source go through all compilers. `lib/` makes the import library of `mss32.dll`, the sound library |
| `unknown/` | files whose original names are unknown, see [Names](#names) |

The sound code, `snd.cpp` and `snd_utils.cpp`, is in `src/` itself.

| Other folders | Holds |
|---|---|
| `targets/<name>/` | how each binary is built: file list in link order, flags, checksum |
| `toolchains/` | the compiler images |
| `tools/` | build scripts |
| `archive/` | the older versions, 1.0 and 1.2c. Each has its own full source and Makefile and shares nothing with `src/` |
| `workspace/` | helpful files that are not source, like the function name tables. No build reads them |

## Building

Every target is built with its original compiler in a Docker image. You need Docker, `python3`, `gcc` with 32-bit support
(`gcc-multilib`) and the files below. None of them are in this repository.

### 1. Compilers

| Compiler | Used for | Where to get it | Make the image |
|---|---|---|---|
| Visual Studio .NET 2003 Professional | everything for Windows except `cod2rad64` | archive.org: [disc 1](https://archive.org/details/X09-46364), [disc 2](https://archive.org/details/X09-46368), the two `.7z` files | see below |
| Visual Studio 2005 Beta 2, x64 | `cod2rad64` | archive.org: [Team Suite Beta 2](https://archive.org/details/MS_Visual_Studio_2005_Team_Suite_Beta_2), the `.iso` | see below, after the first one |
| GCC 3.3.6 of Ubuntu 5.10 | Linux server 1.2c and 1.3 | downloaded by the [Dockerfile](toolchains/linux-breezy/Dockerfile) | `make toolchain` in `targets/lnxded-1.3` |
| GCC 3.3.4 on Red Hat 6.0 | Linux server 1.0 | downloaded by the [Dockerfile](toolchains/linux-2005/Dockerfile) | see [linux-2005](toolchains/linux-2005/README.md) |

```
# Visual Studio .NET 2003. The game and the tools use the same image under two names.
# The third disc, Visual Studio .NET 2002, is for the vc70 folders in the next section.
toolchains/msvc71/from_discs.sh 2003-05_X09-46364_X09-17449_VSPROD1.7z 2003-05_X09-46368_X09-14352_VSPROD2.7z 2002-02_X08-65717_X08-65353_VSPROD1.7z
docker build -t cod2-radiant-msvc71 toolchains/msvc71
docker tag cod2-radiant-msvc71 cod2-msvc71-vs2003-ft

# Visual Studio 2005 Beta 2, only for cod2rad64
toolchains/msvc80b2-x64/from_disc.sh MS-VisualStudio2005TeamSuite-Beta2.iso
docker build -t cod2-msvc80b2-x64 toolchains/msvc80b2-x64
```

### 2. SDKs and libraries

| Put it in | What | Where to get it |
|---|---|---|
| `binaries/dxsdk_sum2004/` | `Include/` and `Lib/` of the DirectX 9.0c SDK, Summer 2004 | [archive.org dxsdk_sum2004](https://archive.org/details/dxsdk_sum2004) |
| `binaries/d3dx9_aug2005.lib` | `Lib/x86/d3dx9.lib` of the DirectX 9.0c SDK, August 2005 | [archive.org dxsdk_aug2005](https://archive.org/details/dxsdk_aug2005) |
| `binaries/p4api/` | Perforce client API: 3 libraries and 11 headers | [Perforce Workshop](https://swarm.workshop.perforce.com/files/guest/jeff_grills/PerforceClientService/p4api) and the [Wayback Machine](http://web.archive.org/web/20060206150523id_/http://filehost.perforce.com:80/perforce/r05.1/bin.ntx86/p4api.zip), commands in [targets/cod2radiant](targets/cod2radiant/README.md#2-perforce-api) |
| `binaries/mfclib/` | `mfc71.lib` and `mfcs71.lib` | made by `from_discs.sh` above, from disc 2 of Visual Studio .NET 2003 |
| `binaries/vc6/` | `LINK.EXE` 6.00.8447 and `MSPDB60.DLL` of Visual C++ 6.0 | [itsmattkc/MSVC600](https://github.com/itsmattkc/MSVC600), folders `VC98/Bin` and `Common/MSDev98/Bin` |
| `targets/mp-1.3/vc70/` and `targets/sp-1.3/vc70/` | `cl.exe`, `c1.dll`, `c1xx.dll`, `c2.dll`, `lib.exe`, `link.exe` and `mspdb70.dll` of Visual Studio .NET 2002 Professional | Visual Studio .NET 2002, disc 1: [archive.org X08-65717](https://archive.org/details/X08-65717). Give the file to `from_discs.sh` as the third one |

### 3. Original programs

They are used for icons, pictures and comparison. All go in `binaries/`.

| Files | Where to get them |
|---|---|
| `CoD2MP_s.exe`, `gfx_d3d_mp_x86_s.dll`, `CoD2SP_s.exe` | your own copy of the game with patch 1.3 |
| `gfx_d3d_tools.dll`, `CoD2Radiant.exe`, `CoD2_EffectsEd.exe`, `cod2rad.exe`, `cod2rad64.exe`, `cod2map.exe`, `asset_manager.exe`, `converter.exe` | folder `bin/` of the official Call of Duty 2 Mod Tools of 2006, for example [from ModDB](https://www.moddb.com/games/call-of-duty-2/downloads/call-of-duty-2-mod-tools-no-installer) |

The SHA-256 of each original is in `targets/<name>/checksums.yml`. The Linux server needs no original.

### 4. Build

```
python3 tools/gate.py                 # build everything, compare SHA-256
python3 tools/gate.py lnxded-1.3      # one target
```

The game renderers are called `mp-1.3-gfx` and `sp-1.3-gfx` there. A target nothing changed for is skipped unless `-f` is given. The README of each
target says which of the files it needs.

## Differences between the programs

The programs share one source. Where they differ, an `#ifdef` says so. The Makefiles in `targets/` define these macros:

| Macro | Defined for | Marks |
|---|---|---|
| `DEDICATED` | Linux server | server without client, menus, sound and renderer |
| `W32_CLIENT` | both game exes | the Windows game, singleplayer and multiplayer |
| `COD2SP` | singleplayer exe and its renderer | singleplayer. Without it, game code is multiplayer |
| `GFX_DLL` | all three renderers | shared code as it is inside a renderer DLL |
| `GFX_TOOLS` | tools renderer | what differs from the game renderers. Always together with `GFX_DLL` |
| `COD2RADIANT` | Radiant | the map editor |
| `COD2MAP` | cod2map | the map compiler |
| `COD2RAD` | cod2rad and cod2rad64 | the light compilers |
| `EFFECTSED` | EffectsEd | the effects editor |
| `CONVERTER` | converter | the converter. Asset Manager has the same source and no macro |
| `NDEBUG` | Linux server, both game exes, both game renderers | no asserts. The tools and their renderer have asserts |

`_WIN64`, set by the compiler itself, marks the 64-bit light compiler.

Some lines are only there because the original compilers give other bytes without them, and what stood there in the original is not known:
calls behind `if (0)`, `__declspec(noinline)`, some `#pragma optimize` and `volatile`. `#line` gives an assert the line number it has in the
original file; in three files it keeps the order of the functions in `cod2map`.

## Names

The original source is not public, and the game files for Windows and Linux have no debug symbols. The names here come from these places:

- **Texts in the tools.** The tools were released with their asserts. An assert stores its condition as text, with the path and line of the
  file, so many variables, members, files and folders are known exactly.
- **Debug symbols of the Mac versions.** They name functions, types, members and source files of the game.
- **Public source.** Quake III Arena, CoD2Rev, Kisak C4 and other community refrences.

The tables in `workspace/names/` list the functions of every program with the origin of each name, as far as it is recorded.
`tools/names.py` writes them from the link maps after a build.

Where the original name is not known, the source says `original name unknown` or the name starts with `UNNAMED_`. This is not complete:
other names may differ from the original too.

The only other comments in the source come from public code: Quake III Arena, Return to Castle Wolfenstein, Enemy Territory, the libraries,
bison and flex, and the credits of authors whose code is used.

`src/unknown/` holds files that were part of a program but whose names are not known. Most are empty: the binary shows that one more file
was linked, but no code from it. A few hold unused data. The file names are made up: `after_X.cpp` comes right after `X.cpp` in the link order
of the Linux server or of a renderer.

## References

- [CoD2rev_Server](https://github.com/voron00/CoD2rev_Server): the server decompilation this work builds on
- [Quake III Arena](https://github.com/id-Software/Quake-III-Arena): id Software's GPL release, the engine's ancestor
- [cod2map](https://github.com/7894752/cod2map)
- [converter](https://github.com/7894752/converter-cod4)
- [converter](https://github.com/prd0nja/converter): CoD4 converter reconstruction, used for early asset_manager code
- [opencod2](https://github.com/opencod2/opencod2)
- [KisakCOD](https://github.com/SwagSoftware/KisakCOD)
- [cod2-mp-macho](https://github.com/yctn/cod2-mp-macho): the Mac 1.3 client, whose debug info supplies names and types

## Acknowledgements

Thanks to the authors of the projects above, and to the CoD2 community (CoD2_Rev,libcod) for years of prior work.

Call of Duty is a trademark of Activision. This project is not affiliated with or endorsed by
Activision or Infinity Ward, and is only for educational & research purposes. You need your own
copy of the game.
