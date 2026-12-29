# cod2rad: cod2rad 1.0, the Call of Duty 2 light compiler, Windows

Rebuilds `cod2rad.exe` 1.0 (401,408 bytes, SHA-256 `6d335d7e…bdba`, see [checksums.yml](checksums.yml)) from C/C++
source with the original compiler. cod2rad computes the lightmaps, light grid and model lighting of a compiled map.

**Status: identical.** `make check` rebuilds the exe byte for byte. Lit with the retail exe and with the rebuilt one, a
real map (`-fast` and the default quality, one thread) comes out byte for byte the same.

## Source

The folders follow the build machine's tree, `e:\projects\cod2src\`, which the exe records in its assert messages.

| Path | Contents |
|---|---|
| `src/cod2rad/` | The light compiler: options, map loading, geometry, light grid, lightmaps, point lights, model shadows |
| `src/cod2map/` | Two files shared with the map compiler: the AABB tree and the material list |
| `src/common/`, `src/libs/cmdlib/` | Tool code shared with the map compiler and the editor: BSP file I/O, threads, file helpers |
| `src/src/universal/`, `src/src/qcommon/`, `src/src/script/`, `src/src/xanim/`, `src/src/gfx_d3d/` | Engine code shared with the game: math, parsing, dvars, memory, models, image decoding, trace |
| `src/src/zlib/` | zlib 1.1.4 and unzip 0.15 |
| `srcs.mk` | Every compiled file, in retail link order, with the files that need other compiler flags |
| `guidpin.c` | `LD_PRELOAD` shim: gives the linker's `UuidCreate` the retail PDB GUID |
| [names.tsv](names.tsv) | Every function from our objects with its address and source file |

- File names: 39 are recorded in the exe by its asserts. The other files hold no asserts; their names follow the CoD4
  light compiler, the finished game trees and zlib. Two are ours, because the original is unknown:
  `cod2rad/polyfile.cpp` and `cod2rad/UNNAMED_tables.cpp` (a file whose code was dropped by the linker, only its tables stay).
- Function names come from the assert texts, the CoD4 light compiler and the finished game trees. Names written
  `UNNAMED_<address>` are unknown.
- Inline assembler is used only where the engine had it: `Com_Memcpy`/`Com_Memset`, float rounding in `com_math.h`, one
  `com_math.cpp` helper and the assert stack walk.
- Six places are marked `stand-in`. They do nothing at run time and only make the compiler produce the retail code; the
  original spelling is not known. `geometry.cpp` also has one `#pragma auto_inline`.
- `marker_<file>`: many shared files hold one unused int. Its place in the exe fits this name; the spelling is from Rose's
  [cod2map-cod2](https://github.com/7894752/cod2map-cod2), who has it from later link maps.

## Build

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). The compiler image is the one of `../cod2radiant` (Visual Studio
.NET 2003, `cl` 13.10.3077, under Wine 5); see its README for the discs and `toolchain/from_discs.sh`. cod2rad needs nothing
else: no DirectX SDK, no MFC.

| Needed | Where |
|---|---|
| Compiler image `cod2-radiant-msvc71` | `make toolchain` after `../cod2radiant/toolchain/from_discs.sh` |
| `cod2rad.exe` 1.0 | The official Call of Duty 2 Mod Tools (2006), `bin/` folder. Check its SHA-256 against [checksums.yml](checksums.yml) |

```
make check ANCHOR=/path/to/cod2rad.exe
```

It prints both SHA-256 values and compares the files byte by byte. The exe is `build/cod2rad.exe`.

How it matches: the asserts record the folders of the retail build machine, so the build gives Wine a drive `E:` with that
tree and compiles every file from `e:\projects\cod2src\cod2rad`. The link runs under `faketime` at the retail time, with the
retail PDB GUID, five times over one PDB as retail did.
