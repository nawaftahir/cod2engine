# effectsed: CoD2_EffectsEd 1.0, the Call of Duty 2 effects editor, Windows

Rebuilds `CoD2_EffectsEd.exe` 1.0 (1,236,992 bytes, SHA-256 `fdad3c1f…1baf`, see [checksums.yml](checksums.yml))
from C/C++ source with the original compiler. The editor makes and previews the game's `.efx` effect files.

**Status: identical.** `make check` rebuilds the exe byte for byte. The rebuilt editor starts on Windows, opens the
original `20mm_wallexplode.efx`, plays it in the preview and saves it back byte for byte the same.

## Source

The folders follow the build machine's tree, `e:\projects\cod2src\`, which the exe records in its assert messages.

| Path | Contents |
|---|---|
| `src/EffectsEd/` | The editor: main window, segment list, property pages, graphs, playback, media browser, SourceSafe |
| `src/EffectsEd/EffectsEd.rc` | Dialogs, menus, strings and toolbars. Pictures are not included: the build copies them from your exe |
| `src/src/EffectsCore/` | The effects system shared with the game, plus what only the editor has: playback and writing `.efx` files |
| `src/libs/cmdlib/` | File helpers shared with the other tools |
| `src/src/universal/`, `src/src/qcommon/`, `src/src/script/`, `src/src/xanim/`, `src/src/cgame/`, `src/src/renderer/` | Engine code shared with the game |
| `src/src/zlib/` | zlib and unzip |
| `src/src/unknown/` | Three empty files: the exe was linked with three more objects that add no code or data |
| `srcs.mk` | Every compiled file, in retail link order, with the files that need other compiler flags |
| `guidpin.c` | `LD_PRELOAD` shim: gives the linker's `UuidCreate` the retail PDB GUID |
| [names.tsv](names.tsv) | Every function from our objects and where its name comes from |

- File names: 49 are recorded in the exe. The others are named after their class or contents, or follow the finished game trees and zlib.
- Function names: 1,145 of 2,176 come from the finished game and tool trees, 271 from the exe itself and 141 from MFC.
  607 are ours, because the original is not known; most are in the editor's own code. They say what the function does. Command
  handlers are named after their menu text.
- The names of class members in the property pages are ours too, taken from the dialog captions.
- Variables called `…_unreferenced` or `…unused` exist in the exe, but no code uses them, so their names are not known.
- Inline assembler is used only for a few math, memory copy and stack-walk helpers. `GraphEditButton.cpp` has one
  `#pragma auto_inline`.
- `marker_<file>`: many shared files hold one unused int. Its place in the exe fits this name; the spelling is from Rose's
  [cod2map-cod2](https://github.com/7894752/cod2map-cod2), who has it from later link maps.

## Build

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). The compiler image is the one of `../cod2radiant` (Visual Studio
.NET 2003, `cl` 13.10.3077, MFC 7.1, under Wine 5); see its README for the discs and `toolchain/from_discs.sh`.

| Needed | Where |
|---|---|
| Compiler image `cod2-radiant-msvc71` | `make toolchain` after `../cod2radiant/toolchain/from_discs.sh` |
| `CoD2_EffectsEd.exe` 1.0 | The official Call of Duty 2 Mod Tools (2006), `bin/` folder. Check its SHA-256 against [checksums.yml](checksums.yml) |

```
make check ANCHOR=/path/to/CoD2_EffectsEd.exe
```

It prints both SHA-256 values and compares the files byte by byte. The exe is `build/CoD2_EffectsEd.exe`.

How it matches: the asserts record the folders of the retail build machine, so the build gives Wine a drive `E:` with that
tree. The effects code is linked as a static library. The link runs under `faketime` at the retail time, with the retail PDB
GUID, ten times over one PDB as retail did.

## Run

Copy the exe into the `bin` folder of the mod tools. It draws with `gfx_d3d_tools.dll` ([../gfxtools](../gfxtools)). Close full-screen games first,
or it can stop with "Couldn't attach to window".
