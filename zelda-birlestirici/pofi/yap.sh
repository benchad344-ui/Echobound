#!/bin/sh
# ../pofi.bin'i yeniden derler. Kullanım: TMC=<derlenmiş zeldaret/tmc klasörü> sh yap.sh
set -e
cd "$(dirname "$0")"
python3 pofi_gorsel.py
# Oyun sembolleri: ROM adresleri birleşik ROM'daki yere (+0x800000) kaydırılır
arm-none-eabi-nm "$TMC/tmc_eu.elf" | awk '$2 ~ /[TtBbDdRr]/ && $3 ~ /^[A-Za-z_][A-Za-z0-9_]*$/ {print $1,$2,$3}' > sym.txt
python3 - <<'P' > sym.ld
import re
want=set(re.findall(r'[A-Za-z_]\w+',open('pofi.c').read()+open('pofi.s').read()))|{'DoPlayerAction'}
for l in open('sym.txt'):
    a,t,n=l.split(); a=int(a,16)
    if n in want:
        if 0x08000000<=a<0x09000000: a+=0x800000+(t in 'Tt' and not n.startswith('g'))
        print(f'{n} = {a:#x};')
        if n=='DoPlayerAction': print(f'orig_DoPlayerAction = {(a&~1)+0x14:#x};')
P
cat > pofi.ld <<'L'
INCLUDE sym.ld
SECTIONS { . = 0x09700000; .all : { *(.head) *(.text*) *(.rodata*) *(.data*) } /DISCARD/ : { *(.comment) *(.ARM*) *(.note*) } .bss : { *(.bss*) } ASSERT(SIZEOF(.bss)==0,"bss") }
L
arm-none-eabi-gcc -mcpu=arm7tdmi -mthumb -mthumb-interwork -mlong-calls -Os -ffreestanding -fno-tree-loop-distribute-patterns -fno-strict-aliasing -Wall -Wno-multichar \
  -DEU -DENGLISH -DREVISION=0 -I "$TMC/include" -nostdlib -Wl,--build-id=none -T pofi.ld pofi.s pofi.c -lgcc -o pofi.elf
arm-none-eabi-objcopy -O binary pofi.elf ../pofi.bin
rm -f sym.txt sym.ld pofi.ld pofi.img
