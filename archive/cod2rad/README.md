# cod2rad: cod2rad 1.0, the Call of Duty 2 light compiler, Windows, 32-bit and 64-bit

Rebuilds both light compilers of the mod tools from one C/C++ source tree, each with its original compiler. cod2rad
computes the lightmaps, light grid and model lighting of a compiled map.

| Exe | Compiler | Size | SHA-256 |
|---|---|---|---|
| `cod2rad.exe` | Visual Studio .NET 2003 | 401,408 | `6d335d7e…bdba` |
| `cod2rad64.exe` | Visual Studio 2005 Beta 2, x64 | 533,504 | `886e1183…86f9` |

**Status: both identical** ([checksums.yml](checksums.yml)). `make check-all` rebuilds both byte for byte. The 64-bit exe needs
[unused helper functions](#the-64-bit-exe) for that, which are ours. Lit with the retail 32-bit exe and with the rebuilt one, a
real map (`-fast` and the default quality, one thread) comes out byte for byte the same. The 64-bit exes were
compared the same way on three maps (one thread; with more threads even the retail exe gives a different file on every run).

## Source

The folders follow the build machine's tree, `e:\projects\cod2src\`, which the exe records in its assert messages.

| Path | Contents |
|---|---|
| `src/cod2rad/` | The light compiler: options, map loading, geometry, light grid, lightmaps, point lights, model shadows |
| `src/cod2map/` | Two files shared with the map compiler: the AABB tree and the material list |
| `src/common/`, `src/libs/cmdlib/` | Tool code shared with the map compiler and the editor: BSP file I/O, threads, file helpers |
| `src/src/universal/`, `src/src/qcommon/`, `src/src/script/`, `src/src/xanim/`, `src/src/gfx_d3d/` | Engine code shared with the game: math, parsing, dvars, memory, models, image decoding, trace |
| `src/src/zlib/` | zlib 1.1.4 and unzip 0.15 |
| `srcs.mk` | Every compiled file, in retail link order, with the 32-bit files that need other compiler flags |
| `cod2rad64.mk`, `x64/` | The 64-bit build: compiler image, helper functions |
| `guidpin.c` | `LD_PRELOAD` shim: gives the linker's `UuidCreate` the retail PDB GUID |
| [names.tsv](names.tsv) | Every function of `cod2rad.exe` from our objects with its address and source file |
| [names64.tsv](names64.tsv) | The same for `cod2rad64.exe`; equal functions that the linker folded share an address |

- File names: 39 are recorded in the exe by its asserts. The other files hold no asserts; their names follow the CoD4
  light compiler, the finished game trees and zlib. Two are ours, because the original is unknown:
  `cod2rad/polyfile.cpp` and `cod2rad/UNNAMED_initfilesystem.cpp` (one function, only in the 64-bit exe).
- `cod2rad/harmonics.cpp`: the linker dropped all its code, only two tables stay. The code follows the CoD4 light compiler, which has
  the same tables at the same place. Both exes agree with it, but its exact text and names cannot be proven.
- Function names come from the assert texts, the CoD4 light compiler and the finished game trees. Names written
  `UNNAMED_<address>` are unknown.
- Inline assembler (32-bit only) is used only where the engine had it: `Com_Memcpy`/`Com_Memset`, float rounding in `com_math.h`, one
  `com_math.cpp` helper and the assert stack walk.
- Three places are marked `stand-in` (`bspfile.c`, `cmdlib.cpp`, `xmodel.cpp`): unused variables and functions whose original text is not
  known. None of their code reaches an exe. `modelcollision.cpp` has one `__declspec(noinline)`: retail keeps that function
  separate, and what the original had there is not known.
- 64-bit differences are behind `#ifdef _WIN64`: no inline assembler, four threads instead of two, larger blocks.
- `marker_<file>`: many shared files hold one unused int. Its place in the exe fits this name; the spelling is from Rose's
  [cod2map-cod2](https://github.com/7894752/cod2map-cod2), who has it from later link maps.

## The 64-bit exe

The linker folds equal functions and unwind records into one copy. Which copy stays depends on every function it was given, also on
unused ones that leave no trace in the exe. The original's unused functions are not all known, so with `src/` alone the linker keeps
other copies of some equal records than it did in 2006.

`x64/helpers.json` lists places for 160 small unused functions. `x64/helpers.py` adds them to the copy of the source that is compiled,
never to `src/`. The linker drops all of them. They are not original code, and other lists would work too: the match proves the code
and data in `src/`, not which unused functions the original had. The compiler and linker are unmodified.

**A bug of the original:** `cod2rad64.exe` crashes when the game's `main/` folder holds more than one `.iwd` file, so with every normal
install. `FS_AddIwdFilesForGameDirectory` (`com_files.cpp`) sorts a list of pointers with an element size of 4 instead of 8. Retail
and rebuilt exe crash at the same instruction. The source keeps the bug, because the match needs it. With all game files in a single
`.iwd` it works.

## Build

Needs Docker, `python3` and `gcc` with 32-bit support (`gcc-multilib`). No DirectX SDK and no MFC. The last step of the 64-bit build
runs Microsoft's `mt.exe`, so that one needs Windows with WSL.

| Needed | Where |
|---|---|
| Compiler image `cod2-radiant-msvc71` (Visual Studio .NET 2003, `cl` 13.10.3077, under Wine 5) | `make toolchain` after `../cod2radiant/toolchain/from_discs.sh`; its README names the discs |
| Compiler image `cod2-msvc80b2-x64` (Visual Studio 2005 Beta 2, `cl` 14.00.50215.44 for x64), 64-bit only | `x64/toolchain/from_disc.sh DISC.iso`, then `make toolchain64`. It is built on the first image. The disc is [on archive.org](https://archive.org/details/MS_Visual_Studio_2005_Team_Suite_Beta_2) (SHA-1 `458d5a01…6145`) |
| `cod2rad.exe` and `cod2rad64.exe` 1.0 | The official Call of Duty 2 Mod Tools (2006), `bin/` folder. Check their SHA-256 against [checksums.yml](checksums.yml) |

```
make check     ANCHOR=/path/to/cod2rad.exe     # the 32-bit exe
make check-all ANCHOR=/path/to/cod2rad.exe     # both; cod2rad64.exe is expected next to it
```

It prints the SHA-256 values and compares the files byte by byte. The exes are `build/cod2rad.exe` and `build/cod2rad64.exe`.

How it matches: the asserts record the folders of the retail build machine, so the build gives Wine a drive `E:` with that
tree and compiles every file from `e:\projects\cod2src\cod2rad`. The link runs under `faketime` at the retail time, with the
retail PDB GUID, five times over one PDB as retail did. The 64-bit exe is built the same way, with nine links, and then gets its
manifest from `mt.exe`.
