<p align="center">
  <img width="258" height="387" alt="Tsukihime" src="https://github.com/user-attachments/assets/e8546bc5-3b21-40df-a6e3-cb7bf9d872ac" />
</p>



# Tsukihime for Xbox 360

An unofficial port of Tsukihime using [ONScripter-EN](https://github.com/Galladite27/ONScripter-EN), the engine that runs the
Mirror Moon English release of *Tsukihime*, to the Xbox 360. It runs as a normal `.xex` from Aurora on a
Soft/Hard modded console, from USB or installed as a GOD package.

**No game is included.** Players need their own copy of the Mirror Moon English release. This project
contains no TYPE-MOON or Mirror Moon files or artwork, and is not affiliated with TYPE-MOON, Mirror Moon,
Microsoft or the ONScripter-EN authors.

## For players

Download `Tsukihime-360-GOD-Kit.zip` from [Releases](https://github.com/Scrazeloppe/tsukihime-x360/releases).
It contains the `.xex` (the game engine only, no game files), a `Make-GOD.bat` that turns your own game folder
into a GOD package on Windows, a controls sheet and full instructions (`README.txt`).

Tested on a real RGH console with Aurora (USB and GOD), and in Xenia Canary.

### How to install

You need your own copy of the Mirror Moon English release: which comes with the folders `nscript.dat`, `arc.sar`,
`arc.nsa`, `arc1.nsa` and the CD music folder.

**Option A: Games on Demand package (recommended)**

1. Unzip the kit anywhere on a Windows PC.
2. Drag your game folder (the one with `nscript.dat`) directly onto `Make-GOD.bat`, or input the file path to it manually in the cmd window. Your game folder is only read.
3. When it's done, the package is in `output\54534B48`.
4. Copy the whole `54534B48` folder to `Hdd1:\Content\0000000000000000\` on your 360 (FTP, or a USB stick
   and Aurora's file manager).
5. In Aurora, make sure `Hdd1:\Content\0000000000000000` is a scan path, rescan, and start Tsukihime.

**Option B: plain folder**

1. Copy your game folder to a USB drive or the 360's hard drive.
2. Put `default.xex` inside it, next to `nscript.dat`.
3. In Aurora, add that folder as a scan path and rescan.

**Xenia Canary:** open `default.xex` from inside your game folder. It won't start without the game files.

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

Port developed by [Nai Desu](https://github.com/NaiDesu119). Published and maintained by
[Scrazeloppe](https://github.com/Scrazeloppe).

ONScripter by Ogapee; ONScripter-EN by Haeleth, Mion, Galladite and contributors; xsdk by its authors;
libSDLXenon (portable SDL 1.2 base); extract-xiso (XboxDev); iso2god-rs (Ilia Pozdnyakov).
