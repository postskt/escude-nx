#!/usr/bin/env bash
set -eu
export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
export DEVKITA64="${DEVKITA64:-$DEVKITPRO/devkitA64}"
export PATH="$DEVKITPRO/tools/bin:$DEVKITA64/bin:$PATH"
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
cp -r source "$d/"
sed 's/^LIBS[[:space:]]*:= -lnx/LIBS := -lturbojpeg -lpng -lz -lvorbisfile -lvorbis -logg -lm -lnx/' "$DEVKITPRO/examples/switch/templates/application/Makefile" > "$d/Makefile"
case "${1:-fd}" in
 fd) sed -i '1i#define FD_TEST 1\n#define FD_FULL 1\n#define FD_CN 1' "$d/source/main.c";;
 base) ;;
 *) echo 'Usage: bash build.sh [fd|base]' >&2; exit 2;;
esac
(cd "$d" && make TARGET=escnx)
cp "$d/escnx.nro" "escnx-${1:-fd}.nro"
