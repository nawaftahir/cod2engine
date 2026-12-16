# gfxtools: gfx_d3d_tools.dll, the renderer of the Call of Duty 2 mod tools, Windows

Rebuilds `gfx_d3d_tools.dll` (2,154,496 bytes, SHA-256 `f9e44528…4674`, see [checksums.yml](checksums.yml)) from C/C++
source with the original compiler. CoD2Radiant and EffectsEd load this DLL to draw their views.

**Status: identical.** `make check` rebuilds the DLL byte for byte. Tested in CoD2Radiant (map load, 3D camera) and EffectsEd (preview).

## Source

| Path | Contents |
|---|---|
| `src/gfx_d3d/` | The renderer, the tools build of the game renderer (asserts on) |
| `src/universal/` | Math, parsing and shared helpers from the engine; `q_types.h` holds the engine-wide types and includes each module's own `*_types.h` |
| `src/qcommon/`, `src/xanim/`, `src/game/`, `src/bgame/`, `src/script/`, `src/server_mp/`, `src/EffectsCore/`, `src/renderer/`, `src/client_mp/`, `src/ui_mp/`, `src/win32/` | Engine headers and the types of each module the renderer touches |
| `src/jpeg-6b/` | IJG libjpeg 6b |
| `src/zlib/` | zlib headers (for `unzip.h`) |
| `src/unknown/` | Six objects the retail link contains that hold no code, only a header constant; their file names are unknown |
| `src/compat/` | Small headers that let the 2003 compiler build the code (`stdint.h` and friends) |
| `srcs.mk` | Every compiled file, in retail link order |
| `guidpin.c` | `LD_PRELOAD` shim: gives the linker's `UuidCreate` the retail PDB GUID |

- File names: the renderer files are recorded in the DLL by its assert messages. The six in `src/unknown/` are ours.
- Function names come from the assert texts, the finished game renderer and the Mac builds of the game. 108 are marked
  `Name unconfirmed`: their role is known, the original name is not.
- Inline assembler is used where the original engine had it: `Com_Memcpy`, `Com_Memset` and `BoxOnPlaneSide` (from Quake III),
  the x87 FFT butterflies, float rounding (`fistp`) in image loading, `fnclex` in material loading and `rdtsc` for timing.
- 15 places are marked `stand-in`. They do nothing at run time and only make the compiler produce the retail code; the original
  spelling is not known.

## Build

Needs Docker, `gcc` with 32-bit support (`gcc-multilib`), and these files (not included, get your own copies):

| Needed | Where |
|---|---|
| Visual Studio .NET 2003 Professional (`cl` 13.10.3077, `link` 7.10, Platform SDK libraries) | Archive.org [Disc 1](https://archive.org/details/X09-46364), [Disc 2](https://archive.org/details/X09-46368) |
| DirectX 9.0c SDK, Summer 2004: `Include/`, `Lib/` (`d3d9.lib`, `d3dx9.lib`, `DxErr9.lib`, `ddraw.lib`) | Archive.org [dxsdk_sum2004](https://archive.org/details/dxsdk_sum2004) |
| `gfx_d3d_tools.dll` | The official Call of Duty 2 Mod Tools (2006), `bin/` folder. Check its SHA-256 against [checksums.yml](checksums.yml) |

The compiler image is the same as for the game: `cod2-msvc71-vs2003-ft`, see `../mp-1.0/README.md` and `../mp-1.0/ft.Dockerfile`.

```
make check ANCHOR=/path/to/gfx_d3d_tools.dll DXSDK=/path/to/dxsdk_sum2004
```

It prints both SHA-256 values and compares the files byte by byte. The DLL is `build/release/gfx_d3d_tools.dll`.

How it matches: the asserts record the folders of the retail build machine, so the build gives Wine a drive `E:` with that
tree. The link runs under `faketime` at the retail time, with the retail PDB GUID, twice over one PDB as retail did.
