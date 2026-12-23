# Zelda 2'si 1 arada birleştirici

*A Link to the Past & Four Swords* ile *The Minish Cap* (ikisi de Avrupa, En/Fr/De/Es/It)
ROM'larını açılış menülü tek bir GBA ROM'unda (24 MB) birleştirir.
**Bu klasörde oyun verisi yoktur**; ROM'ları kendin sağlarsın.

    python3 birlestir.py alttp.zip minish.zip Zelda_2in1.gba

- Menü: yukarı/aşağı seçer, A veya START başlatır.
- Oyun içinde A+B+START+SELECT menüye döner.
- Kayıt türü SRAM 32 KB: `0x0000` ALttP, `0x2000` Minish Cap.

`minish_reloc.bin`, Minish Cap'teki pointer adreslerinin listesidir (zeldaret/tmc
derlemesi iki farklı adrese bağlanarak çıkarıldı). `payload.bin` menü ve kayıt kodudur;
kaynağı `src/` içinde, yeniden derlemek için `src/yap.sh`.
