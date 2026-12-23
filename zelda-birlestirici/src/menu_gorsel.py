"""Menü görselini üretir (özgün çizim): menu.pal, menu.img, menu.png"""
from PIL import Image, ImageDraw, ImageFont
B="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"; R="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
F=lambda p,s:ImageFont.truetype(p,s)
def icon(d,k,x,y):
    if k==0:                                   # kılıç
        d.polygon([(x+16,y+1),(x+20,y+6),(x+20,y+22),(x+12,y+22),(x+12,y+6)],fill=(206,222,240))
        d.polygon([(x+16,y+1),(x+20,y+6),(x+20,y+22),(x+16,y+22)],fill=(140,164,206))
        d.rectangle((x+6,y+22,x+26,y+25),fill=(240,196,72)); d.rectangle((x+14,y+26,x+18,y+33),fill=(120,76,160))
        d.rectangle((x+13,y+33,x+19,y+36),fill=(240,196,72))
    else:                                      # yaprak
        d.polygon([(x+4,y+30),(x+4,y+16),(x+12,y+6),(x+29,y+2),(x+27,y+18),(x+18,y+28)],fill=(96,196,88))
        d.polygon([(x+4,y+30),(x+29,y+2),(x+27,y+18),(x+18,y+28)],fill=(60,150,72))
        d.line((x+1,y+36,x+27,y+5),fill=(214,240,160),width=2)
        for a,b in((10,25),(16,18),(21,12)): d.line((x+a,y+b,x+a+7,y+b+1),fill=(214,240,160))
def page(sel):
    im=Image.new("RGB",(240,160)); d=ImageDraw.Draw(im); d.fontmode="1"
    for y in range(160):
        t=(y//8)/19; d.line((0,y,240,y),fill=(int(14+22*t),int(18+30*t),int(48+44*t)))
    for i in range(40):
        x,y=(i*67+13)%240,(i*41+7)%160; d.point((x,y),fill=(150,160,210))
    d.text((120,13),"OYUN SEÇ",font=F(B,15),fill=(248,216,112),anchor="mm")
    T=[("A Link to the Past","& Four Swords"),("The Minish Cap","")]
    for i,(a,b) in enumerate(T):
        y=27+i*55; on=i==sel
        d.rounded_rectangle((12,y,227,y+48),6,fill=(44,66,128) if on else (24,32,70),outline=(248,208,88) if on else (70,82,130),width=2 if on else 1)
        icon(d,i,22,y+5)
        c=(255,255,255) if on else (146,154,190)
        d.text((64,y+(17 if b else 24)),a,font=F(B,13),fill=c,anchor="lm")
        if b: d.text((64,y+33),b,font=F(B,13),fill=c,anchor="lm")
    d.text((120,146),"YUKARI/AŞAĞI: seç    A: başla",font=F(R,11),fill=(200,208,236),anchor="mm")
    return im
a,b=page(0),page(1); w=Image.new("RGB",(240,320)); w.paste(a,(0,0)); w.paste(b,(0,160)); w.save("menu.png")
q=w.quantize(256,dither=Image.Dither.NONE); pal=(q.getpalette() or [])+[0]*768
open("menu.pal","wb").write(b"".join(((pal[i*3]>>3)|(pal[i*3+1]>>3)<<5|(pal[i*3+2]>>3)<<10).to_bytes(2,"little") for i in range(256)))
open("menu.img","wb").write(q.tobytes())
