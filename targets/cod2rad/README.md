# cod2rad

`cod2rad.exe` 1.0 (401,408 bytes), the light compiler of the Call of Duty 2 mod tools. It computes the lightmaps, the light grid and the
model lighting of a compiled map.

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml).

## Build and check

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). The compiler image `cod2-radiant-msvc71` (Visual C++ .NET 2003 under Wine) is shared by the mod tools; [../cod2radiant](../cod2radiant/README.md)
says how to make it.

| Needed | In `binaries/` | From |
|---|---|---|
| Original `cod2rad.exe`, only to compare | `cod2rad.exe` | The official Call of Duty 2 Mod Tools (2006), folder `bin/` |

From the root of the repository:

```
python3 tools/gate.py cod2rad
```

Or here, with your own path: `make check ANCHOR=/path/to/cod2rad.exe`. The result is `build/cod2rad.exe`.

## Source

[srcs.mk](srcs.mk) lists the compiled files in link order.

| Folder | Contents |
|---|---|
| `src/cod2rad/` | The light compiler: options, map loading, geometry, light grid, lightmaps, point lights, model shadows |
| `src/cod2map/` | Two files shared with the map compiler |
| `src/common/`, `src/libs/cmdlib/` | Code shared by the tools: BSP file, threads, file helpers |
| `src/universal/`, `src/qcommon/`, `src/script/`, `src/xanim/`, `src/gfx_d3d/`, `src/win32/` | Engine code shared with the game: math, parsing, memory, models, image decoding, trace |
| `src/zlib/` | zlib and unzip |

[cod2rad.tsv](../../workspace/names/cod2rad.tsv) lists the functions with their address and source file. Names that start with `UNNAMED_`
are unknown.

## Differences from other programs

`COD2RAD` is defined. In the shared files `#ifdef COD2RAD` marks where the light compiler differs. The asserts are compiled in, unlike in
the game.
