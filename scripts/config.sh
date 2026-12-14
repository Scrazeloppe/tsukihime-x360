# Shared settings for the build scripts. Source it; don't run it.
# Everything is built under $WORK (default ~/ons360). Override any of these in the environment.

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="${WORK:-$HOME/ons360}"

# Upstream sources, pinned to the commits this port was made and tested with
ONS_URL=https://github.com/Galladite27/ONScripter-EN.git
ONS_COMMIT=3854ae86c19337991722059d2bed07cbcc847f6f
XSDK_URL=https://github.com/xenosworks/xsdk.git
XSDK_COMMIT=9e6de98f6b5d737bce0fecd2864edae94bdd2637
SDLX_URL=https://github.com/LibXenonProject/libSDLXenon.git
SDLX_COMMIT=61c35d33e9982b916493f21376b8553ab4f1fc82

ONS="$WORK/onscripter-en"          # engine source (patched)
XSDK="$WORK/xsdk"                  # xsdk source (patched)
SDLX="$WORK/libSDLXenon"           # SDL 1.2 source (portable parts used)
XSDK_GCC="${XSDK_GCC:-$WORK/xsdk-gcc}"   # cross toolchain (set XSDK_GCC to reuse one you built before)
PORTS="$WORK/ports"                # cross-built libraries and headers
OUT="$WORK/out"                    # finished .xex files

TC="$XSDK_GCC/bin/powerpc-xsdk-elf-"
JOBS="${JOBS:-$(nproc)}"

say() { printf '\n== %s\n' "$*"; }
die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }
