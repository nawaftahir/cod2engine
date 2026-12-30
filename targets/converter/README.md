# converter

`converter.exe` 1.0 (593,920 bytes) of the Call of Duty 2 mod tools. It turns the assets set up in Asset Manager (GDT files) into the
files the game loads. It reads the definition files in `deffiles`, calls one converter DLL per type of asset and skips what is up to date.
It can also share finished assets through a MySQL database, a file server and Perforce.

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml).

## Build and check

Needs Docker. The compiler image `cod2-radiant-msvc71` (Visual C++ .NET 2003 under Wine) is shared by the mod tools; [../cod2radiant](../cod2radiant/README.md)
says how to make it.

| Needed | In `binaries/` | From |
|---|---|---|
| Original `converter.exe`, only to compare | `converter.exe` | The official Call of Duty 2 Mod Tools (2006), folder `bin/` |
| Perforce client API: 3 libraries and 11 headers | `p4api/` | The same files as for [../cod2radiant](../cod2radiant/README.md) |
| `LINK.EXE` 6.00.8447 and `MSPDB60.DLL` | `vc6/` | Visual C++ 6.0 with Service Pack 5: [itsmattkc/MSVC600](https://github.com/itsmattkc/MSVC600), folders `VC98/Bin` and `Common/MSDev98/Bin`. MD5 `24323f3eb0d1afa112ee63b100288547` and `4a5daa9e8baa232077792f5031d40532` |

From the root of the repository:

```
python3 tools/gate.py converter
```

Or here, with your own paths: `make check ANCHOR=/path/to/converter.exe P4API=/path/to/p4api VC6=/path/to/vc6`. The result is
`build/converter.exe`.

## Source

Everything is in `src/asset_manager/`, except the import library of `libmySQL.dll` 4.0.23, the DLL that comes with the mod tools: it is made
from [libmysql.def](libmysql.def) and [libmysql.c](libmysql.c) with the Visual C++ 6 linker. [srcs.mk](srcs.mk) lists the compiled files in
link order.

| Files | Contents |
|---|---|
| `converter.cpp`, `ConvertValue.h` | The program: options, lists of assets, checks for changed files, calls into the converter DLLs |
| `server.cpp` | The shared assets: MySQL, file server and Perforce |
| `parser.cpp`, `parsetree.cpp`, `yacc_source.txt`, `lex_source.txt` | Reader of the definition files |
| `Type*`, `Value*`, `Variable*`, `Op*`, `Const*`, `Object` | The types, values and expressions of a definition |
| `utils.cpp`, `q_import.c`, `md4.c`, `assertive.c` | Paths and files, text parsing from Quake III, checksums, asserts |
| `mysql.h` | The part of the MySQL API the program uses |

`yacc_source.txt.tab.c` and `lex.yy.c` are the output of bison 1.28 and flex 2.5.4a for the two `.txt` files.
[converter.tsv](../../workspace/names/converter.tsv) lists the functions with their address, source file and where the name comes from.

## Differences from Asset Manager

[asset_manager](../asset_manager) is built from the same folder. The converter has no windows: it leaves out the controls and `resdef.cpp` and
adds `converter.cpp`, `server.cpp` and `md4.c`. In the shared files `#ifdef CONVERTER` marks what differs.

## Run

Copy the exe into the `bin` folder of the mod tools and call it for example with `converter build all`. It writes and deletes files in the game
folder, so try it on a copy first.

## Credit

Many names come from [converter-cod4](https://github.com/7894752/converter-cod4), a reconstruction of the Call of Duty 4 converter by Jane,
published by Rose. The order of the functions in `converter.cpp` follows it too.
