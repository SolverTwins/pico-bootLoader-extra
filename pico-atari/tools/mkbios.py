"""A small BIOS for the 5200, written from what its documentation says of the
vectors: tools/mkbios.py font8x8 -> a5200/bios.c"""
import re,sys
from py65.devices.mpu6502 import MPU
from py65.assembler import Assembler
A=Assembler(MPU())
P=[]
def o(a): P.append(('org',a))
def l(n): P.append(('lab',n))
def i(t): P.append(('ins',t))
o(0xfc00); l('irq'); i('JMP ($0200)')
o(0xfcb2)
l('xit'); [i(t) for t in ['PLA','TAY','PLA','TAX','PLA','RTI']]
l('vbi')
for t in ['INC $02','BNE @v1','INC $01','INC $04','BNE @v1','LDA #$80','STA $04']: i(t)
l('v1')
for t in ['LDA $03','BNE @xit','LDA $05','STA $d402','LDA $06','STA $d403','LDA $07','STA $d400','LDX #$08']: i(t)
l('v2'); [i(t) for t in ['LDA $08,X','STA $c012,X','DEX','BPL @v2','LDX #$07']]
l('v3'); [i(t) for t in ['LDA $e800,X','STA $11,X','DEX','BPL @v3','STA $e80b','JMP ($0204)']]
l('nmi')
for t in ['BIT $d40f','BPL @vb','JMP ($0206)']: i(t)
l('vb'); [i(t) for t in ['PHA','TXA','PHA','TYA','PHA','STA $d40f','JMP ($0202)']]
l('dli'); i('RTI')
l('reset')
for t in ['SEI','CLD','LDX #$ff','TXS','LDA $bffd','CMP #$ff','BNE @go','JMP ($bffe)']: i(t)
l('go'); [i(t) for t in ['LDA #$00','TAX']]
l('c1'); [i(t) for t in ['STA $c000,X','STA $d400,X','STA $00,X','INX','BNE @c1','LDX #$0f']]
l('c2'); [i(t) for t in ['STA $e800,X','DEX','BPL @c2','LDX #$1b']]
l('c3'); [i(t) for t in ['LDA @vecs,X','STA $0200,X','DEX','BPL @c3']]
for t in ['LDA #$f8','STA $d409','LDA #$02','STA $d401','STA $e80f','LDA #$04','STA $c01f','LDA #$22','STA $07','LDA #$c0','STA $00','STA $e80e','STA $d40e','LDX #$04']: i(t)
l('c4'); [i(t) for t in ['LDA @cols,X','STA $0c,X','DEX','BPL @c4','LDA #<@dl','STA $05','LDA #>@dl','STA $06','CLI']]
l('w'); [i(t) for t in ['LDA $02','CMP #$08','BCC @w','JMP ($bffe)']]
l('keys'); P.append(('db',[0xff,0x0b,0x00,0x0a,0x0e,9,8,7,0x0d,6,5,4,0x0c,3,2,1]))
l('cols'); P.append(('db',[0x28,0xca,0x94,0x46,0]))
l('dl'); P.append(('db',[0x70,0x70,0x70])); P.append(('dl',)); 
l('vecs'); P.append(('dw',['irqd','vbi','xit','dli','keyin','xit','ignore','ignore','ignore','ignore','ignore','ignore','ignore','ignore']))
l('irqd')
for t in ['PHA','LDA $e80e','AND #$40','BNE @nokey','LDA #$bf','STA $e80e','LDA $00','STA $e80e','TXA','PHA','TYA','PHA','LDA $e809','LSR A','AND #$0f','TAX','LDA @keys,X','JMP ($0208)']: i(t)
l('nokey')
for bit,vec in ((0x80,0x20c),(0x20,0x210),(0x10,0x212),(0x08,0x214),(0x01,0x216),(0x02,0x218),(0x04,0x21a)):
    for t in ['LDA $e80e','AND #$%02x'%bit,'BNE @n%02x'%bit,'LDA #$%02x'%(~bit&255),'STA $e80e','LDA $00','STA $e80e','JMP ($%04x)'%vec]: i(t)
    l('n%02x'%bit)
i('PLA'); i('RTI')
l('ignore'); i('PLA'); i('RTI')
l('keyin'); i('JMP ($020a)')
def run(L):
    m={}; pc=0
    def val(n): return L.get(n,0xfd00)
    for p in P:
        if p[0]=='org': assert pc<=p[1] or pc==0,(hex(pc),hex(p[1])); pc=p[1]
        elif p[0]=='lab': L[p[1]]=pc
        elif p[0]=='db':
            for b in p[1]: m[pc]=b; pc+=1
        elif p[0]=='dl':
            for b in (0x41,val('dl')&255,val('dl')>>8): m[pc]=b; pc+=1
        elif p[0]=='dw':
            for n in p[1]: m[pc]=val(n)&255; m[pc+1]=val(n)>>8; pc+=2
        else:
            t=re.sub(r'<@(\w+)',lambda k:'$%02x'%(val(k[1])&255),p[1]); t=re.sub(r'>@(\w+)',lambda k:'$%02x'%(val(k[1])>>8),t); t=re.sub(r'@(\w+)',lambda k:'$%04x'%(val(k[1]) if t[0]!='B' or t.startswith('BIT') or k[1] in L else pc),t)
            for b in A.assemble(t,pc): m[pc]=b; pc+=1
    return m,pc
L={}; run(L); run(L); m,e=run(L); assert e<0xffe0
rom=[0]*2048
for a,b in m.items(): rom[a-0xf800]=b
for a,n in ((0x7fa,'nmi'),(0x7fc,'reset'),(0x7fe,'irq')): rom[a]=L[n]&255; rom[a+1]=L[n]>>8
font=eval(open('font.txt').read())   # ascii 32..127, 8 bytes each
for c in range(128): # the Atari's order: 32-95, 0-31, 96-127
    a=c+32 if c<64 else c-64 if c<96 else c
    g=font[a-32] if a>=32 else [[0]*8,[0x00,0x36,0x7f,0x7f,0x3e,0x1c,0x08,0]][a==0]
    rom[c*8:c*8+8]=g
open('a5200/bios.c','w').write('/* Used when the card has no /BIOS/5200.rom: the vectors, the interrupts and a\n * character set, written from their documentation (tools/mkbios.py). A few\n * games that call the original inside need the real one. */\nstatic const unsigned char b52[2048] = {\n'+''.join('%d,%s'%(b,'\n' if i%32==31 else '') for i,b in enumerate(rom))+'};\nvoid a52_bios(unsigned char *b) { for (int i = 0; i < 2048; i++) b[i] = b52[i]; }\n'); print('end %04x'%e)
