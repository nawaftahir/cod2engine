# effectsed

`CoD2_EffectsEd.exe` 1.0 (1,236,992 bytes), the effects editor of the Call of Duty 2 mod tools. It makes and previews the `.efx` effect files
of the game.

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml).

## Build and check

Needs Docker and `gcc` with 32-bit support (`gcc-multilib`). The compiler image `cod2-radiant-msvc71` (Visual C++ .NET 2003 under Wine) is shared by the mod tools; [../cod2radiant](../cod2radiant/README.md)
says how to make it.

| Needed | In `binaries/` | From |
|---|---|---|
| Original `CoD2_EffectsEd.exe` | `CoD2_EffectsEd.exe` | The official Call of Duty 2 Mod Tools (2006), folder `bin/` |

From the root of the repository:

```
python3 tools/gate.py effectsed
```

Or here, with your own path: `make check ANCHOR=/path/to/CoD2_EffectsEd.exe`. The result is `build/CoD2_EffectsEd.exe`. The build copies the
icons and pictures from your exe.

## Source

[srcs.mk](srcs.mk) lists the compiled files in link order.

| Folder | Contents |
|---|---|
| `src/EffectsEd/` | The editor: main window, segment list, property pages, graphs, playback, media browser, SourceSafe, dialogs and menus |
| `src/EffectsCore/` | The effects system |
| `src/libs/cmdlib/` | File helpers shared by the tools |
| `src/universal/`, `src/qcommon/`, `src/script/`, `src/xanim/`, `src/cgame/`, `src/win32/` | Engine code shared with the game |
| `src/zlib/` | zlib and unzip |
| `src/unknown/` | Three empty files; their original names are unknown |

[effectsed.tsv](../../workspace/names/effectsed.tsv) lists the functions and where each name comes from.

## Differences from other programs

- `EFFECTSED` is defined. The effects system is shared with the game; `#ifdef EFFECTSED` marks what only the editor has, like writing `.efx` files.
- The effects system is linked as a static library.
- It draws with `gfx_d3d_tools.dll` ([../gfxtools](../gfxtools)).

## Run

Copy the exe into the `bin` folder of the mod tools. Close full-screen games first, or it can stop with "Couldn't attach to window".
