# Logos of the game menu (224x96) from marquee pictures: logos.py <marquee dir> <galagino/data dir>
import sys,os
from PIL import Image,ImageDraw,ImageFont,ImageFilter
src,dst=sys.argv[1:3]
M={'gberet':'gberetb','hyperspt':'hyperspt','jailbrek':'jailbrek','pingpong':'pingpong','mikie':'mikie','roadf':'roadf','shaolins':'shaolins','trackfld':'trackfld','yiear':'yiear','mrgoemon':None,'sbasketb':None,'tp84':None}
T={'mrgoemon':('MR. GOEMON',(255,170,40)),'sbasketb':('SUPER\nBASKETBALL',(255,140,40)),'tp84':("TIME PILOT '84",(80,200,255))}
F='/usr/share/fonts/truetype/liberation/LiberationSans-BoldItalic.ttf'
def text(t,c):
    im=Image.new('RGB',(224,96)); d=ImageDraw.Draw(im); sz=60
    while True:
        f=ImageFont.truetype(F,sz); b=d.multiline_textbbox((0,0),t,font=f,align='center',spacing=2,stroke_width=2)
        if b[2]-b[0]<=212 and b[3]-b[1]<=84: break
        sz-=1
    d.multiline_text(((224-b[2]-b[0])//2,(96-b[3]-b[1])//2),t,font=f,fill=c,align='center',spacing=2,stroke_width=2,stroke_fill=(255,255,255)); return im
def logo(g):
    p=os.path.join(src,(M[g] or '-')+'-marquee.png')
    if not os.path.exists(p): return text(*T[g])
    a=Image.open(p).convert('RGBA'); a=a.crop(a.getchannel('A').point(lambda v:255*(v>40)).getbbox())
    k=min(216/a.width,88/a.height); a=a.resize((max(1,int(a.width*k)),max(1,int(a.height*k))),Image.LANCZOS)
    im=Image.new('RGB',(224,96)); x,y=(224-a.width)//2,(96-a.height)//2
    if g=='pingpong': # black letters on a black ground: a light edge
        al=Image.new('L',(224,96)); al.paste(a.getchannel('A'),(x,y)); al=al.filter(ImageFilter.MaxFilter(3)); im.paste((225,225,225),(0,0),al)
    im.paste(a,(x,y),a); return im
def write(g,im):
    im=im.quantize(48,dither=Image.Dither.NONE).convert('RGB')
    px=[((r>>3)<<11)|((q>>2)<<5)|(b>>3) for r,q,b in im.getdata()]; px=[((p&255)<<8)|(p>>8) for p in px]
    mk=1
    while mk in px: mk+=1
    out=[mk]; i=0
    while i<len(px):
        j=i
        while j<len(px) and px[j]==px[i]: j+=1
        out+=[mk,j-i-1,px[i]] if j-i>3 else [px[i]]*(j-i); i=j
    s='/* made by tools/mkkonamilogos.py */\nconst unsigned short %s_logo[] = {\n'%g+',\n'.join(', '.join(map(str,out[k:k+16])) for k in range(0,len(out),16))+'\n};\n'
    open(os.path.join(dst,g+'_logo.h'),'w').write(s); return len(out)
sh=Image.new('RGB',(224*4,96*3))
for i,g in enumerate(M):
    im=logo(g); n=write(g,im); print(g,n,end='  '); sh.paste(im.quantize(48,dither=0).convert('RGB'),(i%4*224,i//4*96))
sh.save('logos.png')
