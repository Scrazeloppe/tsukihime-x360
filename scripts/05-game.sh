#!/bin/bash
# Builds the engine as an Xbox 360 .xex.
# Usage: 05-game.sh [release|test]   (default: release)
#   release  what players get: no debug command port, memory monitor or trace lines
#   test     the debug build: also listens on UDP 50361 and logs more
# Output: $OUT/<kind>/default.xex, plus symbols-<kind>.elf for reading crash logs (not for players).
set -e
. "$(dirname "$0")/config.sh"

KIND=${1:-release}
case $KIND in
  release) MK="RELEASE=1"; NAME=tsukihime-release ;;
  test)    MK="";          NAME=tsukihime ;;
  *) die "usage: 05-game.sh [release|test]" ;;
esac
for f in "$XSDK/build/libxsdk.a" "$PORTS/lib/libSDL_mixer.a"; do [ -f "$f" ] || die "missing $f: run the earlier steps"; done

say "Building the $KIND .xex"
cp "$REPO"/src/xsdk_platform.cpp "$REPO"/src/xenon_platform.h "$REPO"/src/smpeg.h "$REPO"/src/Makefile.xsdk "$ONS/"
cd "$ONS"
make -f Makefile.xsdk $MK XSDK="$XSDK" TC="$TC" P="$PORTS" -j"$JOBS" "$NAME.elf" > "$WORK/game-$KIND.log" 2>&1 \
  || { grep -E 'error|undefined reference' "$WORK/game-$KIND.log" | sort -u | head -20; die "build failed (see $WORK/game-$KIND.log)"; }

# The toolchain's C library keeps its source paths (in assert messages), and those name the builder's
# home folder. Swap it for a neutral name of the same length before making the .xex.
python3 - "$HOME/" "$NAME.elf" "$NAME-share.elf" <<'EOF'
import sys
home, src, dst = sys.argv[1].encode(), sys.argv[2], sys.argv[3]
neutral = b"/home/" + b"builder360"[: max(len(home) - 7, 0)].ljust(len(home) - 7, b"x") + b"/"
data = open(src, "rb").read()
if len(neutral) == len(home):
    data = data.replace(home, neutral)
else:
    print("note: home folder path too short to neutralise; leaving it")
open(dst, "wb").write(data)
EOF
python3 "$XSDK/tools/elf2xex.py" --title-id 0x54534B48 --title-name "Tsukihime" "$NAME-share.elf" "$NAME.xex" > /dev/null

mkdir -p "$OUT/$KIND"
cp "$NAME.xex" "$OUT/$KIND/default.xex"
cp "$NAME.elf" "$OUT/$KIND/symbols-$KIND.elf"
if [ "$KIND" = release ]; then
  echo "debug strings left (should be 0): $(strings "$NAME.elf" | grep -c -E 'XTRACE \[|XCMD')"
fi
ls -la "$OUT/$KIND"
echo "Done: $OUT/$KIND/default.xex"
