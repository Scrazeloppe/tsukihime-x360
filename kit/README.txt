TSUKIHIME FOR XBOX 360 (RGH / Aurora)
=====================================

An Xbox 360 port of ONScripter-EN, the engine that runs the Mirror Moon English
release of Tsukihime. It runs from Aurora on an RGH/JTAG console.

THE GAME IS NOT INCLUDED. You need your own copy of the Mirror Moon English
release (the folder with nscript.dat, arc.sar, arc.nsa, arc1.nsa and the CD
music folder). Nothing in your game folder has to be edited.


WHAT'S IN THIS KIT
------------------
  default.xex      the game engine for the 360
  Make-GOD.bat     drag your game folder onto this to make a GOD package
  make-god.ps1     the script Make-GOD.bat runs
  CONTROLS.txt     the controller layout
  tools\           extract-xiso and iso2god (open-source tools the script uses)
  licenses\        licenses and credits


OPTION A: GAMES ON DEMAND PACKAGE (recommended)
------------------------------------------------
1. Unzip this kit anywhere on a Windows PC.
2. Drag your game folder (the one with nscript.dat) onto Make-GOD.bat.
   The folder above it works too. Your game folder is only read, never changed.
3. Wait a minute or two. The package appears in  output\54534B48
4. Copy the whole 54534B48 folder to  Hdd1:\Content\0000000000000000\
   on your 360 (FTP, or a USB stick and Aurora's file manager).
5. In Aurora, make sure Hdd1:\Content\0000000000000000 is a scan path, rescan,
   and start Tsukihime.

The package contains your copy of the game. Keep it for your own console.


OPTION B: PLAIN FOLDER (no PC tools needed)
-------------------------------------------
1. Copy your game folder to a USB drive or the 360's hard drive.
2. Put default.xex inside it, next to nscript.dat.
3. In Aurora, add that folder as a scan path and rescan.


SAVES
-----
Saves, settings and read-text marks go to  Hdd1:\TsukihimeSaves
(or usb:\TsukihimeSaves if there is no hard drive). Both options share them.
The first time it runs, saves already in your game folder are copied over.

The load menu shows the console's date and time: set the clock in the Xbox
dashboard's System Settings if your saves show odd dates.


CONTROLS
--------
(Also in CONTROLS.txt.)

  A             advance text / select
  B or START    open the menu (save, load, options)
  X             SKIP - fast-forwards through text you've already read
  Y             AUTO - text advances by itself after a short pause
  LB / RB       text history back / forward
  RT (hold)     fast-forward for as long as you hold it
  BACK          one-page mode
  D-pad / left stick   move the cursor in menus and choices
  Right stick click    switch between smooth and sharp scaling
  Xbox button   Guide (Xbox Home returns to Aurora)

  X = skip, Y = auto. Press the same button again, or A, to turn it off.


TROUBLESHOOTING
---------------
- "No game script": pick the folder that holds nscript.dat.
- No music: the CD folder (track01.ogg ...) is missing from your game folder.
- Make-GOD.bat window closes at once or PowerShell is blocked: right-click
  make-god.ps1 > Properties > tick "Unblock", or run it from PowerShell:
    powershell -ExecutionPolicy Bypass -File make-god.ps1 "C:\path\to\Game"
- The game needs about 3x its size (~0.5 GB) of free space on C: while the
  package is being made.


CREDITS AND LICENSES
--------------------
- Port by Nai Desu (github.com/NaiDesu119).
- ONScripter-EN (GPL v2 or later): the engine. This port is GPL too. The
  source code of this build, and how to rebuild it, is at:
  https://github.com/Scrazeloppe/tsukihime-x360
- SDL 1.2, SDL_image, SDL_ttf, SDL_mixer (LGPL), FreeType (FreeType License),
  libpng, zlib, libjpeg, libogg/libvorbis (BSD), xsdk (MIT).
- extract-xiso: This product includes software developed by in <in@fishtank.com>.
  (BSD-style license, see licenses\extract-xiso-LICENSE.TXT)
- iso2god-rs by Ilia Pozdnyakov (MIT, see licenses\iso2god-LICENSE.txt).
- Tsukihime is (c) TYPE-MOON. The English translation is by Mirror Moon.
  This port contains none of the game. It is an unofficial fan project, not
  affiliated with either.
