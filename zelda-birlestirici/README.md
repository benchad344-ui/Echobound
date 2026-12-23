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

## Pofi modu

    python3 birlestir.py --pofi alttp.zip minish.zip Zelda_Pofi.gba

Minish Cap'te Link yerine özgün karakter Pofi ile oynanır (ALttP değişmez):

| Tuş | İşlev |
|---|---|
| L | zıpla; havada tekrar bas: süzül (en çok 4 kez) |
| SELECT (basılı tut) | öndeki düşmanları içine çek, yut, gücünü al |
| SELECT (kısa bas) | gücü kullan |
| L+SELECT | Ezlo ipucu |

Güçler: kırmızı = alev topu, yeşil = kılıç ışını, sarı = bomba, mavi = 3 atışlık ışın.
Kaynak `pofi/` içinde; `TMC=<derlenmiş zeldaret/tmc> sh pofi/yap.sh` ile yeniden derlenir.
