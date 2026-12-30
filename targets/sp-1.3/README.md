# sp-1.3

Call of Duty 2 singleplayer 1.3 for Windows, two programs from one folder: the game, built by the [Makefile](Makefile), and the Direct3D 9
renderer it loads, built by [gfx.mk](gfx.mk).

| File | Build | Size | SHA-256 | Status |
|---|---|---|---|---|
| `CoD2SP_s.exe` | **1.2**, linked 2006-03-31 | 1,761,280 | `e79ee9d9…bb71` | identical |
| `gfx_d3d_x86_s.dll` | 1.3, linked 2006-05-02 | 1,851,392 | `5b364adc…a584` | identical |

**The exe is the 1.2 build.** Patch 1.3 changed the multiplayer exe and the renderer, but ships the singleplayer exe
of 1.2: its version text says 1.2 and it was linked two minutes before the 1.2 multiplayer exe.

**The exe is compared before copy protection, so its SHA-256 matches no shipped exe.** Every shipped `CoD2SP_s.exe` is
the same game code with something added on top:

| File | SHA-256 | What was added |
|---|---|---|
| This build | `e79ee9d9…bb71` | nothing |
| 1.3 disc | `258ef398…ed45` | SafeDisc: encrypted code and extra sections |
| Steam | `ab17a89c…2281` | compressed and wrapped by Steam |
| 1.2 (the copy compared here) | `07072ca6…2199` | 84 changed code bytes, a rewritten import table and an extra section |

The reference is the Steam exe unpacked, with the header and resources of the 1.3 disc exe. The same steps on the
multiplayer exe give the retail 1.3 file exactly.

The renderer is not protected: `5b364adc…a584` is the SHA-256 of the 1.3 disc file, the Steam file and this build.

The rebuilt exe and renderer were started together: the menu and the mission `88ridge` load and play.

## Build and check

Needs Docker, `gcc` with 32-bit support (`gcc-multilib`) and the compiler image `cod2-msvc71-vs2003-ft`, the one of the multiplayer client;
[Compilers](../../README.md#1-compilers) in the main README says how to make it.

| Needed | Where it goes | From |
|---|---|---|
| Original `CoD2SP_s.exe`; only its icon is read | `binaries/` | The game with patch 1.3 |
| DirectX 9.0c SDK, Summer 2004: `Include/` and `Lib/` | `binaries/dxsdk_sum2004/` | [archive.org dxsdk_sum2004](https://archive.org/details/dxsdk_sum2004) |
| Visual Studio .NET 2002 Professional: `cl` and `lib` with their DLLs | `vc70/` in this folder | The same files as for [../mp-1.3](../mp-1.3/README.md#build-and-check) |

From the root of the repository:

```
python3 tools/gate.py sp-1.3 sp-1.3-gfx
```

Or here, with your own paths:

```
make check     ANCHOR=/path/to/CoD2SP_s.exe DXSDK=/path/to/dxsdk_sum2004   # the game
make gfx-check DXSDK=/path/to/dxsdk_sum2004                                # the renderer
make check-all ANCHOR=/path/to/CoD2SP_s.exe DXSDK=/path/to/dxsdk_sum2004   # both
```

The results are `build/release/CoD2SP_s.exe` and `build/gfx/release/gfx_d3d_x86_s.dll`. They are compared with the SHA-256 values in
[checksums.yml](checksums.yml).

## Source

The Makefile and `gfx.mk` list the compiled files in link order.

| Folder | Contents |
|---|---|
| `src/game/`, `src/cgame/`, `src/client/`, `src/server/`, `src/ui/` | The singleplayer game: rules and AI, the player's view, client, server, menus |
| `src/bgame/`, `src/universal/`, `src/qcommon/`, `src/script/`, `src/xanim/`, `src/EffectsCore/`, `src/stringed/`, `src/botlib/`, `src/devgui/`, `src/win32/` | Engine code shared with multiplayer |
| `src/gfx_d3d/`, `src/jpeg-6/` | The renderer, and libjpeg 6b |
| `src/zlib/` | zlib and unzip |
| `src/unknown/` | Files without code; their original names are unknown |

## Differences from multiplayer

- `COD2SP` is defined, for the game and for the renderer. In the shared files `#ifdef COD2SP` marks where singleplayer differs.
- The game code of [multiplayer](../mp-1.3) is in the folders that end in `_mp`.
