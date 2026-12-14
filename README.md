# ONScripter-EN for Xbox 360 (Tsukihime)

An unofficial port of [ONScripter-EN](https://github.com/Galladite27/ONScripter-EN), the engine that runs the
Mirror Moon English release of *Tsukihime*, to the Xbox 360. It runs as a normal `.xex` from Aurora on an
RGH/JTAG console, from USB or installed as a GOD package.

**No game is included.** Players need their own copy of the Mirror Moon English release. This project
contains no TYPE-MOON or Mirror Moon files or artwork, and is not affiliated with TYPE-MOON, Mirror Moon,
Microsoft or the ONScripter-EN authors.

## For players

Download `Tsukihime-360-GOD-Kit.zip` from Releases. It contains the `.xex`, a `Make-GOD.bat` that turns your
own game folder into a GOD package on Windows, a controls sheet and full
instructions (`README.txt`).

Tested on a real RGH console with Aurora (USB and GOD), and in Xenia Canary.

Controls: A advance/select, B or START menu, X skip, Y auto, LB/RB text history, hold RT fast-forward,
BACK one-page mode, D-pad/left stick move the cursor. Saves go to `Hdd1:\TsukihimeSaves\` (USB if there's
no hard drive), shared between the USB and GOD versions.

## For developers

The port is a set of small patches on pinned upstream commits plus a few new files. `BUILDING.md` explains
how to rebuild everything from scratch on Linux (or WSL); `scripts/build-all.sh` does it in one go.

| Folder | What it is |
|---|---|
| `src/` | The Xbox 360 platform layer (`xsdk_platform.cpp`: storage, game/save folders, log, error screen), an SMPEG stand-in, the makefile |
| `patches/onscripter-en.patch` | Engine changes: controller map, D-pad, path delimiter, audio rate, save folder, start-up checkpoints |
| `patches/xsdk.patch` | Two xsdk changes so the title also starts in Xenia (non-fatal display LUT wait, longer GPU set-up wait) |
| `sdl-xsdk/` | SDL 1.2 video, audio and controller drivers for xsdk |
| `scripts/` | Build steps 01-06 (fetch + patch, toolchain, xsdk, libraries, game, player kit) |
| `kit/` | The player kit: `Make-GOD.bat`/`make-god.ps1`, README, controls |

Built with [xsdk](https://github.com/xenosworks/xsdk), an open-source (MIT) Xbox 360 SDK. No Microsoft
SDK code is used.

## License

The port's own code is GPL v2 or later, like ONScripter-EN (see `LICENSE`). The SDL drivers in `sdl-xsdk/`
are LGPL v2.1 or later, like SDL. The player kit's `licenses/` folder carries the license of every
component in the `.xex` and the bundled tools (SDL, SDL_image, SDL_ttf, SDL_mixer, FreeType, libpng, zlib,
libjpeg, libogg, libvorbis, bzip2, xsdk, extract-xiso, iso2god-rs).

## Credits

ONScripter by Ogapee; ONScripter-EN by Haeleth, Mion, Galladite and contributors; xsdk by its authors;
libSDLXenon (portable SDL 1.2 base); extract-xiso (XboxDev); iso2god-rs (Ilia Pozdnyakov).
