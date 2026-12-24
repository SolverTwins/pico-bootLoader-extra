#!/usr/bin/env python3
"""Writes the file tables of gradius/gr_sets.c from MAME's drivers:

    tools/mksets.py twin16.cpp gradius3.cpp
"""
import re
import sys

REG = {'maincpu': 'MAIN', 'sub': 'SUB', 'audiocpu': 'SOUND', 'fixed': 'FIX', 'gfxrom': 'GFX', 'k051960': 'GFX',
       'data': 'DATA', 'k007232': 'PCM', 'upd': 'UPD'}
LAY = {'ROM_LOAD': 'PLAIN', 'ROM_LOAD16_BYTE': 'BYTE2', 'ROM_LOAD32_BYTE': 'BYTE4', 'ROM_LOAD32_WORD': 'WORD4',
       'ROM_LOAD32_WORD_SWAP': 'WORD4'}
SETS = [('gradius2', ['gradius2', 'gradius2a', 'gradius2b']), ('vulcan', ['vulcan', 'vulcana', 'vulcanb']),
        ('gradius3', ['gradius3', 'gradius3j', 'gradius3js', 'gradius3a']), ('devilw', ['devilw', 'majuu'])]
src = ''.join(open(f, encoding='utf-8').read() for f in sys.argv[1:])


def rom(g):
    b = src[src.index('ROM_START( %s )' % g):]
    b = b[:b.index('ROM_END')]
    reg, out = None, []
    for line in b.split('\n'):
        m = re.search(r'ROM_REGION(?:16_BE)?\(\s*0x\w+,\s*"(\w+)"', line)
        if m:
            reg = m[1]
        m = re.search(r'(ROM_LOAD\w*)\(\s*"([^"]+)",\s*(0x\w+),\s*(0x\w+),\s*CRC\((\w+)\)', line)
        if m and reg in REG:
            out.append((m[2], (int(m[5], 16), int(m[4], 16), REG[reg], LAY[m[1]], int(m[3], 16))))
    return out


for name, variants in SETS:
    d = {}
    for i, g in enumerate(variants):
        for n, k in rom(g):
            d.setdefault(k, [n, 0])[1] |= 1 << i
    full = (1 << len(variants)) - 1
    print('static const gr_romfile_t files_%s[] = {' % name)
    for (crc, size, r, lay, ofs), (n, v) in sorted(d.items(), key=lambda x: (list(REG.values()).index(x[0][2]))):
        print('    {"%s", 0x%08x, 0x%x, GR_P_%s, GR_L_%s, 0x%06x, %s},' %
              (n, crc, size, r, lay, ofs, '0' if v == full else '0x%02x' % v))
    print('};\n')
