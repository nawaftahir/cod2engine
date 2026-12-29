# cod2radiant: CoD2Radiant 1.0, the Call of Duty 2 map editor, Windows

Rebuilds `CoD2Radiant.exe` 1.0 (1,794,048 bytes, SHA-256 `b6fc8cff…6bb8`, see [checksums.yml](checksums.yml))
from C/C++ source with the original compiler.

**Status: identical.** `make check` rebuilds the exe byte for byte. The rebuilt editor starts on Windows 10, opens the
original `mp_matmata.map` and draws all views.

## Source

| Path | Contents |
|---|---|
| `src/radiant/` | The editor: windows, dialogs, brushes, patches, entities, map files |
| `src/universal/`, `src/script/`, `src/xanim/` | Engine code shared with the game |
| `src/common/`, `src/libs/cmdlib/` | Tool code shared with the map compiler |
| `src/zlib/` | zlib 1.1.4 |
| `src/res/` | Dialogs, menus, strings and toolbars. Pictures are not included: the build copies them from your exe |
| `tools/images.py` | Copies those pictures |
| `guidpin.c` | `LD_PRELOAD` shim: gives the linker's `UuidCreate` the retail PDB GUID |
| [names.tsv](names.tsv) | Every function and where its name comes from |

- File names: about half are recorded in the retail exe, most others come from Quake III Radiant and the finished client and
  server. Three are ours, because the original is unknown: `com_tools.cpp`, `perforce_util.cpp` and `xanim.cpp`.
- Function names: about three quarters come from Quake III Radiant, a Mac build of the game, the finished client and server, or the
  exe itself. About a tenth are likely names from the Call of Duty 4 editor. The rest are ours.
- Inline assembler is used only for a few math and stack-walk helpers.
- Four places are marked `stand-in`. They do nothing at run time and only make the compiler produce the retail code; the original
  spelling is not known. `entity.cpp` also has one `#pragma auto_inline`. Three asserts the compiler
  dropped and one message in `splines.h` have an unknown text.
- `marker_<file>`: many shared files hold one unused int. Its place in the exe fits this name; the spelling is from Rose's
  [cod2map-cod2](https://github.com/7894752/cod2map-cod2), who has it from later link maps.

## Build

### 1. What you need

Docker, `gcc` with 32-bit support (`gcc-multilib`), and the files below. They are not ours to share, so get your own copies.
Every link in this table was checked on 2026-12-12 and leads to exactly the files that make the exe match, except the mod tools
(see the note).

| Needed | Where | Check |
|---|---|---|
| Visual Studio .NET 2003 Professional, disc 1: compiler, linker, MFC 7.1, Windows SDK | [archive.org X09-46364](https://archive.org/details/X09-46364), `..._VSPROD1.7z` (327 MB) | MD5 `6c3cd14b51615487985e9f8682108f16` |
| The same, disc 2: only for `msobj71.dll` | [archive.org X09-46368](https://archive.org/details/X09-46368), `..._VSPROD2.7z` (138 MB) | MD5 `0629309580e1cb6715479c18e581a110` |
| Perforce client API **2004.2**: `libclient.lib`, `librpc.lib`, `libsupp.lib` | [Perforce Workshop](https://swarm.workshop.perforce.com/files/guest/jeff_grills/PerforceClientService/p4api), **revision 1** of each file | MD5 in step 3 |
| Perforce client API **2005.1** headers (11 files) | [Wayback Machine, p4api.zip](http://web.archive.org/web/20060206150523id_/http://filehost.perforce.com:80/perforce/r05.1/bin.ntx86/p4api.zip) | MD5 `827ece13f91d10d2056924652597f691` |
| `CoD2Radiant.exe` 1.0 | The official Call of Duty 2 Mod Tools (2006), `bin/` folder. Listed for example at [gamepressure](https://www.gamepressure.com/download/call-of-duty-2-mod-tools/zc2d15) | SHA-256 in [checksums.yml](checksums.yml) |

- Mod tools: that page was only looked at, the file was not downloaded. Check the SHA-256 of the exe you get.
- The versions matter. Perforce 2003.x libraries make the exe too small and 2005.1 libraries make it too big. Revision 2 in the
  Workshop is 2008.2, also wrong.
- Take the headers from 2005.1, not from the Workshop. The 2004.2 headers there also build the exe, but two class tables
  come out in the other order (115 bytes differ). Retail probably used the 2004.2 ones; the setup that matches with them is not known.
- Visual Studio .NET 2003 without a service pack (`cl` 13.10.3077). The Windows SDK must be the one from disc 1.
- The exe needs no DirectX SDK. Everything else it links (MFC, C runtime, system import libraries) comes from disc 1.

### 2. Compiler image

```
toolchain/from_discs.sh VSPROD1.7z VSPROD2.7z   # makes toolchain/msvc710.tar.gz, about 5 minutes
make toolchain                                  # makes the Docker image: Debian 11, Wine 5, the compiler
```

### 3. Perforce API

```
mkdir p4api && cd p4api
for f in libclient.lib librpc.lib libsupp.lib; do
  curl -L -o $f "https://swarm.workshop.perforce.com/downloads/guest/jeff_grills/PerforceClientService/p4api/$f?v=1"
done
curl -L -o p4api.zip "http://web.archive.org/web/20060206150523id_/http://filehost.perforce.com:80/perforce/r05.1/bin.ntx86/p4api.zip"
unzip -j p4api.zip '*.h' && rm p4api.zip
md5sum *.lib
```

| File | MD5 |
|---|---|
| `libclient.lib` | `c6370a3ad16ab02381873000ce50aeec` |
| `librpc.lib` | `53ff285583a89cc4730feca0bd21d455` |
| `libsupp.lib` | `59fcc26e2283b62ba53dfa72920e99d8` |

### 4. Build and compare

```
make check ANCHOR=/path/to/CoD2Radiant.exe
```

This takes about a minute. It prints both SHA-256 values and compares the files byte by byte. `P4API=/path` selects another
Perforce folder. The exe is `build/CoD2Radiant.exe`.

How it matches: the exe records the folders of the retail build machine, so the build gives Wine a drive `E:` with that tree.
The link runs under `faketime` at the retail time, with the retail PDB GUID, four times over one PDB as retail did.

## Run

Copy the exe into the `bin` folder of the mod tools and start it with `cod2.prj`. Close full-screen games first: retail has the same limit.
If "load last map" crashes at start-up (retail does too), open the map from the File menu.
