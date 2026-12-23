"""tools/install/render.py OUT.png SHOT.BIN...: INSTALL.EXE /K test screen dumps (80x25 char+attr, then the
live 8x16 font) to a PNG, 720x400 like a VGA text screen; the build id on the top bar is blanked."""
import sys
from PIL import Image
pal=[(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),(170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),(255,85,255),(255,255,85),(255,255,255)]
def render(fn):
    d=bytearray(open(fn,'rb').read()); s=d[:4000]; font=d[4000:4000+4096]
    for x in range(56, 80): s[x*2]=32   # no build id (the pictures stay valid between releases)
    im=Image.new('RGB',(720,400)); px=im.load()
    for i in range(2000):
        c=s[i*2]; a=s[i*2+1]; fg=pal[a&15]; bg=pal[(a>>4)&15]
        x0=(i%80)*9; y0=(i//80)*16
        for r in range(16):
            b=font[c*16+r]
            for k in range(9):
                on = (b>>(7-k))&1 if k<8 else ((b&1) if 0xC0<=c<=0xDF else 0)
                px[x0+k,y0+r]=fg if on else bg
    return im
fs=sys.argv[2:]; ims=[render(f) for f in fs]
cols=1 if len(fs)==1 else 2; W=720; H=400; o=Image.new('RGB',(W*cols,H*((len(ims)+cols-1)//cols)))
for i,im in enumerate(ims): o.paste(im,((i%cols)*W,(i//cols)*H))
o.save(sys.argv[1])
