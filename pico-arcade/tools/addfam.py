"""addfam.py family program SAVENAME arena_kb "core files" : its entry in games.cmake, from fam_<family>.sh"""
import sys,re
fam,prog,save,kb,core=sys.argv[1:6]; defs=sys.argv[6] if len(sys.argv)>6 else ''; s=open('games.cmake').read()
src=re.search(r'mame/\{([^}]*)\}',open('fam_%s.sh'%fam).read()).group(1).split(',')
e='elseif(GAMES STREQUAL "%s")\n    set(projectname %s)\n    set(savename %s)\n    set(ARENA_KB %s)\n    set(GAME_SRC %s)\n%s'%(fam,prog,save,kb,' '.join(x+'.cpp' for x in src),('    set(GAME_CORE %s)\n'%core) if core else '')+(('    set(GAME_DEFS %s)\n'%defs) if defs else '')
s=re.sub(r'elseif\(GAMES STREQUAL "%s"\)\n(    [^\n]*\n)+'%fam,'',s); s=s.replace('else()\n    message(FATAL',e+'else()\n    message(FATAL',1); open('games.cmake','w').write(s)
