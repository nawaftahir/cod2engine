# converter: converter 1.0 of the Call of Duty 2 mod tools, Windows

Rebuilds `converter.exe` 1.0 (593,920 bytes, SHA-256 `556ce57a…c071`, see [checksums.yml](checksums.yml)) from C/C++ source
with the original compiler. The converter turns the assets set up in Asset Manager (GDT files) into the files the game loads.
It reads the definition files in `deffiles`, calls one converter DLL per type of asset and skips what is up to date. It can also
share finished assets through a MySQL database, a file server and Perforce, as the studio did.

**Status: identical.** `make check` rebuilds the exe byte for byte. Run on the data of the official mod tools (`build all`,
`clean all`, `-single`), the retail and the rebuilt exe leave the same 696 files.

## Source

One folder, as on the build machine (`e:\trees\asset_manager\asset_manager`, recorded in the assert messages). `asset_manager.exe`
([../asset_manager](../asset_manager)) was built from the same folder: the asserts of the shared files have the same line numbers in
both. What only the editor uses is left out here.

| Files | Contents |
|---|---|
| `converter.cpp`, `ConvertValue.h` | The program: options, lists of assets, checks for changed files, caches, calls into the converter DLLs |
| `server.cpp` | The shared asset cache: MySQL, file server and Perforce |
| `parser.cpp`, `parsetree.cpp`, `yacc_source.txt`, `lex_source.txt` | Reader of the definition files (bison 1.28, flex 2.5.4a) |
| `Type*`, `Value*`, `Variable*`, `Op*`, `Const*`, `Object` | The types, values and expressions of a definition |
| `utils.cpp`, `q_import.c`, `md4.c`, `assertive.c` | Paths and files, text parsing from Quake III, profiler, checksums, asserts |
| `mysql.h` | The part of the MySQL API the program uses, written for this build |
| [libmysql.def](libmysql.def), [libmysql.c](libmysql.c) | Make the import library of `libmySQL.dll` 4.0.23, the DLL that comes with the mod tools |
| [names.tsv](names.tsv) | Every function from our objects with its address, source file and where its name comes from |

`yacc_source.txt.tab.c` and `lex.yy.c` are generated: `gengrammar.sh` makes the same files from `yacc_source.txt` and `lex_source.txt`.
Inline assembler is used only in the assert macro (`int 3`) and for `rdtsc` in the profiler.

## Credit

Most names that the exe does not record come from **[converter-cod4](https://github.com/7894752/converter-cod4)** (reconstruction by
Jane, published by Rose), a byte-identical reconstruction of the Call of Duty 4 version, and from its list of names in the link map of a
later build. The order of the functions in `converter.cpp` follows it too.

## What is known and what is not

Identical bytes prove what the code does, not how it was written. This is what is not proven:

- **Function names:** `names.tsv` says for each of the 427 functions where its name comes from. 70 are in the text of this exe or of
  `asset_manager.exe`, 92 in the link map of a later build, 201 come from that Call of Duty 4 source, and 39 from the finished game
  source, Quake III, bison, flex, Perforce and other public code. 17 follow the names next to them. 8 are ours, because the original is
  not known.
- **File names:** 21 of the 42 compiled files are recorded in this exe and `Object.cpp` and `ValueScope.cpp` in `asset_manager.exe`. The
  others are named after their class or follow the Call of Duty 4 version.
- **Variables and constants:** what appears in an assert has its original name. Most other members, locals and constants are ours or follow
  that source.
- **Source text:** the wording is a reconstruction. The order of the functions and the length of the files follow the line numbers in the
  asserts.

## Build

Needs Docker. The compiler image is the one of `../cod2radiant` (Visual Studio .NET 2003, `cl` 13.10.3077, under Wine 5); see its
README for the discs and `toolchain/from_discs.sh`.

| Needed | Where |
|---|---|
| Compiler image `cod2-radiant-msvc71` | `make toolchain` after `../cod2radiant/toolchain/from_discs.sh` |
| Perforce client API in `p4api/`: 3 libraries (2004.2) and 11 headers (2005.1) | The same files as for `../cod2radiant`, step 3 of its README |
| `LINK.EXE` 6.00.8447 and `MSPDB60.DLL` in `vc6/` | Visual C++ 6.0 with Service Pack 5: `VC98/Bin` and `Common/MSDev98/Bin`, for example from [itsmattkc/MSVC600](https://github.com/itsmattkc/MSVC600). MD5 `24323f3eb0d1afa112ee63b100288547` and `4a5daa9e8baa232077792f5031d40532` |
| `converter.exe` 1.0 | The official Call of Duty 2 Mod Tools (2006), `bin/` folder. Check its SHA-256 against [checksums.yml](checksums.yml) |

```
make check ANCHOR=/path/to/converter.exe
```

It prints both SHA-256 values and compares the files byte by byte. `P4API=/path` and `VC6=/path` select other folders. The result is
`build/converter.exe`.

How it matches: the asserts record the folder of the build machine, so the build gives Wine a drive `E:` with that tree. The import
library of `libmySQL.dll` is made with the Visual C++ 6 linker, because the exe records that linker too. The final link runs under
`faketime` at the retail time.

## Run

Copy the exe into the `bin` folder of the mod tools and call it with the options of the retail exe, for example `converter build all`. It
writes and deletes files in the game folder, so try it on a copy first.
