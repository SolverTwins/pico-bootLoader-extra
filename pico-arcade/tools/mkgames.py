#!/usr/bin/env python3
"""mame/games_<family>.cpp from a list: tools/mkgames.py family program "comment" "Title;FOLDER;set[,set...]" ...
A set brings its clones along (from the GAME lines of mame/*.cpp), except those marked with a minus: "-clone"."""
import re,glob,sys,os
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..')
fam,prog,com=sys.argv[1:4]; G={}
for f in glob.glob('mame/*.cpp'):
    t=re.sub(r'//[^\n]*|/\*.*?\*/','',open(f,errors='replace').read(),flags=re.S); t=re.sub(r'#if 0.*?#endif','',t,flags=re.S)
    for m in re.finditer(r'^\s*GAMEL?\(\s*([^,]+),\s*(\w+)\s*,\s*(\w+)\s*,([^\n]*)',t,re.M): G[m[2]]=(m[3],'NOT_WORKING' in m[4],f)
out=[];D=[];T=[]
for i,a in enumerate(sys.argv[4:]):
    title,fold,sets=a.split(';'); neg=set(x[1:] for x in sets.split(',') if x[0]=='-'); L=[]
    for s in sets.split(','):
        if s[0]=='-': continue
        if s not in G: raise SystemExit('no set '+s)
        L.append(s); L+=[c for c,(p,bad,f) in G.items() if p==s and c not in L and c not in neg and not bad]
    L=list(dict.fromkeys(L)); D+=L; out.append('static const game_driver *const s_%d[] = {%s, nullptr};'%(i,', '.join('&driver_'+x for x in L))); T.append('\t{"%s", "%s", nullptr, s_%d}'%(title,fold,i))
open(f'mame/games_{fam}.cpp','w').write(f'/* {com} */\n#include "emu.h"\n#include "mm_internal.h"\n#define D(n) extern const game_driver driver_##n;\n'+' '.join('D(%s)'%x for x in dict.fromkeys(D))+f'\nconst char *const mm_program = "{prog}";\n'+'\n'.join(out)+'\nconst mm_title_t mm_titles[] = {\n'+',\n'.join(T)+'};\nconst int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));\n')
print(fam,len(T),'games',len(set(D)),'sets')
