#!/bin/bash
# Clones ONScripter-EN, xsdk and libSDLXenon at the pinned commits into $WORK, applies this port's
# patches and copies its new files into the engine. Safe to re-run: it starts each tree fresh.
set -e
. "$(dirname "$0")/config.sh"

say "Checking tools"
missing=""
for t in git gcc g++ make bison flex makeinfo curl xz patch python3 cmake autoreconf pkg-config; do
  command -v $t >/dev/null || missing="$missing $t"
done
[ -z "$missing" ] || die "missing tools:$missing (see BUILDING.md for the apt-get line)"

mkdir -p "$WORK"
fetch() {  # fetch <dir> <url> <commit>
  local dir=$1 url=$2 commit=$3
  if [ -d "$dir/.git" ]; then
    git -C "$dir" fetch -q origin
  else
    git clone -q "$url" "$dir"
  fi
  git -C "$dir" reset -q --hard
  git -C "$dir" clean -q -fdx
  git -C "$dir" checkout -q "$commit"
  echo "$(basename "$dir") at $(git -C "$dir" log --oneline -1)"
}

say "Fetching sources into $WORK"
fetch "$ONS"  "$ONS_URL"  "$ONS_COMMIT"
fetch "$XSDK" "$XSDK_URL" "$XSDK_COMMIT"
fetch "$SDLX" "$SDLX_URL" "$SDLX_COMMIT"

say "Applying patches"
git -C "$ONS"  apply --whitespace=nowarn "$REPO/patches/onscripter-en.patch" && echo "onscripter-en.patch applied"
git -C "$XSDK" apply --whitespace=nowarn "$REPO/patches/xsdk.patch"          && echo "xsdk.patch applied"
cp "$REPO"/src/xsdk_platform.cpp "$REPO"/src/xenon_platform.h "$REPO"/src/smpeg.h "$REPO"/src/Makefile.xsdk "$ONS/"
echo "port sources copied into $ONS"
