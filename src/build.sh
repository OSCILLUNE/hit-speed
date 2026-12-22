#!/bin/sh
set -eu
cd "$(dirname "$0")"
CLANG=${CLANG:-/opt/homebrew/opt/llvm/bin/clang}
OBJCOPY=${OBJCOPY:-/opt/homebrew/opt/llvm/bin/llvm-objcopy}
LLD=${LLD:-/opt/homebrew/opt/lld@22/bin/ld.lld}
PYTHON=${PYTHON:-python3}
mkdir -p build
O='--target=mipsel-none-elf -mips1 -mabi=32 -mno-abicalls -mno-check-zero-division -fno-pic -G0 -msoft-float -ffreestanding -fno-builtin -fno-stack-protector'
"$CLANG" $O -O2 -Wall -g0 -c game.c -o build/game.o
if [ "${1:-}" = stub ]; then
 "$CLANG" $O -O2 -c music_stub.c -o build/music.o
 set -- build/music.o
else
 "$CLANG" $O -O2 -c music.c -o build/music.o
 "$CLANG" $O -c music_assets.S -o build/music_assets.o
 set -- build/music.o build/music_assets.o
fi
"$CLANG" $O -c splash_assets.S -o build/splash_assets.o
"$LLD" -m elf32ltsmip -T layout.ld -o build/game.elf build/game.o build/splash_assets.o "$@"
"$OBJCOPY" -O binary build/game.elf build/game.raw
"$PYTHON" disc.py
