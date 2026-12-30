# sp-1.3 — Call of Duty 2 singleplayer, patch 1.3, Windows

Rebuilds the two singleplayer binaries of a game patched to 1.3 from C/C++ source with the original compiler.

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
| 1.2 (the copy we compared) | `07072ca6…2199` | 84 changed code bytes, a rewritten import table and an extra section |

The reference is the Steam exe unpacked, with the header and resources of the 1.3 disc exe. The same steps on the
multiplayer exe give the retail 1.3 file exactly.

The renderer is not protected: `5b364adc…a584` is the SHA-256 of the 1.3 disc file, the Steam file and this build.

The rebuilt exe and renderer were started together: the menu and the mission `88ridge` load and play.

## Source

| Path | Contents |
|---|---|
| `src/` | The complete source of both, in the folders the Mac version's debug symbols name |
| `src/gfx_d3d/`, `src/jpeg-6b/` | The renderer. It shares `src/universal/` and other files with the exe; `GFX_DLL` marks lines only the renderer needs, `GFX_SP` lines the multiplayer renderer does not have |
| `src/unknown/` | Empty objects standing in for files the retail link contains; their original names are unknown |
| `tools/rsrc.py` | Copies the icon from your exe |
| `guidpin.c` | `LD_PRELOAD` shim: gives the linker's `UuidCreate` the retail PDB GUID |

Names marked "original name unknown" are ours.

## Build

Same tools as [mp-1.3](../mp-1.3/README.md#build): Docker, the `cod2-msvc71-vs2003-ft` image, a `vc70/` folder and the
Summer 2004 DirectX SDK. Microsoft tools and libraries are not included.

    make check     ANCHOR=/path/to/CoD2SP_s.exe DXSDK=/path/to/dxsdk   # the exe
    make gfx-check DXSDK=/path/to/dxsdk                                # the renderer DLL
    make check-all ANCHOR=... DXSDK=...                                # both

`ANCHOR` is your own copy of the retail exe; the build reads only its icon. The results are compared with the
SHA-256 values in [checksums.yml](checksums.yml).
