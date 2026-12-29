# asset_manager: Asset Manager 1.0 of the Call of Duty 2 mod tools, Windows

Rebuilds `asset_manager.exe` 1.0 (299,008 bytes, SHA-256 `ca6c64fe…dbb9`, see [checksums.yml](checksums.yml)) from C/C++
source with the original compiler. Asset Manager edits the GDT files: the settings of materials, models, weapons and
other assets. Its dialogs are described by the text files in the `deffiles` folder of the mod tools.

**Status: identical.** `make check` rebuilds the exe byte for byte. The rebuilt exe was started, opened a GDT, showed an entry and saved the same file as the retail exe.

## Source

One folder, as on the build machine (`e:\trees\asset_manager\asset_manager`, recorded in the assert messages). `converter.exe`
([../converter](../converter)) was built from the same folder. A file that both programs use has the same name in both, and the same
text except for the parts that only one of them has. What only the converter uses is left out here.

| Files | Contents |
|---|---|
| `asset_manager.cpp`, `MainFrm`, `MainView` | The MFC application, its window, menus and recent files |
| `Component`, `HVContainer`, `DataView`, `Edit`, `ListBox`, ... | The controls a dialog can use |
| `parser.cpp`, `parsetree.cpp`, `yacc_source.txt`, `lex_source.txt` | Reader of the definition files (bison 1.28, flex 2.5.4a) |
| `resdef.cpp` | Builds a dialog from its definition |
| `Type*`, `Value*`, `Variable*`, `Op*`, `Const*`, `Object` | The types, values and expressions of a definition |
| `utils.cpp`, `q_import.c`, `assertive.c` | Paths and files, text parsing from Quake III, profiler, asserts |
| `asset_manager.rc` | Dialogs, menus and toolbar |
| [names.tsv](names.tsv) | Every function from our objects with its address, source file and where its name comes from |

`yacc_source.txt.tab.c` and `lex.yy.c` are generated: `gengrammar.sh` makes the same files from `yacc_source.txt` and `lex_source.txt`.
Inline assembler is used only in the assert macro (`int 3`) and for `rdtsc` in the profiler.

## Credit

Most names in the shared files that the exe does not record come from **[converter-cod4](https://github.com/7894752/converter-cod4)**
(reconstruction by Jane, published by Rose), a byte-identical reconstruction of the Call of Duty 4 converter, and from its list of names
in the link map of a later build.

## What is known and what is not

Identical bytes prove what the code does, not how it was written. This is what is not proven:

- **Function names:** `names.tsv` says for each of the 660 functions where its name comes from. 112 are in the text of this exe or of
  `converter.exe`, 80 in the link map of a later build, 160 come from that Call of Duty 4 source, 37 from MFC, and 50 from the
  finished game source, Quake III, bison and flex. 21 follow the names next to them. 200 are ours, because the original is not known:
  nearly all of them belong to the editor itself.
- **File names:** 38 of the 58 compiled files are recorded in this exe. The others are named after their class or follow the Call of
  Duty 4 converter.
- **Variables and constants:** what appears in an assert has its original name. Most other members, locals and constants are ours or follow
  that source. The compiler orders global variables by a hash of their names, so the unknown ones got names that give the retail order. They
  fit, but they are not proven.
- **Source text:** the wording is a reconstruction. The order of the functions and the length of the files follow the line numbers in the
  asserts.
- **An unused iterator** in `CMainFrame::OnCreate` and `OnFileNew` is known only by what it leaves in the exe. Its element type is a guess.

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
