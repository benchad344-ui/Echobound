"""Pofi - özgün karakter. 32x32, 4bpp kareler üretir: pofi.img, pofi.png
Renk indeksleri oyunun 0/1/2/4 numaralı nesne paletlerine göre:
1-5 gövde (koyu->açık), 8-9 atkı, 14 beyaz, 15 siyah."""
from PIL import Image, ImageDraw
OUT,DK,MD,LT,HI,SC1,SC2,WH,BK=15,2,3,4,5,8,9,14,15
def frame(dir="down",pose="walk0"):
    im=Image.new("P",(32,32),0); d=ImageDraw.Draw(im)
    if pose=="mini":
        d.ellipse((12,17,19,24),fill=MD); d.ellipse((13,18,17,21),fill=LT)
        d.line((13,17,11,13),fill=MD); d.line((18,17,20,13),fill=MD); im.putpixel((14,20),BK); im.putpixel((17,20),BK)
        d.line((13,23,18,23),fill=SC2); return outline(im)
    puff=pose=="puff"; s=1 if pose=="walk1" else 0; y0=-3 if puff else 0; w=3 if puff else 0
    side=dir=="side"
    # kulaklar: uzun, geriye savrulan
    t=2 if puff else (1 if s else 0)
    if side:
        d.polygon([(16,11+y0),(24,2+y0+t),(28,3+y0+t),(21,14+y0)],fill=DK); d.polygon([(12,11+y0),(18,1+y0+t),(22,1+y0+t),(17,13+y0)],fill=MD)
        d.line((16,9+y0,20,3+y0+t),fill=HI)
    else:
        for a in(-1,1):
            X=lambda v:int(15.5+a*v+0.5*a)
            d.polygon([(X(2),11+y0),(X(8),2+y0+t),(X(11),4+y0+t),(X(7),14+y0)],fill=MD)
            if dir=="down": d.line((X(5),10+y0,X(8),5+y0+t),fill=HI)
    # ayaklar
    if puff: feet=[(11,25),(17,25)]
    else: feet=[(10,27-s),(17,26+s)] if not side else [(9+2*s,27),(17-2*s,27)]
    for x,y in feet: d.rectangle((x,y,x+4,y+2),fill=DK)
    # kuyruk: kıvrık rüzgâr
    if side: d.arc((20,17+y0,30,26+y0),200,90,fill=LT,width=2)
    if dir=="up": d.arc((12,17+y0,21,25+y0),0,300,fill=HI,width=2)
    # damla gövde
    d.polygon([(15-w//2,8+y0),(16+w//2,8+y0),(23+w,18+y0),(8-w,18+y0)],fill=MD)
    d.ellipse((8-w,12+y0,23+w,27+y0),fill=MD); d.chord((8-w,12+y0,23+w,27+y0),20,160,fill=DK)
    d.ellipse((10-w,10+y0,19,20+y0),fill=LT if dir!="up" else MD)
    if puff and dir!="up": d.ellipse((8-w,13+y0,14,20+y0),fill=HI)
    if dir=="up": d.arc((12,17+y0,21,25+y0),0,300,fill=HI,width=1)
    # tepe kıvrımı
    d.line((15,8+y0,14,5+y0),fill=LT,width=2); im.putpixel((12,5+y0),LT); im.putpixel((12,6+y0),LT)
    # yüz
    ey=15+y0
    if dir=="down":
        if pose=="sleep":
            for x in(11,18): d.line((x,ey+2,x+2,ey+2),fill=BK)
        else:
            for x in(11,18):
                d.rectangle((x,ey-1,x+1,ey+2),fill=BK); im.putpixel((x,ey-1),WH)
        if pose=="inhale": d.ellipse((12,ey+3,19,ey+8),fill=BK); d.arc((12,ey+3,19,ey+8),0,360,fill=HI)
        elif pose=="happy": d.chord((13,ey+1,18,ey+6),0,180,fill=BK)
        elif pose!="sleep": d.line((14,ey+4,17,ey+4),fill=BK)
    elif side:
        d.rectangle((10-w//2,ey-1,11-w//2,ey+2),fill=BK); im.putpixel((10-w//2,ey-1),WH)
        if pose=="inhale": d.ellipse((5,ey,11,ey+8),fill=BK); d.arc((5,ey,11,ey+8),0,360,fill=HI); d.rectangle((12,ey-2,13,ey),fill=BK)
        else: d.line((8,ey+4,10,ey+4),fill=BK)
    # atkı
    if pose!="inhale" or dir=="up":
        sy=21+y0; d.line((10-w,sy,21+w,sy),fill=SC2,width=2); d.line((11-w,sy+1,20+w,sy+1),fill=SC1)
        if side: d.polygon([(20,sy),(27,sy-2+2*s),(26,sy+2+2*s),(20,sy+2)],fill=SC2)
        elif dir=="down": d.rectangle((18,sy,20,sy+4),fill=SC2)
    if pose=="happy":
        d.rectangle((5,9,7,15),fill=MD); d.rectangle((24,9,26,15),fill=MD)
    return outline(im)
def outline(im):
    o=im.copy(); p=im.load(); q=o.load()
    for y in range(32):
        for x in range(32):
            if p[x,y]==0 and any(0<=x+a<32 and 0<=y+b<32 and p[x+a,y+b] for a,b in((1,0),(-1,0),(0,1),(0,-1))): q[x,y]=1
    return o
F=[(d,p) for d in("down","side","up") for p in("walk0","walk1","puff","inhale")]+[("down","happy"),("down","sleep"),("down","mini")]
if __name__=="__main__":
    fs=[frame(*f) for f in F]; b=bytearray()
    for im in fs:
        p=im.load()
        for t in range(16):
            for y in range(8):
                for x in range(0,8,2):
                    X,Y=t%4*8+x,t//4*8+y; b.append(p[X,Y]|p[X+1,Y]<<4)
    open("pofi.img","wb").write(b)
    pals=["40b088 183090 2068c8 28a0f0 48d0f8 a8e8f8 684828 a86020 e09028 f8d020 506068 708890 a0b0c0 d0d8e8 f8f8f8 000000","40b088 701810 a02818 d04020 f85010 f8b848 f88810 f8b828 f8e038 f8f860 706060 988888 c0b0b0 e8d8d8 f8f8f8 000000"]
    sh=Image.new("RGB",(15*34,68))
    for r,P in enumerate(pals):
        for i,im in enumerate(fs):
            c=im.copy(); c.putpalette(bytes.fromhex(P.replace(" ",""))+bytes(720)); sh.paste(c.convert("RGB"),(i*34,r*34))
    sh.resize((sh.width*3,sh.height*3),0).save("pofi.png")
