#!/usr/bin/env python3
"""İki GBA Zelda ROM'unu (Avrupa sürümleri) tek ROM'da birleştirir.

Kullanım: python3 birlestir.py [--pofi] <alttp.gba|zip> <minish.gba|zip> [çıktı.gba]
--pofi: Minish Cap'e Pofi karakterini ve süzülme/içine çekme/güç alma mekaniklerini ekler.
Bu klasör oyun verisi içermez; ROM'ları kendin sağlarsın.

Yerleşim:  0x08000000 ALttP & Four Swords | 0x086E0000 menü + kayıt kodu
           0x08800000 The Minish Cap (yer değiştirilmiş)
Kayıt:     SRAM 32 KB -> 0x0000 ALttP, 0x2000 Minish Cap
"""
import hashlib, struct, sys, zipfile, zlib
from pathlib import Path

ALTTP_SHA1 = "3bb7f97ada7d60d8d334b271084effd1db853b32"
TMC_SHA1 = "cff199b36ff173fb6faf152653d1bccf87c26fb7"
BASE, PAYLOAD, TMC = 0x08000000, 0x6E0000, 0x800000
POFI = 0xF00000  # Minish Cap içindeki boş alan
HERE = Path(__file__).resolve().parent


def load(path):
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            names = [n for n in z.namelist() if n.lower().endswith(".gba")]
            if len(names) != 1:
                sys.exit(f"{path}: içinde tam olarak bir .gba olmalı")
            return bytearray(z.read(names[0]))
    return bytearray(Path(path).read_bytes())


def hook(rom, off, target):
    """Thumb: ldr r3,[pc] ; bx r3 ; .word target"""
    assert off % 4 == 0
    rom[off:off + 8] = struct.pack("<HHI", 0x4B00, 0x4718, target)


def replace_once(rom, old, new):
    assert len(old) == len(new) and rom.count(old) == 1, old
    i = rom.find(old)
    rom[i:i + len(old)] = new


def add_pofi(tmc):
    code = (HERE / "pofi.bin").read_bytes()
    draw, action, ezlo = struct.unpack_from("<3I", code)
    assert not tmc[POFI:].strip(b"\xff") and len(code) <= len(tmc) - POFI
    tmc[POFI:POFI + len(code)] = code
    hook(tmc, 0x0040E4, draw | 1)    # DrawEntity
    hook(tmc, 0x0700C0, action | 1)  # DoPlayerAction
    hook(tmc, 0x052700, ezlo | 1)    # CanDispEzloMessage


def merge(alttp, tmc, pofi=False):
    payload = (HERE / "payload.bin").read_bytes()
    al_r, al_w, tm_r, tm_w = struct.unpack_from("<4I", payload, 4)

    # Minish Cap'i taşı: tablo, artan sırada adres farkları (uint16) olarak saklı
    raw = zlib.decompress((HERE / "minish_reloc.bin").read_bytes())
    pos = 0
    for (d,) in struct.iter_unpack("<H", raw):
        pos += d
        if d == 0xFFFF:  # uzun atlama, burada pointer yok
            continue
        v, = struct.unpack_from("<I", tmc, pos)
        assert BASE <= v <= BASE + len(tmc), hex(pos)
        struct.pack_into("<I", tmc, pos, v + TMC)

    # Kayıt fonksiyonları -> SRAM
    hook(alttp, 0x13708C, al_r); hook(alttp, 0x13713C, al_w)
    hook(tmc, 0x0B0B48, tm_r); hook(tmc, 0x0B0C0C, tm_w)
    if pofi:
        add_pofi(tmc)
    # Emülatörler kayıt türünü bu metinlerden tanır: tek ve doğru tür kalsın
    replace_once(alttp, b"EEPROM_V122", b"SRAM_V113\0\0")
    replace_once(tmc, b"EEPROM_V124", b"\0" * 11)

    assert not alttp[PAYLOAD:].strip(b"\xff"), "ALttP boş alanı dolu"
    assert len(payload) <= TMC - PAYLOAD
    alttp[PAYLOAD:PAYLOAD + len(payload)] = payload
    # Açılış: ARM "b menü"
    struct.pack_into("<I", alttp, 0, 0xEA000000 | (PAYLOAD - 8) >> 2)
    alttp[0xA0:0xB0] = b"ZELDA 2IN1\0\0ZC2P"
    alttp[0xBD] = -(sum(alttp[0xA0:0xBD]) + 0x19) & 0xFF
    return bytes(alttp + tmc)


def main():
    args = [a for a in sys.argv[1:] if a != "--pofi"]
    pofi = "--pofi" in sys.argv
    if len(args) not in (2, 3):
        sys.exit(__doc__)
    roms = {}
    for p in args[:2]:
        r = load(p)
        roms[hashlib.sha1(r).hexdigest()] = r
    if set(roms) != {ALTTP_SHA1, TMC_SHA1}:
        sys.exit("ROM'lar tanınmadı: ikisi de (Europe) (En,Fr,De,Es,It) sürümü olmalı.")
    out = Path(args[2] if len(args) == 3 else "Zelda_Pofi.gba" if pofi else "Zelda_2in1.gba")
    out.write_bytes(merge(roms[ALTTP_SHA1], roms[TMC_SHA1], pofi))
    print(f"Tamam: {out} ({out.stat().st_size >> 20} MB)")


if __name__ == "__main__":
    main()
