"""fixdrv.py file... : small rewrites that every driver of MAME needs here"""
import re,sys
for p in sys.argv[1:]:
    s=open(p).read(); o=s
    s=re.sub(r'PORT_(READ_LINE|CUSTOM)_MEMBER\( *(\w+) *, *(\w+(<[^>]*>)?) *\)',r'PORT_\1_MEMBER(FUNC(\2::\3))',s)
    s=re.sub(r'#include "[^"]*\.lh"\n','',s)
    s=re.sub(r'(read|write)(8|16)s?m?o?d?_delegate\(\*this, (FUNC\([^)]*\))\)',r'\3',s)
    s=re.sub(r'^GAMEL\((.*), layout_\w+ *\)',r'GAME(\1)',s,flags=re.M)
    if s!=o: open(p,'w').write(s)
