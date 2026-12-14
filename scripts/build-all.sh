#!/bin/bash
# Runs every step: fetch and patch the sources, build the toolchain, xsdk, the libraries, the release
# .xex and the player kit. Everything goes under $WORK (default ~/ons360).
set -e
D="$(dirname "$0")"
bash "$D/01-fetch.sh"
bash "$D/02-toolchain.sh"
bash "$D/03-xsdk.sh"
bash "$D/04-libs.sh"
bash "$D/05-game.sh" release
bash "$D/06-kit.sh"
