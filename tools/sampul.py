"""Ikon XMB (144x80) dan latar (480x272) Music GO, digambar vektor 4x lalu diperkecil"""
import cairocffi as C, math, os
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__)))
def hx(h,a=1):return((h>>16&255)/255,(h>>8&255)/255,(h&255)/255,a)
def rr(c,x,y,w,h,r):c.new_sub_path();c.arc(x+w-r,y+r,r,-math.pi/2,0);c.arc(x+w-r,y+h-r,r,0,math.pi/2);c.arc(x+r,y+h-r,r,math.pi/2,math.pi);c.arc(x+r,y+r,r,math.pi,1.5*math.pi);c.close_path()
def grad(c,x0,y0,x1,y1,st):
    g=C.LinearGradient(x0,y0,x1,y1);[g.add_color_stop_rgba(p,*hx(h)) for p,h in st];c.set_source(g)
def buat(w,h,f,o):
    s=C.ImageSurface(C.FORMAT_ARGB32,w*4,h*4);c=C.Context(s);c.scale(4,4);f(c);s.write_to_png('/tmp/x.png');im=Image.open('/tmp/x.png').convert('RGB').resize((w,h),Image.LANCZOS);im.save(o,optimize=True);print(o,os.path.getsize(o))
def lambang(c,x,y,z):                 # piringan pastel dengan not di tengah
    c.save();c.translate(x,y);c.scale(z,z)
    for i in range(12):c.arc(0,2.5,30+i*.6,0,7);c.set_source_rgba(*hx(0x3B2A78,.02));c.fill()
    grad(c,-30,-30,30,30,[(0,0xFFB9D2),(.5,0xCDBDFF),(1,0x9FD8FF)]);c.arc(0,0,30,0,7);c.fill()
    for r in(25.5,21.5):c.arc(0,0,r,0,7);c.set_source_rgba(1,1,1,.38);c.set_line_width(.9);c.stroke()
    c.arc(0,0,17,0,7);c.set_source_rgba(1,1,1,1);c.fill()
    c.set_source_rgba(*hx(0x5F43B0));c.set_line_width(2.6);c.set_line_join(C.LINE_JOIN_ROUND);c.set_line_cap(C.LINE_CAP_ROUND);c.move_to(-3.6,6);c.line_to(-3.6,-6.2);c.line_to(6.4,-8.2);c.line_to(6.4,3.8);c.stroke();c.arc(-6,6.2,3.1,0,7);c.fill();c.arc(4,4,3.1,0,7);c.fill();c.restore()
def tulis(c,x,y,s,z,w,f='Poppins'):c.select_font_face(f,C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD);c.set_font_size(z);c.move_to(x,y);c.set_source_rgba(*hx(w));c.show_text(s)
def ikon(c):grad(c,0,0,144,80,[(0,0xFBEAF6),(.5,0xEDE6FF),(1,0xD8ECFF)]);c.paint();lambang(c,37,40,.92);tulis(c,73,38,'Music',19,0xE0323C);tulis(c,73,59,'GO',22,0x5F43B0)
def latar(c):
    grad(c,0,0,480,272,[(0,0xFBEAF6),(.5,0xEDE6FF),(1,0xD4EAFF)]);c.paint()
    for i,h in enumerate((28,52,38,74,46,90,60,34,68,50,82,40,58,30)):
        rr(c,24+i*32,236-h,18,h,6);c.set_source_rgba(*hx((0xFFC2D8,0xCDBDFF,0xA9DAFB,0xB6EBD8)[i%4],.42));c.fill()
    lambang(c,128,112,1.75);tulis(c,206,112,'Music',42,0xE0323C);tulis(c,206+c.text_extents('Music ')[4],112,'GO',42,0x5F43B0);c.select_font_face('Inter',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_NORMAL);c.set_font_size(15);c.move_to(208,138);c.set_source_rgba(*hx(0x5F6680));c.show_text('YouTube music player for PSP')
buat(144,80,ikon,'../media/ICON0.PNG');buat(480,272,latar,'../media/PIC1.PNG')

def ikon_web(o,z=8):                  # ikon yang sama, besar, sudut membulat dan tembus pandang, untuk halaman GitHub
    s=C.ImageSurface(C.FORMAT_ARGB32,144*z,80*z);c=C.Context(s);c.scale(z,z);rr(c,0,0,144,80,12);c.clip();ikon(c);s.write_to_png(o);print(o,os.path.getsize(o))
ikon_web('../docs/icon.png')
