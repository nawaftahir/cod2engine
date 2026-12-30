# mp-1.3

The Call of Duty 2 multiplayer client 1.3 for Windows, two programs from one folder:

| Binary | Size | Built by |
|---|---|---|
| `CoD2MP_s.exe`, the game | 1,974,272 bytes | [Makefile](Makefile) |
| `gfx_d3d_mp_x86_s.dll`, the Direct3D 9 renderer the game loads | 1,855,488 bytes | [gfx.mk](gfx.mk) |

The build gives the same files as the originals, byte for byte. Their SHA-256 values are in [checksums.yml](checksums.yml).

## Build and check

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). Get your own copies of these files:

| Needed | Where it goes | From |
|---|---|---|
| Original `CoD2MP_s.exe` and `gfx_d3d_mp_x86_s.dll` | `binaries/` | The game with patch 1.3 |
| DirectX 9.0c SDK, Summer 2004: `Include/` and `Lib/` | `binaries/dxsdk_sum2004/` | [archive.org dxsdk_sum2004](https://archive.org/details/dxsdk_sum2004) |
| Visual Studio .NET 2003 Professional: `cl` 13.10.3077, `link` 7.10, Windows SDK | the compiler image | archive.org [disc 1](https://archive.org/details/X09-46364), [disc 2](https://archive.org/details/X09-46368) |
| Visual Studio .NET 2002 Professional: `cl` and `lib` with their DLLs | `vc70/` in this folder | archive.org [disc 1](https://archive.org/details/X08-65717), [disc 2](https://archive.org/details/X08-65718) |

The compiler image is called `cod2-msvc71-vs2003-ft`; [Compilers](../../README.md#1-compilers) in the main README says how to make it.

From the root of the repository:

```
python3 tools/gate.py mp-1.3 mp-1.3-gfx
```

Or here, with your own paths (needs the Python package `pefile`):

```
make check     ANCHOR=/path/to/CoD2MP_s.exe DXSDK=/path/to/dxsdk_sum2004   # the game
make gfx-check ANCHOR=/path/to/CoD2MP_s.exe DXSDK=/path/to/dxsdk_sum2004   # the renderer, original next to the exe
make check-all ANCHOR=/path/to/CoD2MP_s.exe DXSDK=/path/to/dxsdk_sum2004   # both
```

The results are `build/release/CoD2MP_s.exe` and `build/gfx/release/gfx_d3d_mp_x86_s.dll`. The build copies the icon from your exe.

## Source

The Makefile and `gfx.mk` list the compiled files in link order. `src/unknown/` holds files whose original names are unknown.
[mp-1.3-gfx.tsv](../../workspace/names/mp-1.3-gfx.tsv) lists the functions of the renderer and where each name comes from.

## Differences from other programs

- The game holds the client and the server. The Linux server ([../lnxded-1.3](../lnxded-1.3)) is built from the same server and game code
  with `DEDICATED` defined. The Windows game defines `W32_CLIENT`.
- Singleplayer ([../sp-1.3](../sp-1.3)) shares the engine code and defines `COD2SP`. The game code of multiplayer is in the folders that end
  in `_mp`.
- The renderer shares its source with the one of singleplayer and with the renderer of the mod tools ([../gfxtools](../gfxtools)), which
  defines `GFX_TOOLS`. `GFX_DLL` marks where shared engine files differ between a renderer and a program.
- Both are compiled with `/GL`, linked with `/LTCG` (link-time code generation) and have no asserts (`NDEBUG`).
