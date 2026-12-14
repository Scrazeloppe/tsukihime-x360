#!/bin/bash
# Makes the player kit, Tsukihime-360-GOD-Kit.zip, in $OUT: the release default.xex, the Make-GOD
# script, the Windows GOD tools (downloaded from their own releases) and every license.
# Run 05-game.sh release first.
set -e
. "$(dirname "$0")/config.sh"

XEX="$OUT/release/default.xex"
[ -f "$XEX" ] || die "no release build: run 05-game.sh release"
DL="$WORK/downloads"; mkdir -p "$DL"

say "Downloading the Windows GOD tools"
get() { [ -s "$DL/$1" ] || curl -fsSL -o "$DL/$1" "$2"; echo "$1"; }
get extract-xiso-Win64_Release.zip https://github.com/XboxDev/extract-xiso/releases/download/build-202609111233/extract-xiso-Win64_Release.zip
get iso2god.exe          https://github.com/iliazeus/iso2god-rs/releases/download/v1.8.1/iso2god-x86_64-windows.exe
get iso2god-LICENSE.txt  https://raw.githubusercontent.com/iliazeus/iso2god-rs/v1.8.1/LICENSE
rm -rf "$DL/extract-xiso" && mkdir -p "$DL/extract-xiso"
python3 - "$DL/extract-xiso-Win64_Release.zip" "$DL/extract-xiso" <<'EOF'
import sys, zipfile, os
z = zipfile.ZipFile(sys.argv[1])
for n in z.namelist():  # the zip's paths use backslashes; keep the file names only
    base = n.replace('\\', '/').split('/')[-1]
    if base and not n.endswith(('/', '\\')):
        open(os.path.join(sys.argv[2], base), 'wb').write(z.read(n))
EOF

K="$OUT/Tsukihime-360-GOD-Kit"
say "Assembling $K"
rm -rf "$K" && mkdir -p "$K/tools/extract-xiso" "$K/tools/iso2god" "$K/licenses"
cp "$REPO"/kit/* "$K/"
cp "$XEX" "$K/"
cp "$DL/extract-xiso/extract-xiso.exe" "$K/tools/extract-xiso/"
cp "$DL/iso2god.exe" "$K/tools/iso2god/"

# licenses of everything inside default.xex and the tools
L="$K/licenses"; S="$ONS/extlib/src"
pick() { local dest=$1; shift; for f in "$@"; do [ -f "$f" ] && { cp "$f" "$L/$dest"; return; }; done; die "license not found: $dest"; }
pick ONScripter-EN-COPYING.txt    "$ONS/COPYING"
pick SDL-COPYING.txt              "$S/SDL-1.2.15/COPYING"
pick SDL_image-COPYING.txt        "$S/SDL_image-1.2.12/COPYING"
pick SDL_ttf-COPYING.txt          "$S/SDL_ttf-2.0.11/COPYING"
pick SDL_mixer-COPYING.txt        "$S/SDL_mixer-1.2.12/COPYING"
pick FreeType-FTL.txt             "$S/freetype-2.13.0/docs/FTL.TXT"
pick libpng-LICENSE.txt           "$S/libpng-1.6.39/LICENSE"
pick zlib-LICENSE.txt             "$S/zlib-1.2.13/LICENSE" "$S/zlib-1.2.13/README"
pick libjpeg-README.txt           "$S/jpeg-9f/README"
pick libogg-COPYING.txt           "$S/libogg-1.3.5/COPYING"
pick libvorbis-COPYING.txt        "$S/libvorbis-1.3.7/COPYING"
pick bzip2-LICENSE.txt            "$S/bzip2-1.0.8/LICENSE"
pick xsdk-LICENSE.txt             "$XSDK/LICENSE"
pick xsdk-THIRD_PARTY_NOTICES.txt "$XSDK/THIRD_PARTY_NOTICES.md"
pick extract-xiso-LICENSE.TXT     "$DL/extract-xiso/LICENSE.TXT"
pick iso2god-LICENSE.txt          "$DL/iso2god-LICENSE.txt"

say "Zipping"
cd "$OUT"
rm -f Tsukihime-360-GOD-Kit.zip
python3 -m zipfile -c Tsukihime-360-GOD-Kit.zip Tsukihime-360-GOD-Kit
ls -la "$OUT"/*.zip
