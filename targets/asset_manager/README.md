# asset_manager

`asset_manager.exe` 1.0 (299,008 bytes) of the Call of Duty 2 mod tools. It edits the GDT files: the settings of materials, models,
weapons and other assets. The text files in the `deffiles` folder of the mod tools describe its dialogs.

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml).

## Build and check

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). The compiler image `cod2-radiant-msvc71` (Visual C++ .NET 2003 under Wine) is shared by the mod tools; [../cod2radiant](../cod2radiant/README.md)
says how to make it.

| Needed | In `binaries/` | From |
|---|---|---|
| Original `asset_manager.exe` | `asset_manager.exe` | The official Call of Duty 2 Mod Tools (2006), folder `bin/` |
| `mfc71.lib`, `mfcs71.lib` | `mfclib/` | Visual Studio .NET 2003, disc 2, `Vc7/atlmfc/lib`. `toolchains/msvc71/from_discs.sh` puts them there. MD5 `42bc9eea3acc3e9a4432d4b442d228d0` and `25d90a5e5b73c61709fbaadd7eaf07f1` |

From the root of the repository:

```
python3 tools/gate.py asset_manager
```

Or here, with your own paths: `make check ANCHOR=/path/to/asset_manager.exe MFCLIB=/path/to/mfclib`. The result is
`build/asset_manager.exe`. The build copies the icon and the toolbar picture from your exe.

## Source

Everything is in `src/asset_manager/`. [srcs.mk](srcs.mk) lists the compiled files in link order.

| Files | Contents |
|---|---|
| `asset_manager.cpp`, `MainFrm`, `MainView`, `asset_manager.rc` | The MFC application, its window, menus and dialogs |
| `Component`, `HVContainer`, `DataView`, `Edit`, `ListBox`, ... | The controls a dialog can use |
| `resdef.cpp` | Builds a dialog from its definition |
| `parser.cpp`, `parsetree.cpp`, `yacc_source.txt`, `lex_source.txt` | Reader of the definition files |
| `Type*`, `Value*`, `Variable*`, `Op*`, `Const*`, `Object` | The types, values and expressions of a definition |
| `utils.cpp`, `q_import.c`, `assertive.c` | Paths, text parsing from Quake III, asserts |

`yacc_source.txt.tab.c` and `lex.yy.c` are the output of bison 1.28 and flex 2.5.4a for the two `.txt` files.
[asset_manager.tsv](../../workspace/names/asset_manager.tsv) lists the functions with their address and source file.

## Differences from the converter

[converter](../converter) is built from the same folder with `CONVERTER` defined. The windows, the controls and `resdef.cpp` are only in
Asset Manager; `converter.cpp`, `server.cpp` and `md4.c` are only in the converter. In the shared files `#ifdef CONVERTER` marks what differs.
