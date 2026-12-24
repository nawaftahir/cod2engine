# cod2map: cod2map 1.0, the Call of Duty 2 map compiler, Windows

Rebuilds `cod2map.exe` 1.0 (602,112 bytes, SHA-256 `7a89d84d…47ca`, see [checksums.yml](checksums.yml)) from C/C++
source with the original compiler. cod2map turns a `.map` from the editor into the `.d3dbsp` the game loads: BSP tree,
portals, triangles, collision, shadows and visibility.

**Status: identical.** `make check` rebuilds the exe byte for byte.

## Credit

This target starts from **Rose's cod2map reconstruction, [7894752/cod2map](https://github.com/7894752/cod2map)**. Rose worked
out the program: the functions, structures and files. On top of that work, this folder makes it build with the 2003 compiler
to the retail bytes, puts back Quake III text and names where the exe confirms them, and fits it to the retail folders. The
files keep Rose's header lines.

The Quake III Arena map compiler (`q3map`, id Software, GPL) is the ancestor of this program.

## Source

The folders follow the build machine's tree, `c:\trees\cod2src\`, which the exe records in its assert messages.

| Path | Contents |
|---|---|
| `src/cod2map/` | The map compiler: options, map loading, brushes, BSP tree, portals, surfaces, triangles, collision, shadows, visibility |
| `src/common/`, `src/libs/cmdlib/` | Tool code shared with the light compiler and the editor: BSP file I/O, windings, file helpers |
| `src/src/universal/` | Engine code shared with the game: math, parsing, dvars, files, memory |
| `src/src/zlib/` | zlib 1.1.4 and unzip 0.15 |
| `src/unknown/` | Three empty files, see below |
| `src/compat/` | Three small headers the 2003 compiler does not have, see below |
| `srcs.mk` | Every compiled file, in retail link order, with the files that need other compiler flags |
| `guidpin.c` | `LD_PRELOAD` shim: gives the linker's `UuidCreate` the retail PDB GUID |
| [names.tsv](names.tsv) | Every function from our objects with its address, source file and where its name comes from |

## What is known and what is not

Identical bytes prove what the code does, not how it was written. This is what is not proven:

- **Function names:** `names.tsv` says for each name where it comes from. 1,080 of 1,706 come from the exe's own text, Quake III, the
  Mac debug info or a finished target of this repo. The other 626 (`unproven` or `ours`) describe what the function does; most are Rose's, mainly in the
  triangle and shadow files. Names written `UNNAMED_` are unknown.
- **Source text:** 76 of the 190 functions that also exist in Quake III have its exact text apart from renamed fields and
  helpers. The others were changed for Call of Duty 2; the rest of the map compiler has no public ancestor, so its wording is
  a reconstruction.
- **Stand-ins:** `UNNAMED_SwapLumpData` (`common/bspfile.c`) and `UNNAMED_PortalAsserts` (`cod2map/portals.c`) stand where the
  exe keeps five assert flags that no code uses. The first was most likely an unused swap function; the second was an unused
  function or checks that are always true. Their names and text are unknown.
- **Empty objects:** the exe was linked with three more objects that add no code or data. `src/unknown/` holds their places.
- **`src/compat/`:** `stdint.h`, `stdbool.h` and `corecrt_stdio_config.h` are not from 2003. The number of declarations before a
  function can change its code, and the original declarations in their place are not known.
- **zlib** is built with `/Za` (see `srcs.mk`). That flag is ours: it makes the compiler keep the retail register order.

## Build

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). The compiler image is the one of `../cod2radiant` (Visual Studio
.NET 2003, `cl` 13.10.3077, under Wine 5); see its README for the discs and `toolchain/from_discs.sh`.

| Needed | Where |
|---|---|
| Compiler image `cod2-radiant-msvc71` | `make toolchain` after `../cod2radiant/toolchain/from_discs.sh` |
| `d3dx9.lib` | DirectX 9 SDK of August 2005, `Lib/x86/`. The Makefile checks its SHA-256 |
| `cod2map.exe` 1.0 | The official Call of Duty 2 Mod Tools (2006), `bin/` folder. Check its SHA-256 against [checksums.yml](checksums.yml) |

```
make check D3DX9_LIB=/path/to/d3dx9.lib ANCHOR=/path/to/cod2map.exe
```

It prints both SHA-256 values and compares the files byte by byte. The exe is `build/cod2map.exe`.

How it matches: the asserts record the folders of the retail build machine, so the build copies the tree to `c:\trees\cod2src`
under Wine and compiles every file from `cod2map\` with the automatic precompiled header (`/YX`). The link runs under
`faketime` at the retail time, with the retail PDB GUID, 28 times over one PDB as retail did.

Tested by compiling real maps with the retail and the rebuilt exe. `mp_ai_souk`, `mp_outskirts`,
`mp_outpost_sd` and `mp_sandvillage` give the same `.d3dbsp` byte for byte, and so does the visibility stage (`-vis`) on the
first, third and fourth (it was stopped after 200 seconds on `mp_outskirts`). One large map, `mp_matmata`, comes out
different on every run even with the retail exe alone.
