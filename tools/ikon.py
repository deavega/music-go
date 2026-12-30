"""Ikon garis + cakram sudut, digambar vektor -> A8"""
import cairocffi as C, numpy as np, math
RAD=(3,4,6,8,11,20)
def surf(w,h,fn,lw=1.6):
    s=C.ImageSurface(C.FORMAT_A8,w,h);c=C.Context(s);c.set_line_width(lw);c.set_line_cap(C.LINE_CAP_ROUND);c.set_line_join(C.LINE_JOIN_ROUND);fn(c);s.flush()
    return np.frombuffer(s.get_data(),np.uint8).reshape(h,s.get_stride())[:,:w].copy()
def P(c,p,close=False,fill=False):
    c.move_to(*p[0]);[c.line_to(*q) for q in p[1:]]
    if close:c.close_path()
    if fill:c.fill_preserve()
    c.stroke()
def rr(c,x,y,w,h,r):
    c.new_sub_path();c.arc(x+w-r,y+r,r,-math.pi/2,0);c.arc(x+w-r,y+h-r,r,0,math.pi/2);c.arc(x+r,y+h-r,r,math.pi/2,math.pi);c.arc(x+r,y+r,r,math.pi,1.5*math.pi);c.close_path()
def cek(c):c.set_line_width(2);P(c,[(4,8.4),(7,11.2),(12,5)])
def lingkar(c):c.arc(8,8,7,0,7);c.fill()
def rumah(c):P(c,[(2.6,7.6),(8,2.8),(13.4,7.6)]);P(c,[(4.2,7),(4.2,13.2),(11.8,13.2),(11.8,7)]);P(c,[(8,10),(8,13)])
def kisi(c):[(rr(c,x,y,4.8,4.8,1.2),c.stroke()) for x in(2.6,8.8) for y in(2.6,8.8)]
def cari(c):c.arc(7,7,4.4,0,7);c.stroke();P(c,[(10.4,10.4),(13.6,13.6)])
def pustaka(c):P(c,[(3.4,3),(3.4,13)]);P(c,[(6.8,3),(6.8,13)]);P(c,[(10,3.4),(13,12.8)])
def unduh(c):P(c,[(8,2.4),(8,9.6)]);P(c,[(4.8,6.8),(8,10),(11.2,6.8)]);P(c,[(3,13.2),(13,13.2)])
def ada(c):
    c.arc(8,8,6.6,0,7);c.fill();c.set_operator(C.OPERATOR_CLEAR);P(c,[(8,4.4),(8,10.4)]);P(c,[(5.4,8),(8,10.6),(10.6,8)])
def main(c):P(c,[(5.4,3.6),(12.2,8),(5.4,12.4)],True,True)
def jeda(c):c.set_line_width(3);P(c,[(5.4,4),(5.4,12)]);P(c,[(10.6,4),(10.6,12)])
def antre(c):P(c,[(2.6,4),(13.4,4)]);P(c,[(2.6,8),(8.4,8)]);P(c,[(2.6,12),(6.6,12)]);P(c,[(10.2,8.4),(13.6,10.8),(10.2,13.2)],True,True)
def bulan(c):c.arc(7.6,8.4,5.4,-.35,4.4);c.curve_to(3.8+4,6.6,9,8.6,12.7,6.6);c.close_path();c.stroke()
def wifi(c):
    for r in(3.2,6.4,9.6):c.arc(8,12.4,r,-2.3,-.84);c.stroke()
    c.arc(8,12.4,1,0,7);c.fill()
def setel(c):
    for y,x in((4,10.4),(8,5.6),(12,9)):P(c,[(2.6,y),(13.4,y)]);c.arc(x,y,1.9,0,7);c.fill()
def segar(c):
    c.arc(8,8,5,-2.6,.2);c.stroke();c.arc(8,8,5,.54,3.34);c.stroke();P(c,[(3.2,2.6),(3.6,5.8),(6.6,5)]);P(c,[(12.8,13.4),(12.4,10.2),(9.4,11)])
