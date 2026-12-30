# cod2rad64

`cod2rad64.exe` 1.0 (533,504 bytes), the 64-bit light compiler of the Call of Duty 2 mod tools. It is the same program as
[cod2rad](../cod2rad/README.md), built with the x64 compiler of Visual Studio 2005 Beta 2.

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml). It needs
[unused helper functions](#helper-functions) for that. They are not original code.

## Build and check

Needs Docker, `python3` and `gcc` with 32-bit support (`gcc-multilib`). The last step runs Microsoft's `mt.exe`, so it needs Windows
with WSL.

| Needed | Where | From |
|---|---|---|
| Compiler image `cod2-msvc80b2-x64` | Docker | `toolchains/msvc80b2-x64/from_disc.sh DISC.iso`, then `make toolchain`. It is built on the image `cod2-radiant-msvc71`. The disc is [on archive.org](https://archive.org/details/MS_Visual_Studio_2005_Team_Suite_Beta_2) |
| Original `cod2rad64.exe`, only to compare | `binaries/cod2rad64.exe` | The official Call of Duty 2 Mod Tools (2006), folder `bin/` |

From the root of the repository:

```
python3 tools/gate.py cod2rad64
```

Or here, with your own path: `make check ANCHOR=/path/to/cod2rad64.exe`. The result is `build/cod2rad64.exe`.

## Source

[srcs.mk](srcs.mk) lists the compiled files in link order. The folders are the same as for [cod2rad](../cod2rad/README.md#source).
`COD2RAD` is defined, and the compiler defines `_WIN64`. The 64-bit program has no inline assembler, uses four threads instead of
two, and has larger memory blocks.

## Helper functions

The linker folds equal functions into one copy. Which copy stays depends on every function it was given, also on unused ones that
leave no trace in the exe. The unused functions of the original are not all known.

`x64/helpers.json` lists places for 160 small unused functions. `x64/helpers.py` adds them to the copy of the source that is
compiled, never to `src/`. The linker drops all of them. They are not original code, and other lists would work too: the match
proves the code and data in `src/`, not which unused functions the original had.

A change to the functions in the source can need a new list.

## A bug of the original

`cod2rad64.exe` crashes when the game's `main/` folder holds more than one `.iwd` file, so with every normal install.
`FS_AddIwdFilesForGameDirectory` (`com_files.cpp`) sorts a list of pointers with an element size of 4 instead of 8. The source keeps
the bug, because the match needs it. With all game files in a single `.iwd` it works.
