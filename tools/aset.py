"""Atlas huruf + ikon -> src/aset.c, src/aset.h (semuanya masuk ke EBOOT)"""
import struct,os,numpy as np,freetype,ikon
os.chdir(os.path.dirname(os.path.abspath(__file__)));I='/usr/share/fonts/opentype/inter/Inter-%s.otf';P='/usr/share/fonts/truetype/google-fonts/Poppins-%s.ttf'
used=set(map(chr,range(32,127)))|set(map(chr,range(0xA1,0x180)))|set('–—‘’“”•…→←≈≤≥€×□△♪')
asc={c for c in used if ord(c)<0x100 or c in '–—‘’“”…'}
FT=[('R13',I%'Regular',13,used),('B13',I%'SemiBold',13,used),('R11',I%'Medium',11,used),('P16',P%'Bold',16,asc)]
def swz(a):
    q=((a.astype(int)*15+127)//255).astype(np.uint8);h,w=q.shape;b=q[:,0::2]|(q[:,1::2]<<4);bw=w//2
    return b.reshape(h//8,8,bw//16,16).swapaxes(1,2).tobytes()
W,H=512,256;A=np.zeros((H,W),np.uint8);x=y=rh=0;pages=[];G=[];F=[]
for nm,p,px,cs in FT:
    f=freetype.Face(p);f.set_char_size(int(px*64));g0=len(G)
    for c in sorted(cs,key=ord):
        if not f.get_char_index(c): continue
        f.load_char(c,freetype.FT_LOAD_TARGET_LIGHT|freetype.FT_LOAD_RENDER);b=f.glyph.bitmap;w,h=b.width,b.rows
        a=np.array(b.buffer,np.uint8).reshape(h,b.pitch)[:,:w] if w and h else np.zeros((0,0),np.uint8);w2=a.shape[1] if h else 0
        if x+w2+1>W:x=0;y+=rh+1;rh=0
        if y+h+1>H:pages.append(A);A=np.zeros((H,W),np.uint8);x=y=rh=0
        if h:A[y:y+h,x:x+w2]=a
        G.append((ord(c),x,y,w2,h if w2 else 0,f.glyph.bitmap_left,f.glyph.bitmap_top,round(f.glyph.linearHoriAdvance/65536*4),len(pages)));x+=w2+1;rh=max(rh,h)
    F.append((g0,len(G)-g0))
uh=y+rh+1;h2=64
while h2<uh:h2*=2
pages.append(A[:h2])
ic,hd=ikon.build()
def arr(n,b):return f'const unsigned char __attribute__((aligned(64))) {n}[{len(b)}] = {{'+','.join(map(str,b))+'};\n'
o='/* dibuat otomatis oleh tools/aset.py */\n#include "aset.h"\n'+''.join(arr(f'TX{i}',swz(p)) for i,p in enumerate(pages))+arr('TXI',swz(ic))
o+='const Tex TX[TEX_N] = {'+','.join(f'{{TX{i},512,{p.shape[0]}}}' for i,p in enumerate(pages))+'};\nconst Tex TI = {TXI,256,256};\n'
o+=f'const Gl GL[{len(G)}] = {{'+','.join('{%d,%d,%d,%d,%d,%d,%d,%d,%d}'%g for g in G)+'};\nconst Fo FO[F_N] = {'+','.join('{%d,%d}'%f for f in F)+'};\n'
open('../src/aset.c','w').write(o)
open('../src/aset.h','w').write('/* dibuat otomatis oleh tools/aset.py */\n#pragma once\n#include "plat.h"\nenum { '+', '.join('F_'+x[0] for x in FT)+f', F_N }};\n#define TEX_N {len(pages)}\ntypedef struct {{ u16 cp, x, y; u8 w, h; s8 l, t; u8 adv, pg; }} Gl;\ntypedef struct {{ u16 g0, n; }} Fo;\nextern const Tex TX[TEX_N], TI; extern const Gl GL[]; extern const Fo FO[F_N];\n'+'\n'.join(hd)+'\n')
print('hal',len(pages),h2,'glif',len(G),'maks adv',max(g[7] for g in G))
