# asset_manager: Asset Manager 1.0 of the Call of Duty 2 mod tools, Windows

Rebuilds `asset_manager.exe` 1.0 (299,008 bytes, SHA-256 `ca6c64fe…dbb9`, see [checksums.yml](checksums.yml)) from C/C++
source with the original compiler. Asset Manager edits the GDT files: the settings of materials, models, weapons and
other assets. Its dialogs are described by the text files in the `deffiles` folder of the mod tools.

**Status: identical.** `make check` rebuilds the exe byte for byte. The rebuilt exe was started, opened a GDT, showed an entry and saved the same file as the retail exe.

## Source

One folder, as on the build machine (`e:\trees\asset_manager\asset_manager`, recorded in the assert messages).

| Files | Contents |
|---|---|
| `asset_manager.cpp`, `MainFrm`, `MainView` | The MFC application, its window, menus and recent files |
| `Component`, `HVContainer`, `DataView`, `Edit`, `ListBox`, ... | The controls a dialog can use |
| `parser.cpp`, `node.cpp`, `grammar.y`, `grammar.l` | Reader of the definition files (bison 1.28, flex 2.5.4a) |
| `resdef.cpp` | Builds a dialog from its definition |
| `Type*`, `Value*`, `Variable*`, `Op*`, `Constant*` | The types, values and expressions of a definition |
| `utils.cpp`, `q_import.c`, `assertive.c` | Paths, text parsing from Quake III, asserts |
| `asset_manager.rc` | Dialogs, menus and toolbar |
| [names.tsv](names.tsv) | Every function from our objects with its address and source file |

- `grammar.c` and `grammar_lex.h` are generated: `gengrammar.sh` makes the same files from `grammar.y` and `grammar.l`.
- Names come from the assert texts first, then the Call of Duty 4 Asset Manager, MFC, Quake III and the converter of the mod
  tools. 298 of the 723 functions have no known original name. Those are named by what they do and marked `original name unknown`
  in the source files, except inline functions in headers and the helpers in `grammar.l`.
- The compiler orders global variables by a hash of their names. Most globals have no known name, so theirs were chosen to give
  the retail order.
- Inline assembler is used only in the assert macro and for `rdtsc` in the profiler.
- Two things are known only by what they leave in the exe: an unused iterator in `CMainFrame::OnCreate` and `OnFileNew` (its
  element type is a guess) and 32 unused bytes in `assertive.c` (`g_unused`).

## Build

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). The compiler image is the one of `../cod2radiant` (Visual Studio
.NET 2003, `cl` 13.10.3077, under Wine 5); see its README for the discs and `toolchain/from_discs.sh`.

| Needed | Where |
|---|---|
| Compiler image `cod2-radiant-msvc71` | `make toolchain` after `../cod2radiant/toolchain/from_discs.sh` |
| `mfc71.lib`, `mfcs71.lib` in `mfclib/` | Visual Studio .NET 2003, `Vc7/atlmfc/lib`. MD5 `42bc9eea3acc3e9a4432d4b442d228d0` and `25d90a5e5b73c61709fbaadd7eaf07f1` |
| `asset_manager.exe` 1.0 | The official Call of Duty 2 Mod Tools (2006), `bin/` folder. Check its SHA-256 against [checksums.yml](checksums.yml) |

```
make check ANCHOR=/path/to/asset_manager.exe
```

It prints both SHA-256 values and compares the files byte by byte. `MFCLIB=/path` selects another folder for the MFC
libraries. The icon and the toolbar picture are taken from your own exe. The result is `build/asset_manager.exe`.
