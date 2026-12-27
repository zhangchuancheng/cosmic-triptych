"""Vector lettering for a three-poster series. Each stroke is laid out on a 100-unit square."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import math
GLYPHS={
'回':[
(16,94,6,94,6,6,73,6),(84,6,94,6,94,94,27,94),
(31,31,69,31,69,69,31,69,31,41)],
'声':[
(1,14,99,14),(50,0,50,34),(9,33,91,33),
(3,98,13,81,13,50,89,50,89,74,13,74),(51,50,51,74)],
'文':[
(41,1,55,14),(1,25,99,25),
(23,25,34,51,53,73,73,85,98,95),(78,25,67,50,51,69,27,85,2,95)],
'明':[
(5,89,5,10,39,10,39,83,6,83),(5,46,39,46),
(46,98,56,76,56,5,94,5,94,95,77,95),(55,34,94,34),(55,63,94,63)],
'的':[
(29,2,19,19),(5,96,5,20,42,20,42,91,5,91),(5,55,42,55),
(67,1,60,22,49,39),(61,19,95,19,95,86,87,95,68,95),(58,42,77,66)],
'指':[
(1,24,40,24),(21,1,21,90,15,96,4,96),(1,66,40,49),
(48,1,48,34,54,40,89,40,95,34,95,24),(48,22,93,6),
(49,99,49,56,92,56,92,99),(49,75,92,75),(49,93,92,93)],
'纹':[
(29,1,5,36,28,33),(40,18,6,68,39,59),(0,94,40,82),
(62,1,75,15),(43,24,100,24),(51,25,57,51,69,73,82,86,98,96),(90,25,84,51,72,71,56,86,38,97)],
'时':[
(4,89,4,12,38,12,38,83,4,83),(4,46,38,46),
(45,27,100,27),(84,0,84,89,77,96,59,96),(49,44,66,68)],
'间':[
(10,1,24,13),(6,22,6,99),(35,8,94,8,94,95,77,95),
(30,53,30,30,70,30,70,77,30,77,30,53),(30,53,70,53)],
'尸':[
(2,98,11,82,15,62,15,8,93,8,93,41,15,41)],
'骸':[
(9,31,9,5,39,5,39,31),(23,31,23,18,39,18),
(3,44,3,31,46,31,46,44),(9,98,9,46,39,46,39,95,28,95),
(9,62,39,62),(9,78,39,78),
(66,1,77,13),(49,20,99,20),(71,21,53,47,80,45),
(91,31,75,54,49,72),(95,52,75,76,47,97),(77,75,98,96)]
}
specs=[('回声','ECHO'),('文明的指纹','IMPRINT OF CIVILIZATION'),('时间的尸骸','THE BONES OF TIME')]
def title(idx,w):
    zh,en=specs[idx]
    unit=556
    step=unit*(1.93 if idx==0 else 1.48)
    full=(len(zh)-1)*step+unit
    box=Image.new('L',(round(full+48),unit+48))
    dr=ImageDraw.Draw(box)
    for i,g in enumerate(zh):
        x0=24+i*step
        for chain in GLYPHS[g]:
            pts=[(round(x0+a*unit/100),round(24+b*unit/100)) for a,b in zip(chain[::2],chain[1::2])]
            stroke=round(unit*(.068 if idx==0 else (.053 if g=='骸' else .063)))
            dr.line(pts,255,width=stroke)
            for x,y in pts[1:-1]:
                r=(stroke-1)/2
                dr.ellipse((x-r,y-r,x+r,y+r),255)
    h=round(w*(.044 if idx==0 else .038))
    box=box.crop(box.getbbox())
    box=box.resize((round(h*box.width/box.height*1.055),h),Image.Resampling.LANCZOS)
    # Set the Latin line optically rather than adding tracking after the last letter.
    font=ImageFont.truetype('C:/Windows/Fonts/GOTHICB.TTF',144)
    sub=Image.new('L',(6200,210))
    dr=ImageDraw.Draw(sub)
    x=0
    for c in en:
        dr.text((x,0),c,font=font,fill=255)
        x+=dr.textlength(c,font=font)+(161 if idx==0 else (59 if idx==1 else 82))
    sub=sub.crop(sub.getbbox())
    h2=round(w*(.0106 if idx==0 else .0080))
    sub=sub.resize((round(h2*sub.width/sub.height*1.29),h2),Image.Resampling.LANCZOS)
    width=max(box.width,sub.width)
    top=round(w*.017)
    sheet=Image.new('L',(width,box.height+top+h2))
    sheet.paste(box,((width-box.width)//2,0))
    sheet.paste(sub,((width-sub.width)//2,box.height+top))
    return sheet
if __name__=='__main__':
    m=Image.new('RGB',(1300,780),'#0a111e')
    for i in range(3):
        b=title(i,3100)
        m.paste('#f3ecd9',((1300-b.width)//2,20+260*i,(1300-b.width)//2+b.width,20+260*i+b.height),b)
    m.save(Path(__file__).resolve().parents[1]/'work'/'type.png')