def sampah(c):P(c,[(3,4.4),(13,4.4)]);P(c,[(6.2,4.2),(6.6,2.4),(9.4,2.4),(9.8,4.2)]);P(c,[(4.4,4.6),(5,13.6),(11,13.6),(11.6,4.6)])
def info(c):c.arc(8,8,5.8,0,7);c.stroke();P(c,[(8,7.4),(8,11)]);c.arc(8,5,.9,0,7);c.fill()
def tambah(c):c.set_line_width(2);P(c,[(8,3.4),(8,12.6)]);P(c,[(3.4,8),(12.6,8)])
def hapus(c):P(c,[(1.6,8),(5.4,3.6),(14,3.6),(14,12.4),(5.4,12.4)],True);P(c,[(8,6.2),(11.4,9.8)]);P(c,[(11.4,6.2),(8,9.8)])
def spasi(c):P(c,[(2.4,7),(2.4,10.6),(13.6,10.6),(13.6,7)])
def shift(c):P(c,[(8,2.6),(13,8),(10.2,8),(10.2,13),(5.8,13),(5.8,8),(3,8)],True)
def tema(c):c.arc(8,8,5.6,0,7);c.stroke();c.arc(8,8,5.6,-math.pi/2,math.pi/2);c.fill()
def jam(c):c.arc(8,8,5.8,0,7);c.stroke();P(c,[(8,4.8),(8,8),(10.4,9.6)])
def laju(c):c.arc(8,9.6,5.8,math.pi*.92,math.pi*2.08);c.stroke();P(c,[(8,9.6),(10.8,6.4)]);c.arc(8,9.6,1.2,0,7);c.fill()
def suara(c):P(c,[(2.4,6.2),(5,6.2),(8,3.4),(8,12.6),(5,9.8),(2.4,9.8)],True,True);c.arc(8.4,8,3,-.8,.8);c.stroke();c.arc(8.4,8,5.4,-.8,.8);c.stroke()
def dunia(c):c.arc(8,8,5.8,0,7);c.stroke();P(c,[(2.4,8),(13.6,8)]);c.save();c.translate(8,8);c.scale(.45,1);c.arc(0,0,5.8,0,7);c.restore();c.stroke()
def telinga(c):c.arc(8,8.6,5.4,math.pi,0);c.stroke();[(rr(c,x,8.6,3,4.8,1.3),c.fill_preserve(),c.stroke()) for x in(2,11)]
def rss(c):c.arc(4,12,1.3,0,7);c.fill();c.arc(3.4,12.6,5,-math.pi/2,0);c.stroke();c.arc(3.4,12.6,9.2,-math.pi/2,0);c.stroke()
def kirim(c):P(c,[(8,13),(8,3.4)]);P(c,[(4.4,6.8),(8,3),(11.6,6.8)])
def putarb(c):P(c,[(9,5.6),(19,12),(9,18.4)],True,True)
def jedab(c):c.set_line_width(4.6);P(c,[(8,6),(8,18)]);P(c,[(16,6),(16,18)])
def mundur(c):c.set_line_width(2);c.arc(15,15.6,11,-math.pi*.42,math.pi*1.3);c.stroke();P(c,[(17.2,1.4),(13,4.7),(17.2,8.4)],True,True)
def maju(c):c.translate(30,0);c.scale(-1,1);mundur(c)
def hatij(c):c.move_to(8,13.2);c.curve_to(3.4,9.8,2,8,2,5.9);c.curve_to(2,4.1,3.4,2.9,5,2.9);c.curve_to(6.3,2.9,7.4,3.6,8,4.8);c.curve_to(8.6,3.6,9.7,2.9,11,2.9);c.curve_to(12.6,2.9,14,4.1,14,5.9);c.curve_to(14,8,12.6,9.8,8,13.2);c.close_path()
def hati(c):hatij(c);c.stroke()
def hatip(c):hatij(c);c.fill_preserve();c.stroke()
def acak(c):P(c,[(2.4,4.6),(4.6,4.6),(9.6,11.4),(13.2,11.4)]);P(c,[(2.4,11.4),(4.6,11.4),(6,9.6)]);P(c,[(8.4,6.2),(9.6,4.6),(13.2,4.6)]);P(c,[(11.4,2.6),(13.6,4.6),(11.4,6.6)]);P(c,[(11.4,9.4),(13.6,11.4),(11.4,13.4)])
def ulang(c):P(c,[(2.8,7.6),(2.8,5),(13,5)]);P(c,[(11,2.8),(13.2,5),(11,7.2)]);P(c,[(13.2,8.4),(13.2,11),(3,11)]);P(c,[(5,8.8),(2.8,11),(5,13.2)])
def ulang1(c):ulang(c);c.set_operator(C.OPERATOR_CLEAR);c.arc(12,11.6,4,0,7);c.fill();c.set_operator(C.OPERATOR_OVER);c.set_line_width(1.7);P(c,[(10.6,9.8),(12.2,8.8),(12.2,14.2)])
def nada(c):P(c,[(6,12),(6,3.8),(12.8,2.6),(12.8,10.6)]);c.arc(4.4,12,1.7,0,7);c.fill();c.arc(11.2,10.8,1.7,0,7);c.fill()
def tangga(c):c.set_line_width(2.4);P(c,[(3.6,13),(3.6,9)]);P(c,[(8,13),(8,3.2)]);P(c,[(12.4,13),(12.4,6.4)])
def eq(c):[(P(c,[(x,2.6),(x,13.4)]),c.arc(x,y,2,0,7),c.fill()) for x,y in((3.4,10),(8,5.4),(12.6,8.6))]
def lirik(c):P(c,[(2.6,3.2),(13.4,3.2),(13.4,11),(8,11),(5,13.6),(5,11),(2.6,11)],True);P(c,[(5.2,5.9),(10.8,5.9)]);P(c,[(5.2,8.3),(9,8.3)])
def piring(c):c.arc(8,8,6,0,7);c.stroke();c.arc(8,8,1.8,0,7);c.stroke()
def orang(c):c.arc(8,5.4,2.7,0,7);c.stroke();c.arc(8,14.4,5.2,math.pi*1.1,math.pi*1.9);c.stroke()
def sebelum(c):P(c,[(19,5.6),(9,12),(19,18.4)],True,True);c.set_line_width(2.6);P(c,[(5.6,6),(5.6,18)])
def sesudah(c):c.translate(24,0);c.scale(-1,1);sebelum(c)
def ring(f):
    def g(c):c.set_line_width(1.1);c.arc(7,7,6.2,0,7);c.stroke();c.set_line_width(1.4);f(c)
    return g
