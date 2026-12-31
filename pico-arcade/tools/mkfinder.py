#!/usr/bin/env python3
"""mkfinder.py OUTDIR : BUSCADOR/games.txt and pics.bin for the finder, from tools/programs.txt, tools/others.txt
(the games of the other programs of the card) and the pictures in ART (carousel arrays, a file each, 555)"""
import sys,os,re,struct; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import programs
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..'); out=sys.argv[1]; ART=os.environ.get('ART','art/pool/'); os.makedirs(out,exist_ok=True)
K={}
for l in open('tools/kinds.txt'):
    if l[0]!='#' and ' : ' in l:
        k,v=l.split(' : ',1)
        for f in v.split(): K.setdefault(f,k)
# MAME's own kinds, when its catlist.ini is at hand
CAT=os.environ.get('CATLIST','catlist.ini'); C={}
if os.path.exists(CAT):
    c=''
    for l in open(CAT,errors='replace'):
        l=l.strip()
        if l[:1]=='[': c=l[1:-1].replace('Arcade: ','')
        elif l and l[0]!=';': C.setdefault(l,c)
def cat(s):
    c=C.get(s)
    if not c: return None
    a,_,b=c.partition(' / ')
    if a=='Shooter': return "Naves/Shoot'em up" if re.match('Fly|Field|Gallery|Command|Outer|Missile|Vert|Horiz',b) else 'Accion/Action'
    if a=='Platform': return 'Accion/Action' if 'Shooter' in b or 'Fighter' in b else 'Plataformas/Platform'
    if a=='Fighter': return 'Lucha/Fighting'
    if a=='Tabletop' or a=='Board Game' or a.startswith('Casino'): return 'Mesa y mahjong/Tabletop'
    return {'Sports':'Deportes/Sports','Driving':'Carreras/Driving','Puzzle':'Puzle/Puzzle','Quiz':'Preguntas/Quiz','Ball & Paddle':'Puzle/Puzzle','Maze':'Laberinto/Maze','Climbing':'Plataformas/Platform'}.get(a)
META={}
for l in open('tools/meta.txt'): f,y,m=l.rstrip('\n').split('|'); META[f]=(y,m)
G=[]; no=[]; diff=[]
for p in programs.read():
    for f,t,s in p['games']: G.append((t,'/roms/arcade/'+f,'extra_%s_PSRAM.uf2'%p['file'],f,'','',[f.lower()]+s))
for l in open('tools/others.txt'):
    if l[0]=='#' or not l.strip(): continue
    t,d,u,last,n,a=[x.strip() for x in l.rstrip('\n').split('|')]; G.append((t,d,u,d.split('/')[-1] if '/neogeo/' not in d else 'neogeo/'+d.split('/')[-1],last,n,a.split()))
def key(t):
    t=re.sub(r'^(the|a) ','',t.lower()); return (not t[0].isalpha() and '0' or '1')+re.sub(r'[^a-z0-9]','',t)
G.sort(key=lambda g:(key(g[0]),g[2]))
def short(m):
    m=re.sub(r'\s*\([^)]*\)','',m).split(' / ')[0]; m=re.sub(r'\b(Corporation|Corp\.?|Co\.?,? Ltd\.?|Ltd\.?|Inc\.?|Co\.|of America|USA|Japan|America|Games|Kaihatsu|Denshi|Electronics|Kikaku)\b','',m).strip(' ,.?'); m=re.sub(r'\s+',' ',m)
    return {'Bally Midway':'Midway','Vid Kidz':'Williams','A.I':'Atlus','bootleg':'Sega','TAD':'TAD','Tehkan':'Tecmo','Mylstar':'Gottlieb','Taito Europe':'Taito','Wood Place':'Woodplace','Alpha Co':'Alpha Denshi','Jordan I.S':'Seta','Coreland':'Sega','Techstar':'Toaplan','Hanafram':'Toaplan','Comad':'Toaplan','Duintronic':'Irem','Tamtex':'Irem','Crux':'Kyugo','Able':'Tecmo','Orca':'Kyugo'}.get(m,m) or '?'
T=open(out+'/games.txt','w'); P=open(out+'/pics.bin','wb')
for t,d,u,f,last,n,art in G:
    y,m=META.get(f,('?','?')); k=K.get(f); q=next((q for q in map(cat,art) if q),None)
    if q and k and q!=k and k!='Laserdisc/Laserdisc': diff.append('%s %s>%s'%(f,k.split('/')[1],q.split('/')[1]))
    if q and k!='Laserdisc/Laserdisc': k=q
    if not k: no.append(f); k='Varios/Other'
    T.write('|'.join((t.replace('|','/'),d,u,short(m),y,k,last,n))+'\n')
    pic=[0]*(128*96); a=next((x for x in art if os.path.exists(ART+x+'_555')),None)
    if a:
        v=[int(x,16) for x in re.findall(r'0x[0-9a-f]+',open(ART+a+'_555').read().split('{',1)[1])]; w,h=v[0],v[1]; v=v[2:]
        for yy in range(min(h,96)):
            for x in range(min(w,128)): pic[yy*128+x+(128-w)//2]=v[yy*w+x]
    else: print('no picture:',f)
    P.write(struct.pack('<%dH'%(128*96),*pic))
print(', '.join(diff)); print(len(G),'games; without kind:',' '.join(no))
