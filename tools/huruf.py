"""Huruf non-Latin (Arab, Persia/Urdu, Ibrani, Thai, Kiril, Yunani, Vietnam, Mandarin, Jepang, Korea) -> media/huruf.bin
Ditaruh di bagian PSAR pada EBOOT.PBP: tidak dimuat ke RAM, dibaca per huruf saat diperlukan."""
import freetype,struct,os,numpy as np
os.chdir(os.path.dirname(os.path.abspath(__file__)))
I='/usr/share/fonts/opentype/inter/Inter-%s.otf';N='/usr/share/fonts/truetype/noto/%s-%s.ttf';C='/usr/share/fonts/opentype/noto/NotoSansCJK-%s.ttc'
FT=[('Regular',13),('SemiBold',13),('Medium',11),('Bold',16)]                # urutan F_R13, F_B13, F_R11, F_P16
lat=list(range(0x180,0x250))+list(range(0x370,0x530))+list(range(0x1E00,0x1F00))
arab=[0x60C,0x61B,0x61F,0x640]+list(range(0x660,0x66E))+list(range(0x6F0,0x6FA))+[0x6D4]+list(range(0x621,0x63B))+list(range(0x641,0x64B))+list(range(0xFE80,0xFEFD))+[b+i for b,n in ((0xFB56,4),(0xFB7A,4),(0xFB8A,2),(0xFB8E,4),(0xFB92,4),(0xFBFC,4),(0xFB66,4),(0xFB88,2),(0xFB8C,2),(0xFB9E,2),(0xFBAA,4),(0xFBA6,4),(0xFBAE,2)) for i in range(n)]
sets=[(I,lat,0),(N%('NotoSansArabic','%s'),arab,0),(N%('NotoSansHebrew','%s'),range(0x5D0,0x5EB),0),(N%('NotoSansThai','%s'),range(0xE01,0xE5C),0)]
def pck(q,bpp):
    n=8//bpp;h,w=q.shape;W=-(-w//n);a=np.zeros((h,W*n),np.uint8);a[:,:w]=q;o=np.zeros((h,W),np.uint8)
    for i in range(n):o|=a[:,i::n]<<(i*bpp)
    return o.tobytes()
tab=[];bmp=b'';luar=set()
for fi,(wt,px) in enumerate(FT):
    for path,cs,_ in sets:
        f=freetype.Face(path%(wt if os.path.exists(path%wt) else 'Regular' if wt=='Medium' else 'Bold'));f.set_char_size(px*64)
        for c in cs:
            if not f.get_char_index(c):luar.add(hex(c));continue
            f.load_char(c,freetype.FT_LOAD_TARGET_LIGHT|freetype.FT_LOAD_RENDER);b=f.glyph.bitmap;w,h=b.width,b.rows
            a=np.array(b.buffer,np.uint8).reshape(h,b.pitch)[:24,:w] if w and h else np.zeros((0,0),np.uint8);h=a.shape[0]
            l=f.glyph.bitmap_left
            if w>32:a=a[:,:32];print('dipotong',hex(c),w)
            tab.append((fi<<16|c,len(bmp),l,f.glyph.bitmap_top,min(w,32),h,min(255,round(f.glyph.linearHoriAdvance/65536*4))));bmp+=pck(((a.astype(int)*15+127)//255).astype(np.uint8),4) if h else b''
tab.sort()
RG=[(0x3000,0x100),(0x3100,0x30),(0x3200,0x100),(0x4E00,0x5200),(0xAC00,0x2BA4),(0xF900,0x100),(0xFF00,0xF0)]
cjk=[]
for wt,px,cw,ch,bl in (('Medium',13,14,14,12),('Bold',16,16,17,14)):
    f=freetype.Face(C%wt,index=2);f.set_char_size(px*64);o=bytearray();cb=pck(np.zeros((ch,cw),np.uint8),2).__len__()
    for s,n in RG:
        for c in range(s,s+n):
            a=np.zeros((ch,cw),np.uint8)
            if f.get_char_index(c):
                f.load_char(c,freetype.FT_LOAD_TARGET_LIGHT|freetype.FT_LOAD_RENDER);b=f.glyph.bitmap;w,h=b.width,b.rows
                if w and h:
                    g=np.array(b.buffer,np.uint8).reshape(h,b.pitch)[:,:w];y=max(0,bl-f.glyph.bitmap_top);x=max(0,f.glyph.bitmap_left);g=g[:ch-y,:cw-x];a[y:y+g.shape[0],x:x+g.shape[1]]=(g.astype(int)*3+127)//255
            o+=pck(a,2)
    cjk.append((px,cw,ch,bl,cb,bytes(o)))
# kepala: magik, jumlah var, letak bmp, jumlah rentang, [letak cjk A, B], rentang(u32 awal, n), info(5 u32)x2
hd=16+8+len(RG)*8+40;vt=hd;bm=vt+len(tab)*16;ca=bm+len(bmp);cb_=ca+len(cjk[0][5])
o=struct.pack('<4sIII',b'SHRF',len(tab),bm,len(RG))+struct.pack('<II',ca,cb_)+b''.join(struct.pack('<II',*r) for r in RG)+b''.join(struct.pack('<5I',*c[:5]) for c in cjk)
assert len(o)==hd
o+=b''.join(struct.pack('<IIbbBBBxxx',*t) for t in tab)+bmp+cjk[0][5]+cjk[1][5]
open('../media/huruf.bin','wb').write(o);print('var',len(tab),'ukuran',len(o),'tak ada',sorted(luar)[:12],len(luar))
