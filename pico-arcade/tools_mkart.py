"""art/<games>/carousel_art.*: from the pictures in the user's own collection; a plain card where there is none."""
import sys,os,subprocess
from PIL import Image,ImageDraw,ImageFont
S='snaps/' # a folder of MAME's snapshots
F={'capcom':['gng','commando v','gunsmoke v','blktiger','trojan','lwings v','sectionz','sidearms','srumbler v :The Speed Rumbler','sonson','vulgus v','exedexes v'],
'konami':['jackal v','ironhors','finalizr v','ddribble','junofrst v','megazone v :Mega Zone','scotrsht v :Scooter Shooter'],
'dataeast':['baddudes','hippodrm','secretag','midres','hbarrel v :Heavy Barrel','bouldash :Boulder Dash'],
'namco':['rthunder','genpeitd :Genpei ToumaDen','hopmappy :Hopping Mappy','pacland :Pac-Land','skykid :Sky Kid','skykiddx','baraduke :Baraduke','metrocrs','drgnbstr :Dragon Buster','roishtar :The Return of Ishtar','wndrmomo :Wonder Momo'],
'sega':['wboy','wbmlb','flicky :Flicky','pitfallu','seganinj :Sega Ninja','myhero :My Hero','teddybb','upndown v :Up\'n Down','choplift :Choplifter','mrviking v :Mister Viking','regulus v :Regulus','spatter :Spatter','4dwarrio :4-D Warriors','hvymetal :Heavy Metal'],
'irem':['kungfum','ldrun','ldrun2 :Lode Runner II','ldrun3 :Lode Runner III','ldrun4 :Lode Runner IV','spelunkr','spelunk2 :Spelunker II','kidniki :Kid Niki','lotlot :Lot Lot'],
'tecmo':['rygar','silkworm','gemini v']}
g=sys.argv[1]; d='art/'+g; os.makedirs(d,exist_ok=True); t=os.environ.get('PPM','ppm'); os.makedirs(t,exist_ok=True); spec=[]
def card(title,v):
    w,h=(216,288) if v else (384,288); im=Image.new('RGB',(w,h),(8,8,40)); q=ImageDraw.Draw(im)
    for y in range(h): q.line((0,y,w,y),fill=(10+60*y//h,10,60+90*y//h))
    f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',40); L=[]; 
    for x in title.split():
        if L and q.textlength(L[-1]+' '+x,font=f)<w-20: L[-1]+=' '+x
        else: L.append(x)
    y=h//2-24*len(L)
    for l in L: q.text(((w-q.textlength(l,font=f))/2,y),l,font=f,fill=(255,220,60),stroke_width=2,stroke_fill=(120,0,0)); y+=48
    return im
for e in F[g]:
    a,_,title=e.partition(' :'); a=a.split(); v='v' in a[1:]; n=a[0]
    p=S+n+'.jpg'
    if os.path.exists(p):
        im=Image.open(p).convert('RGB'); b=im.convert('L').point(lambda x:255 if x>40 else 0).getbbox()
        if v and im.width>im.height: im=im.crop((max(0,b[0]),0,min(im.width,b[2]),im.height)); b=im.convert('L').point(lambda x:255 if x>40 else 0).getbbox(); im=im.crop((0,b[1],im.width,b[3]))
    else: im=card(title,v); print(n,'card')
    im.putpixel((0,0),(1,1,1)); im.save(f'{t}/{n}.ppm'); spec.append(f'{n} {n}.ppm 0 0 {im.width} {im.height}'+(' vertical' if v else ''))
open(d+'/carousel.txt','w').write('\n'.join(spec)+'\n'); subprocess.check_call(['python3','pico_shared/tools/mkcarousel.py',d+'/carousel.txt',t,d],stdout=subprocess.DEVNULL)
