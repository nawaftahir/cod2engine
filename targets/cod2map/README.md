# cod2map

`cod2map.exe` 1.0 (602,112 bytes), the map compiler of the Call of Duty 2 mod tools. It turns a `.map` file from the editor into the `.d3dbsp`
the game loads: BSP tree, portals, triangles, collision, shadows and visibility.

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml).

## Build and check

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). The compiler image `cod2-radiant-msvc71` (Visual C++ .NET 2003 under Wine) is shared by the mod tools; [../cod2radiant](../cod2radiant/README.md)
says how to make it.

| Needed | In `binaries/` | From |
|---|---|---|
| Original `cod2map.exe`, only to compare | `cod2map.exe` | The official Call of Duty 2 Mod Tools (2006), folder `bin/` |
| `d3dx9.lib` (x86) | `d3dx9_aug2005.lib` | DirectX 9.0c SDK, August 2005: [archive.org dxsdk_aug2005](https://archive.org/details/dxsdk_aug2005), `Lib/x86/`. The Makefile checks its SHA-256 |

From the root of the repository:

```
python3 tools/gate.py cod2map
```

Or here, with your own paths: `make check ANCHOR=/path/to/cod2map.exe D3DX9_LIB=/path/to/d3dx9.lib`. The result is `build/cod2map.exe`.

## Source

[srcs.mk](srcs.mk) lists the compiled files in link order.

| Folder | Contents |
|---|---|
| `src/cod2map/` | The map compiler |
| `src/common/`, `src/libs/cmdlib/` | Code shared by the tools: BSP file, windings, file helpers |
| `src/universal/`, `src/qcommon/`, `src/gfx_d3d/`, `src/win32/` | Engine code shared with the game: math, parsing, files, memory |
| `src/zlib/` | zlib and unzip |

[cod2map.tsv](../../workspace/names/cod2map.tsv) lists the functions with their address, source file and where the name comes from.
Names that start with `UNNAMED_` are unknown.

## Differences from other programs

`COD2MAP` is defined. In the shared files `#ifdef COD2MAP` marks where the map compiler differs, mostly in the math headers. The asserts are
compiled in, unlike in the game.

## Credit

This program starts from [Rose's cod2map reconstruction](https://github.com/7894752/cod2map). Rose worked out its functions, structures
and files; the files keep Rose's header lines. Its ancestor is `q3map`, the Quake III Arena map compiler of id Software (GPL).
