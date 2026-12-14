# Building

Everything builds on Linux. Ubuntu 22.04/24.04 and Ubuntu under WSL 2 on Windows both work.
Work happens in `~/ons360` (set `WORK=/some/path` to change it). Expect about 10 GB of disk space and 1-2
hours the first time, most of it the cross compiler.

## 1. Packages

```bash
sudo apt-get update
sudo apt-get install -y build-essential bison flex texinfo libgmp-dev libmpfr-dev libmpc-dev \
    curl xz-utils patch python3 git cmake ninja-build autoconf automake libtool pkg-config binutils
```

## 2. Build

```bash
bash scripts/build-all.sh
```

or step by step:

| Step | Does | Output |
|---|---|---|
| `01-fetch.sh` | Clones ONScripter-EN, xsdk and libSDLXenon at the pinned commits (in `scripts/config.sh`), applies `patches/`, copies `src/` in | `~/ons360/onscripter-en`, `xsdk`, `libSDLXenon` |
| `02-toolchain.sh` | Builds xsdk's GCC/binutils/newlib with xsdk's own script (it downloads the GNU sources and checks their hashes). Skipped if already built; set `XSDK_GCC=/path` to reuse one | `~/ons360/xsdk-gcc` |
| `03-xsdk.sh` | Builds `libxsdk.a` | `~/ons360/xsdk/build/libxsdk.a` |
| `04-libs.sh` | Cross-builds SDL 1.2 (with `sdl-xsdk/`) and zlib, bzip2, libpng, libjpeg, FreeType, Ogg, Vorbis, SDL_image, SDL_ttf, SDL_mixer from ONScripter-EN's `extlib/src` | `~/ons360/ports` |
| `05-game.sh [release\|test]` | Builds the engine and makes the `.xex` (title ID `0x54534B48`) | `~/ons360/out/release/default.xex` |
| `06-kit.sh` | Downloads the Windows GOD tools from their GitHub releases, collects the licenses, makes the player kit | `~/ons360/out/Tsukihime-360-GOD-Kit.zip` |

Logs are in `~/ons360/*.log`. Every step can be re-run on its own; `01-fetch.sh` resets the source trees.

## Release vs test build

`release` is what players get. `test` additionally listens for debug commands on UDP port 50361, reports
memory use and logs every image/sound it loads. Don't publish test builds.

`05-game.sh` replaces the builder's home folder path (which the C library keeps in assert messages) with a
neutral one of the same length before making the `.xex`. The `symbols-*.elf` it also writes are for reading
crash addresses and still contain paths: don't publish them.

## Running

- **Console (Aurora, RGH/JTAG):** put `default.xex` in the game folder (the one with `arc.nsa` / `nscript.dat`)
  and launch it, or make a GOD package with the kit. The log goes to a `.log` file beside the `.xex`.
- **Xenia Canary:** open `default.xex` from the game folder. The game folder is read-only there, so saves and
  the log go to Xenia's `cache` folder.

## How the port works

- `xsdk_platform.cpp` finds the game folder (beside the `.xex`, else a `tsukihime` or `ons` folder at the
  top of a USB drive or the hard drive),
  picks a writable save folder (`hdd:/TsukihimeSaves/`, then `usb:/TsukihimeSaves/`, then the game folder,
  then `cache:/`), copies old saves from the game folder once, and shows fatal errors on screen.
- The SDL video driver keeps a 32-bit surface in RAM and scales it to the 1280x720 display each frame;
  audio feeds xsdk's audio output; the controller maps to SDL joystick events, which the engine patch turns
  into keys (see `README.md` for the map).
- ONScripter-EN's MP3/MPEG support (SMPEG) is replaced by a stand-in: Tsukihime uses Ogg Vorbis only.
