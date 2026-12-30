# gfxtools

`gfx_d3d_tools.dll` (2,154,496 bytes), the Direct3D 9 renderer of the Call of Duty 2 mod tools. CoD2Radiant and EffectsEd load it to draw
their views.

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml).

## Build and check

Needs Docker, `gcc` with 32-bit support (`gcc-multilib`) and the compiler image `cod2-msvc71-vs2003-ft`, the one of the game client;
[Compilers](../../README.md#1-compilers) in the main README says how to make it.

| Needed | In `binaries/` | From |
|---|---|---|
| Original `gfx_d3d_tools.dll`, only to compare | `gfx_d3d_tools.dll` | The official Call of Duty 2 Mod Tools (2006), folder `bin/` |
| DirectX 9.0c SDK, Summer 2004: `Include/` and `Lib/` | `dxsdk_sum2004/` | [archive.org dxsdk_sum2004](https://archive.org/details/dxsdk_sum2004) |

From the root of the repository:

```
python3 tools/gate.py gfxtools
```

Or here, with your own paths: `make check ANCHOR=/path/to/gfx_d3d_tools.dll DXSDK=/path/to/dxsdk_sum2004`. The result is
`build/release/gfx_d3d_tools.dll`.

## Source

[srcs.mk](srcs.mk) lists the compiled files in link order.

| Folder | Contents |
|---|---|
| `src/gfx_d3d/` | The renderer |
| `src/universal/` | Engine code shared with the game: math, parsing, asserts |
| `src/jpeg-6/` | libjpeg 6b of the Independent JPEG Group |
| `src/unknown/` | Six files without code; their original names are unknown |

## Differences from the game renderer

`gfx_d3d_mp_x86_s.dll` ([../mp-1.3](../mp-1.3)) and `gfx_d3d_x86_s.dll` ([../sp-1.3](../sp-1.3)) are built from the same renderer source.

- `GFX_TOOLS` is defined here. `#ifdef GFX_TOOLS` marks where the tools renderer differs.
- The asserts are compiled in. The game renderers are built with `NDEBUG`.
- It is compiled with `/O2` only, the game renderers with `/GL` and `/LTCG` (link-time code generation).
