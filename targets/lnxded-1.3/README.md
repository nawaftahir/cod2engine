# lnxded-1.3

`cod2_lnxded_1_3` (1,318,204 bytes), the Linux dedicated server of Call of Duty 2 1.3 (protocol 118).

The build gives the same file as the original, byte for byte. Its SHA-256 is in [checksums.yml](checksums.yml).

## Build and check

Needs only Docker. The toolchain image is Ubuntu 5.10 with GCC 3.3.6, see [linux-breezy](../../toolchains/linux-breezy/README.md). Make it
once, here:

```
make toolchain
```

Then, from the root of the repository:

```
python3 tools/gate.py lnxded-1.3
```

Or here:

```
make          # build/cod2_lnxded_1_3
make check    # the same, and compare its SHA-256 with checksums.yml
```

The original server is not needed for this. With your own copy, Python 3 and binutils you can also compare file by file:

```
make verify ANCHOR=/path/to/cod2_lnxded_1_3
```

## Source

The [Makefile](Makefile) lists the compiled files in link order, and the files that need other compiler flags.

| Folder | Contents |
|---|---|
| `src/server_mp/`, `src/game_mp/`, `src/game/`, `src/bgame/` | Server and game rules |
| `src/qcommon/`, `src/universal/`, `src/script/`, `src/xanim/`, `src/EffectsCore/`, `src/stringed/`, `src/botlib/` | Engine: files, network, collision, scripts, animation, effects, text |
| `src/unix/` | Linux: start, console input, network, threads |
| `src/client/snd_null.cpp`, `src/cgame_mp/cg_predict_mp.cpp` | Empty sound functions, and the movement prediction shared with the client |
| `src/punkbuster/`, `src/zlib/` | The PunkBuster server part, zlib and unzip |
| `src/unknown/` | Files whose original names are unknown |

## Differences from the Windows client

[mp-1.3](../mp-1.3) is built from the same server and game code. `DEDICATED` is defined here; `#ifdef DEDICATED` marks where the two differ.
The server is compiled without optimization (`-O0`) and leaves out the client, menus, sound and renderer.
