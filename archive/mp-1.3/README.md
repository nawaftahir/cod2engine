# mp-1.3 — Call of Duty 2 multiplayer client 1.3, Windows

Rebuilds `CoD2MP_s.exe`, the Call of Duty 2 1.3 multiplayer client for Windows (1,974,272 bytes, SHA-256 `8f482e64…12cc`, see
[checksums.yml](checksums.yml)) from C/C++ source with the original compiler.

**Status: identical.** `make check` rebuilds the exe byte for byte: SHA-256 equals retail and all
1,974,272 header and section bytes match. The rebuilt client boots, loads the menus and plays online
on a 1.3 server. A few places (about a dozen, each commented) use a spelling chosen only to make the compiler
produce the retail code: a call that never runs, an always-true test, extra parentheses, or unused
symbols. They add no code; the original spelling there is not known yet.

## Renderer

`src/gfx_d3d/` is the source of `gfx_d3d_mp_x86_s.dll`, the Direct3D 9 renderer the client loads (1,855,488 bytes,
SHA-256 `243505f5…a6b2`). **Status: identical**, header included. Tested in the game together with our exe.

- 58 renderer files, 7 engine files and libjpeg 6b (`src/jpeg-6b/`). It is built by `gfx.mk`.
- The engine files (`src/universal/com_math.cpp`, `q_shared.cpp`, ...) are shared with the client.
  `GFX_DLL` marks the few places where the two binaries need different code.
- Names: [gfx_names.tsv](gfx_names.tsv) lists every function and where its name comes from. About half of the
  game functions have a name found in a Mac build of the game, about a quarter one from CoD4 or another reference;
  for the rest the original name is not known, so the name is ours.
- Places marked `stand-in` are not the original spelling. They do nothing at run time and only make the compiler
  produce the retail code. Some `volatile`, `noinline` and `#pragma optimize` uses may be the same.

## Source

| Path | Contents |
|---|---|
| `src/` | The complete source: every file the build compiles or includes |
| `src/gfx_d3d/`, `src/jpeg-6b/` | The renderer DLL (see above) |
| `src/unknown/` | Objects whose original source files are unknown (empty objects standing in for files the retail link contains) |
| `tools/` | `shameter.py` (same-offset meter), `rsrc.py` (copies the icon resource from your exe) |
| `guidpin.c` | `LD_PRELOAD` shim: gives the linker's `UuidCreate` the retail PDB GUID |

## Build

Needs Docker and a Wine image with Visual C++ .NET 2003 (`cl` 13.10.3077, `link` 7.10) named
`cod2-msvc71-vs2003-ft` (adds `faketime`, see `ft.Dockerfile`), a `vc70/` folder with
Visual C++ .NET 2002 `cl`/`lib` (the retail `mss32.lib` stub was built with it), `dsound.lib`,
and the Summer 2004 DirectX SDK `d3d9.lib`. Microsoft tools and libraries are not included.

Where to get them (Microsoft no longer sells these; you need your own licensed copies):

| Needed | Product | Source |
|---|---|---|
| `cl` 13.10.3077, `link` 7.10, `dsound.lib`, Platform SDK libs | Visual Studio .NET 2003 Professional (Visual C++ 7.1) | Archive.org [Disc 1](https://archive.org/details/X09-46364), [Disc 2](https://archive.org/details/X09-46368), [Prerequisites](https://archive.org/details/X09-46366); or Visual Studio subscription downloads |
| `vc70/cl.exe`, `vc70/lib.exe` | Visual Studio .NET 2002 Professional (Visual C++ 7.0) | Archive.org [Disc 1](https://archive.org/details/X08-65717), [Disc 2](https://archive.org/details/X08-65718) |
| `d3d9.lib` (import hint 9) | DirectX 9.0c SDK, Summer 2004 | Archive.org [dxsdk_sum2004](https://archive.org/details/dxsdk_sum2004). The [December 2004](https://archive.org/details/dxsdk_dec2004) SDK gives import hint 10 and does not match |

The compiler runs under Wine inside Docker; any 32-bit Wine image with the VS .NET 2003
`Vc7` folder copied in works, tagged `cod2-msvc71-vs2003` for `ft.Dockerfile`.

    make release ANCHOR=/path/to/CoD2MP_s.exe DXSDK=/path/to/dxsdk   # build/release/CoD2MP_s.exe
    make check   ANCHOR=/path/to/CoD2MP_s.exe DXSDK=/path/to/dxsdk   # meter + byte compare
    make gfx-check ANCHOR=... DXSDK=...                               # the renderer DLL (expected next to the exe)
    make check-all ANCHOR=... DXSDK=...                               # both

`ANCHOR` is your own copy of the retail exe; the build reads only its icon resource.
The link runs under `faketime` at the retail timestamp so the header is reproducible.

The libwww objects embed `__FILE__` paths from the retail build machine, so the build mounts
`src/` at `/builds/pc_1.3_1_1/pc/cod2src` inside the container.
