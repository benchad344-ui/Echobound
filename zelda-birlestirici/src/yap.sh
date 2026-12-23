#!/bin/sh
# payload.bin'i yeniden derler (yalnızca menüyü değiştirirsen gerekir)
set -e
cd "$(dirname "$0")"
python3 menu_gorsel.py
arm-none-eabi-gcc -mcpu=arm7tdmi -mthumb -mthumb-interwork -Os -ffreestanding -fno-tree-loop-distribute-patterns -Wall -Wextra \
  -nostdlib -Wl,--build-id=none -T payload.ld payload.s payload.c -o payload.elf
arm-none-eabi-objcopy -O binary payload.elf ../payload.bin
rm -f payload.elf menu.pal menu.img
