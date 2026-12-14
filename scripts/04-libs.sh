#!/bin/bash
# Cross-builds the engine's libraries into $PORTS:
#   SDL 1.2 (libSDLXenon's portable code + this port's xsdk drivers in sdl-xsdk/), then
#   zlib, bzip2, libpng, libjpeg, FreeType, libogg, libvorbis, SDL_image, SDL_ttf, SDL_mixer
#   (their sources come with ONScripter-EN, in extlib/src).
# Usage: 04-libs.sh [lib ...]   (default: sdl and all the others, in dependency order)
set -e
. "$(dirname "$0")/config.sh"

LOG="$WORK/libs.log"
B="$WORK/libbuild"
SRC="$ONS/extlib/src"
T=powerpc-xsdk-elf
export PATH="$XSDK_GCC/bin:$PATH"
mkdir -p "$B" "$PORTS/lib" "$PORTS/include/SDL" "$PORTS/bin"
[ -f "$XSDK/build/libxsdk.a" ] || die "build libxsdk.a first (03-xsdk.sh)"

# ---- SDL 1.2 ----
build_sdl() {
  local W="$B/SDL-xsdk" HERE="$REPO/sdl-xsdk"
  rm -rf "$W" && mkdir -p "$W"
  # the portable parts only: no other platform's drivers
  (cd "$SDLX" && find include src -name '*.[ch]' | grep -v -E '/(xenon|dc|nds|symbian|win32|windib|windx5|x11|macos|macosx|beos|os2|mint|riscos|qtopia|photon|ps2gs|ps3|ipod|gem|xbios|wscons|svga|fbcon|dga|directfb|ggi|nanox|picogui|quartz|aalib|caca|gapi|bwindow|vgl|wincommon|maccommon|macdsp|macrom|ataricommon|Xext)/' \
    | tar -cf - -T - | tar -xf - -C "$W")
  cp "$HERE/SDL_config_xsdk.h" "$W/include/SDL_config.h"
  mkdir -p "$W/src/video/xsdk" "$W/src/audio/xsdk" "$W/src/joystick/xsdk"
  cp "$HERE"/video/*.c "$W/src/video/xsdk/"
  cp "$HERE"/audio/*.c "$W/src/audio/xsdk/"
  cp "$HERE"/joystick/*.c "$W/src/joystick/xsdk/"
  cd "$W"
  bash "$HERE/patch-pthread.sh" > /dev/null
  local SOURCES CFLAGS o objs="" fail=0
  SOURCES="$(ls src/*.c src/audio/*.c src/cdrom/*.c src/cpuinfo/*.c src/events/*.c src/file/*.c src/joystick/*.c \
    src/stdlib/*.c src/thread/*.c src/timer/*.c src/video/*.c \
    src/video/xsdk/*.c src/audio/xsdk/*.c src/joystick/xsdk/*.c \
    src/cdrom/dummy/*.c src/loadso/dummy/*.c src/thread/pthread/*.c src/timer/unix/*.c \
    | grep -v -E 'SDL_mixer_MMX|SDL_mixer_m68k|SDL_yuv_mmx|SDL_audiodev')"
  CFLAGS="-mcpu=cell -fno-pic -O2 -g -std=gnu99 -Iinclude -I$XSDK/include -D__XSDK__ -Wno-implicit-function-declaration -Wno-incompatible-pointer-types -Wno-int-conversion"
  for s in $SOURCES; do
    o=obj/${s%.c}.o; mkdir -p "$(dirname "$o")"
    if ! ${TC}gcc $CFLAGS -c "$s" -o "$o" 2> "$o.err"; then echo "=== $s"; head -15 "$o.err"; fail=1; fi
    objs="$objs $o"
  done
  [ $fail = 0 ] || die "SDL build failed"
  rm -f libSDL.a && ${TC}ar rcs libSDL.a $objs
  cp libSDL.a "$PORTS/lib/"
  cp include/*.h "$PORTS/include/SDL/"
}

# ---- the rest: autotools cross builds, linked the way xsdk titles link ----
export CC=$T-gcc CXX=$T-g++ AR=$T-ar RANLIB=$T-ranlib STRIP=$T-strip
export CFLAGS="-mcpu=cell -fno-pic -O2 -g -ffunction-sections -fdata-sections"
export CXXFLAGS="$CFLAGS"
CFLAGS="$CFLAGS -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -Wno-error=implicit-function-declaration"
export CPPFLAGS="-I$PORTS/include"
export LDFLAGS="-L$PORTS/lib -static -nostdlib -T $XSDK/src/xsdk.ld"
XLIBS="-Wl,--start-group -lstdc++ $XSDK/build/libxsdk.a -lc -lm -lgcc -Wl,--end-group"
export LIBS="$XLIBS"
export PKG_CONFIG_LIBDIR=$PORTS/lib/pkgconfig PKG_CONFIG_PATH=
export SDL_CFLAGS="-I$PORTS/include/SDL -D_GNU_SOURCE=1" SDL_LIBS="-lSDL $XLIBS"
J=-j$JOBS
COMMON="--host=powerpc-none-elf --build=$(gcc -dumpmachine) --prefix=$PORTS --disable-shared --enable-static"
P=$PORTS

fresh() { rm -rf "$B/$1"; cp -r "$SRC/$1" "$B/$1"; cd "$B/$1"; }
run() { echo "  $*" >> "$LOG"; "$@" >> "$LOG" 2>&1 || { echo "FAILED: $*"; tail -40 "$LOG"; exit 1; }; }

build_zlib()   { fresh zlib-1.2.13; CHOST=$T run ./configure --static --prefix=$P; run make $J libz.a; run make install; }
build_bzip2()  { fresh bzip2-1.0.8
                 run make $J libbz2.a CC="$CC" AR="$AR" RANLIB="$RANLIB" CFLAGS="$CFLAGS -D_FILE_OFFSET_BITS=64"
                 cp libbz2.a $P/lib/ && cp bzlib.h $P/include/; }
build_png()    { fresh libpng-1.6.39; run ./configure $COMMON --disable-tools --disable-tests; run make $J libpng16.la
                 run make install-libLTLIBRARIES install-pkgincludeHEADERS install-nodist_pkgincludeHEADERS install-pkgconfigDATA
                 ln -sf libpng16.a $P/lib/libpng.a; ln -sf libpng16/png.h $P/include/png.h
                 ln -sf libpng16/pngconf.h $P/include/pngconf.h; ln -sf libpng16/pnglibconf.h $P/include/pnglibconf.h; }
build_jpeg()   { fresh jpeg-9f; run ./configure $COMMON; run make $J libjpeg.la; run make install-libLTLIBRARIES install-includeHEADERS; cp jconfig.h $P/include/; }
build_freetype() { fresh freetype-2.13.0
                 run ./configure $COMMON --with-zlib=yes --with-bzip2=yes --with-png=yes --without-harfbuzz --without-brotli \
                   ZLIB_CFLAGS="-I$P/include" ZLIB_LIBS="-lz" BZIP2_CFLAGS="-I$P/include" BZIP2_LIBS="-lbz2" \
                   LIBPNG_CFLAGS="-I$P/include/libpng16" LIBPNG_LIBS="-lpng16 -lz"
                 run make $J; run make install; }
build_ogg()    { fresh libogg-1.3.5; run autoreconf -fi; run ./configure $COMMON; run make $J -C src libogg.la
                 run make -C src install-libLTLIBRARIES; run make -C include install; run make install-pkgconfigDATA; }
build_vorbis() { fresh libvorbis-1.3.7; run ./configure $COMMON --disable-oggtest --disable-docs --disable-examples --with-ogg=$P
                 run make $J -C lib libvorbis.la libvorbisfile.la libvorbisenc.la; run make -C lib install-libLTLIBRARIES; run make install-pkgconfigDATA; run make -C include install; }
build_image()  { fresh SDL_image-1.2.12; run ./configure $COMMON --disable-sdltest --disable-png-shared --disable-jpg-shared \
                   --disable-tif --disable-webp LIBPNG_CFLAGS="-I$P/include/libpng16" LIBPNG_LIBS="-lpng16 -lz"
                 run make $J libSDL_image.la; run make install-libLTLIBRARIES install-libSDL_imageincludeHEADERS; }
build_ttf()    { local ftc=$P/bin/freetype-config
                 printf '#!/bin/sh\nfor a; do case $a in --cflags) echo "-I%s/include/freetype2";; --libs) echo "-lfreetype -lpng16 -lz -lbz2";; --version) echo 23.4.17;; esac; done\n' "$P" > $ftc; chmod +x $ftc
                 fresh SDL_ttf-2.0.11; run ./configure $COMMON --disable-sdltest --without-x FREETYPE_CONFIG=$ftc
                 run make $J libSDL_ttf.la; run make install-libLTLIBRARIES install-libSDL_ttfincludeHEADERS; }
build_mixer()  { fresh SDL_mixer-1.2.12
                 LIBS="-lvorbis -logg $XLIBS" run ./configure $COMMON --disable-sdltest \
                   --disable-music-mod --disable-music-midi --disable-music-mp3 --disable-music-flac --disable-music-cmd \
                   --disable-music-ogg-shared --enable-music-ogg --disable-smpegtest
                 grep -q -- '-DOGG_MUSIC' Makefile || die "SDL_mixer: Ogg Vorbis support not detected (see config.log)"
                 mkdir -p build; run make $J build/libSDL_mixer.la; run make install-hdrs install-lib; }

: > "$LOG"
libs=${@:-sdl zlib bzip2 png jpeg freetype ogg vorbis image ttf mixer}
for l in $libs; do say "$l"; "build_$l"; done
say "Libraries ready in $PORTS/lib"
ls "$PORTS"/lib/*.a | xargs -n1 basename | tr '\n' ' '; echo
