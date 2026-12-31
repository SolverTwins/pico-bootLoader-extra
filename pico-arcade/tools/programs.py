#!/usr/bin/env python3
"""programs.py [family...] : from tools/programs.txt, mame/games_<family>.cpp, fam_<family>.sh (the build
for the PC) and games.cmake. The sources that each program needs are found with nm in the objects of the PC
build (obj/): the files that define its drivers, and all that these refer to."""
import re,glob,os,subprocess,sys
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..')
# always there: z80 m6809 hd63701 m6502 mcs51 i8048 vlm5030 oki6295 ym2203 ym2151 ym_ssg k007232 upd7759
CPU=[(r'm68000_device|m68010_device',['core/m68k/m68kcpu.c','core/m68k/m68kops.c']),(r'h6280_device',['core/h6280.c']),(r'(v30|i8088)_device',['core/v30.cpp']),
 (r'(m680[028]|nsc8105)_cpu_device',['core/m6800.cpp']),(r'm68705\w+_device|m6805\w+_device',['core/m6805.cpp']),(r'upi41_cpu_device',['core/upi41.cpp'])]
# the sound chips whose code can be left out (mm/synth.cpp): the device's class, the kind there (mm/synth.h)
SYN=dict(ym2610_device='OPNB',ym2610b_device='OPNB',x1_010_device='X1',nes_apu_device='NES',tms5220_device='TMS5220',votrax_part_device='VOTRAX',pokey_device='POKEY',k053260_device='K053260',k007232_device='K007232',msm5232_device='5232',namco_cus30_device='CUS30',namco_63701x_device='63701X',vlm5030_device='VLM',upd7759_device='UPD',analog_drums_device='DRUMS',ym2151_device='OPM',ym3526_device='OPL',ym3812_device='OPL',y8950_device='OPL',ym2413_device='OPL',okim6295_device='OKI',k051649_device='SCC',namco_15xx_device='WSG')
def read():
    P=[]
    for l in open('tools/programs.txt'):
        l=l.strip()
        if not l or l[0]=='#': continue
        m=re.match(r'\[(\w+)\] (.*)',l)
        if m: f=[x.strip() for x in m[2].split('|')]; P.append(dict(id=m[1],file=f[0],project=f[1],save=f[2],arena=int(f[3]),defs=f[4],comment=f[5],games=[])); continue
        a,b,c=[x.strip() for x in l.split(' ; ')]; P[-1]['games'].append((a,b,c.split()))
    return P
def main():
    P=read(); own={}; need={}; cre={}
    for s in glob.glob('mame/*.cpp'):
        n=s[5:-4]; o='obj/mame_%s.cpp.o'%n
        if n.startswith('games_') or not os.path.exists(o): continue
        need[n]=set()
        for l in subprocess.run(['nm','-C',o],capture_output=True,text=True).stdout.splitlines():
            m=re.match(r'(?:[0-9a-f]+)? *([A-Za-z]) (.*)',l)
            if m[1] in 'UV': need[n].add(m[2])
            elif m[1] in 'TDBR': own.setdefault(m[2],n)
    cm=open('games.cmake').read(); head='set(GAME_CORE)\nset(GAME_DEFS)\nset(ARENA_KB 78)\n'; tail=cm[cm.index('else()\n    message(FATAL'):]; out=''
    for p in P:
        todo=[own['driver_'+s] for g in p['games'] for s in g[2]]; first=list(dict.fromkeys(todo)); src=list(first); core=[]; syn=set()
        i=0
        while i<len(src):
            syn|=set(re.findall(r'\bSYN_(\w+)',open('mame/%s.cpp'%src[i],errors='replace').read()))
            for u in sorted(need[src[i]],key=str):
                if u in own and own[u] not in src: src.append(own[u])
                for m in re.findall(r'\w+_device',u): syn.add(SYN.get(m))
                for r,L in CPU:
                    if re.match(r,u): core+=[c for c in L if c not in core]
            i+=1
        kinds=re.search(r'enum \{ (SYN_NONE.*?)\}',open('mm/synth.h').read(),re.S)[1]; kinds=[x.split('=')[0].strip() for x in kinds.split(',')]; without=sum(1<<kinds.index('SYN_'+k) for k in set(SYN.values()) if k not in syn)
        D=list(dict.fromkeys(s for g in p['games'] for s in g[2]))
        t='/* %s. Made by tools/programs.py from tools/programs.txt */\n#include "emu.h"\n#include "mm_internal.h"\n#define D(n) extern const game_driver driver_##n;\n%s\nconst char *const mm_program = "%s";\n'%(p['comment'],' '.join('D(%s)'%s for s in D),p['project'])
        t+='\n'.join('static const game_driver *const s_%d[] = {%s, nullptr};'%(i,', '.join('&driver_'+s for s in g[2])) for i,g in enumerate(p['games']))
        t+='\nconst mm_title_t mm_titles[] = {\n'+',\n'.join('\t{"%s", "%s", nullptr, s_%d}'%(g[1],g[0],i) for i,g in enumerate(p['games']))+'};\nconst int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));\n'
        f='mame/games_%s.cpp'%p['id']
        if not os.path.exists(f) or open(f).read()!=t: open(f,'w').write(t)
        open('fam_%s.sh'%p['id'],'w').write('cd "$(dirname "$0")"; ./hb.sh %s mame/games_%s.cpp %s 2>&1 | cut -c1-230\n'%(p['id'],p['id'],' '.join('mame/%s.cpp'%s for s in src)))
        out+='%sif(GAMES STREQUAL "%s")\n    set(projectname %s)\n    set(savename %s)\n    set(ARENA_KB %d)\n    set(GAME_SRC %s)\n'%('else' if out else '',p['id'],p['project'],p['save'],p['arena'],' '.join(s+'.cpp' for s in src))
        if core: out+='    set(GAME_CORE %s)\n'%' '.join(core)
        out+='    set(GAME_DEFS %s)\n'%(p['defs']+' MM_WITHOUT=0x%x'%without).strip()
        print(p['id'],len(p['games']),'games',len(src),'sources',' '.join(c.split('/')[-1] for c in core),'|',' '.join(sorted(k for k in syn if k)))
    out+='elseif(GAMES STREQUAL "buscador") # the finder: finder.inc\n    set(projectname picoBuscador)\n    set(savename BUSCADOR)\n    set(ARENA_KB 8)\n    set(GAME_SRC)\n    set(GAME_DEFS MM_FINDER=1)\n'
    open('games.cmake','w').write(head+out+tail)
if __name__=='__main__': main()
