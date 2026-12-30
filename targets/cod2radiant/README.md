# cod2radiant

`CoD2Radiant.exe` 1.0 (1,794,048 bytes), the map editor of the Call of Duty 2 mod tools.

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml).

## Build and check

Needs Docker, `gcc` with 32-bit support (`gcc-multilib`), and your own copies of these files:

| Needed | From | Check |
|---|---|---|
| Visual Studio .NET 2003 Professional, disc 1: compiler, linker, MFC 7.1, Windows SDK | [archive.org X09-46364](https://archive.org/details/X09-46364), `..._VSPROD1.7z` | MD5 `6c3cd14b51615487985e9f8682108f16` |
| The same, disc 2 | [archive.org X09-46368](https://archive.org/details/X09-46368), `..._VSPROD2.7z` | MD5 `0629309580e1cb6715479c18e581a110` |
| Perforce client API 2004.2: `libclient.lib`, `librpc.lib`, `libsupp.lib` | [Perforce Workshop](https://swarm.workshop.perforce.com/files/guest/jeff_grills/PerforceClientService/p4api), revision 1 of each file | MD5 below |
| Perforce client API 2005.1: 11 headers | [Wayback Machine, p4api.zip](http://web.archive.org/web/20060206150523id_/http://filehost.perforce.com:80/perforce/r05.1/bin.ntx86/p4api.zip) | MD5 `827ece13f91d10d2056924652597f691` |
| Original `CoD2Radiant.exe` | The official Call of Duty 2 Mod Tools (2006), folder `bin/` | SHA-256 in [checksums.yml](checksums.yml) |

Perforce files of other versions give a different exe.

### 1. Compiler image

```
../../toolchains/msvc71/from_discs.sh VSPROD1.7z VSPROD2.7z   # makes msvc710.tar.gz next to the script
make toolchain                                                # makes the Docker image cod2-radiant-msvc71
```

### 2. Perforce API

In `binaries/`:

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

### 3. Build and compare

Put `CoD2Radiant.exe` in `binaries/` too. From the root of the repository:

```
python3 tools/gate.py cod2radiant
```

Or here, with your own paths: `make check ANCHOR=/path/to/CoD2Radiant.exe P4API=/path/to/p4api`. The result is `build/CoD2Radiant.exe`.
The build copies the icons and pictures from your exe.

## Source

The [Makefile](Makefile) lists the compiled files in link order.

| Folder | Contents |
|---|---|
| `src/radiant/` | The editor: windows, dialogs, brushes, patches, entities, map files. `res/` holds the dialogs, menus and strings |
| `src/common/`, `src/libs/cmdlib/` | Code shared by the tools |
| `src/universal/`, `src/script/`, `src/xanim/`, `src/win32/` | Engine code shared with the game. `universal/splines/` holds the camera splines |
| `src/zlib/` | zlib and unzip |

[cod2radiant.tsv](../../workspace/names/cod2radiant.tsv) lists the functions and where each name comes from.

## Differences from other programs

- `COD2RADIANT` is defined. In the shared files `#ifdef COD2RADIANT` marks where the editor differs.
- It is the only tool compiled with `/GL` and linked with `/LTCG` (link-time code generation), like the game client.
- It draws with `gfx_d3d_tools.dll` ([../gfxtools](../gfxtools)).

## Run

Copy the exe into the `bin` folder of the mod tools and start it with `cod2.prj`. Close full-screen games first. If "load last map" crashes at
start-up (the original does too), open the map from the File menu.
