> **Work in progress.**

A byte-accurate reconstruction of the Call of Duty 2 engine source.

## Status

| Target | Binary | Compiler | State |
|---|---|---|---|
| `archive/lnxded-1.0` | Linux dedicated server 1.0 | GCC 3.3.4 | SHA-identical |
| `archive/lnxded-1.2c` | Linux dedicated server 1.2c | GCC 3.3.6 | SHA-identical |
| `archive/lnxded-1.3` | Linux dedicated server 1.3 | GCC 3.3.6 | SHA-identical |
| `archive/mp-1.0` | Call of Duty 2 multiplayer client 1.0 (Windows, CoD2MP_s.exe) | MSVC 7.1 /GL + /LTCG | SHA-identical |
| `archive/mp-1.0` | Call of Duty 2 multiplayer renderer 1.0 (Windows, gfx_d3d_mp_x86_s.dll) | MSVC 7.1 /GL + /LTCG | SHA-identical |
| `archive/mp-1.3` | Call of Duty 2 multiplayer client 1.3 (Windows, CoD2MP_s.exe) | MSVC 7.1 /GL + /LTCG | SHA-identical |
| `archive/mp-1.3` | Call of Duty 2 multiplayer renderer 1.3 (Windows, gfx_d3d_mp_x86_s.dll) | MSVC 7.1 /GL + /LTCG | SHA-identical |
| `archive/sp-1.3` | Call of Duty 2 singleplayer 1.2 build, also shipped with 1.3 (Windows, CoD2SP_s.exe before copy protection) | MSVC 7.1 /GL + /LTCG | SHA-identical |
| `archive/sp-1.3` | Call of Duty 2 singleplayer renderer 1.3 (Windows, gfx_d3d_x86_s.dll) | MSVC 7.1 /GL + /LTCG | SHA-identical |
| `archive/cod2radiant` | Call of Duty 2 map editor 1.0 (Windows, CoD2Radiant.exe) | MSVC 7.1 /GL + /LTCG | SHA-identical |
| `archive/gfxtools` | Call of Duty 2 tools renderer (Windows, gfx_d3d_tools.dll, loaded by CoD2Radiant and EffectsEd) | MSVC 7.1 /O2 | SHA-identical |
| `archive/cod2map` | Call of Duty 2 map compiler 1.0 (Windows, cod2map.exe) | MSVC 7.1 /O2 | SHA-identical |
| `archive/cod2rad` | Call of Duty 2 light compiler 1.0 (Windows, cod2rad.exe) | MSVC 7.1 /O2 | SHA-identical |
| `archive/cod2rad` | Call of Duty 2 light compiler 1.0, 64-bit (Windows, cod2rad64.exe) | MSVC 8.0 Beta 2 x64 /O2 | SHA-identical |
| `archive/effectsed` | Call of Duty 2 effects editor 1.0 (Windows, CoD2_EffectsEd.exe) | MSVC 7.1 /O2 | SHA-identical |
| `archive/asset_manager` | Call of Duty 2 asset manager 1.0 (Windows, asset_manager.exe) | MSVC 7.1 /O2 | SHA-identical |
| `archive/converter` | Call of Duty 2 asset converter 1.0 (Windows, converter.exe) | MSVC 7.1 /O2 | SHA-identical |

## Building

Each target builds inside its pinned toolchain image (`archive/toolchains/`). You supply the
original binary yourself in `binaries/linux/`; it is used only for verification and is never
distributed.

```
cd archive/lnxded-1.3
make toolchain   # build the toolchain image
make check       # build and compare SHA-256 with the original
make verify      # compare every translation unit
```

See each target's `README.md` for details.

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
Activision or Infinity Ward, and it ships no game assets or original binaries. You need your own
copy of the game.