B={'BX':lambda c:(P(c,[(4.6,4.6),(9.4,9.4)]),P(c,[(9.4,4.6),(4.6,9.4)])),'BO':lambda c:(c.arc(7,7,3.1,0,7),c.stroke()),'BS':lambda c:P(c,[(4.5,4.5),(9.5,4.5),(9.5,9.5),(4.5,9.5)],True),'BT':lambda c:P(c,[(7,3.8),(10.2,9.2),(3.8,9.2)],True)}
IC=[('CEK',16,16,cek),('LINGKAR',16,16,lingkar),('RUMAH',16,16,rumah),('KISI',16,16,kisi),('CARI',16,16,cari),('PUSTAKA',16,16,pustaka),('UNDUH',16,16,unduh),('ADA',16,16,ada),('MAIN',16,16,main),('JEDA',16,16,jeda),('ANTRE',16,16,antre),('BULAN',16,16,bulan),('WIFI',16,16,wifi),('SETEL',16,16,setel),('SEGAR',16,16,segar),('SAMPAH',16,16,sampah),('INFO',16,16,info),('TAMBAH',16,16,tambah),('HAPUS',16,16,hapus),('SPASI',16,16,spasi),('SHIFT',16,16,shift),('TEMA',16,16,tema),('JAM',16,16,jam),('LAJU',16,16,laju),('SUARA',16,16,suara),('DUNIA',16,16,dunia),('TELINGA',16,16,telinga),('RSS',16,16,rss),('KIRIM',16,16,kirim),('PUTARB',24,24,putarb),('JEDAB',24,24,jedab),('MUNDUR',30,30,mundur),('MAJU',30,30,maju),('HATI',16,16,hati),('HATIP',16,16,hatip),('ACAK',16,16,acak),('ULANG',16,16,ulang),('ULANG1',16,16,ulang1),('NADA',16,16,nada),('TANGGA',16,16,tangga),('EQ',16,16,eq),('LIRIK',16,16,lirik),('PIRING',16,16,piring),('ORANG',16,16,orang),('SEBELUM',24,24,sebelum),('SESUDAH',24,24,sesudah)]
IC+=[(k,14,14,ring(f)) for k,f in B.items()]
IC+=[('KIRI',8,12,lambda c:P(c,[(5.6,2.4),(2,6),(5.6,9.6)])),('KANAN',8,12,lambda c:P(c,[(2.4,2.4),(6,6),(2.4,9.6)])),('BAWAH',12,13,lambda c:(P(c,[(2.4,4.6),(6,1.8),(9.6,4.6)]),P(c,[(2.4,8.4),(6,11.2),(9.6,8.4)]))),('TITIK',6,6,lambda c:(c.arc(3,3,2.4,0,7),c.fill()))]
IC+=[(f'D{r}',2*r,2*r,(lambda r:lambda c:(c.arc(r,r,r,0,7),c.fill()))(r)) for r in RAD]
def build(W=256,H=256):
    A=np.zeros((H,W),np.uint8);x=y=rh=0;h=['enum { '+', '.join('IC_'+i[0] for i in IC)+', IC_N };','static const unsigned char IC_R[IC_N][4] = {']
    for n,w,hh,f in IC:
        if x+w+1>W:x=0;y+=rh+1;rh=0
        A[y:y+hh,x:x+w]=surf(w,hh,f);h.append(f'  {{{x},{y},{w},{hh}}},');x+=w+1;rh=max(rh,hh)
    assert y+rh<=H,(y,rh);h.append('};');return A,h
