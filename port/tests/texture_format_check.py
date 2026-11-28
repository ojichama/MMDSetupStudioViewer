import sys,subprocess,os,struct,random,math
from PIL import Image
exe,d=sys.argv[1],sys.argv[2]
os.makedirs(d,exist_ok=True)
random.seed(7)
W,H=67,45
def grad(mode='RGBA'):
    im=Image.new('RGBA',(W,H))
    px=im.load()
    for y in range(H):
        for x in range(W):
            px[x,y]=(int(255*x/(W-1)),int(255*y/(H-1)),int(127+127*math.sin(x*0.2+y*0.1)),(x*7+y*3)%256)
    return im.convert(mode)
cases=[]  # (file, reference RGBA bytes, size, tolerance)
def add(name,ref,tol=0): cases.append((os.path.join(d,name),ref.convert('RGBA').tobytes(),ref.size,tol))
def save(name,im,tol=0,**kw):
    im.save(os.path.join(d,name),**kw); add(name,Image.open(os.path.join(d,name)),tol)
save('rgba.png',grad()); save('rgb.png',grad('RGB')); save('gray.png',grad('L')); save('pal.png',grad('RGB').quantize(32)); save('la.png',grad('LA'))
im16=Image.frombytes('I;16',(W,H),bytes(random.randrange(256) for _ in range(W*H*2))); im16.save(os.path.join(d,'gray16.png'))
ref=Image.frombytes('L',(W,H),bytes(im16.tobytes()[1::2])); add('gray16.png',ref)
save('rgb24.bmp',grad('RGB')); save('pal8.bmp',grad('RGB').quantize(64)); save('gray8.bmp',grad('L'))
save('base.jpg',grad('RGB'),tol=10,quality=95); save('prog.jpg',grad('RGB'),tol=10,quality=95,progressive=True); save('gray.jpg',grad('L'),tol=10,quality=95)
save('rgba.tga',grad()); save('rgb.tga',grad('RGB')); save('rle.tga',grad(),compression='tga_rle'); save('gray.tga',grad('L'))
save('p6.ppm',grad('RGB')); save('p5.pgm',grad('L'))
save('argb.dds',grad()); save('rgb.dds',grad('RGB')); save('lum.dds',grad('L'))
# sph/spa: content is BMP/PNG under another extension
grad('RGB').save(os.path.join(d,'x.bmp')); os.replace(os.path.join(d,'x.bmp'),os.path.join(d,'ball.sph')); add('ball.sph',grad('RGB'))
grad().save(os.path.join(d,'x.png')); os.replace(os.path.join(d,'x.png'),os.path.join(d,'ball.spa')); add('ball.spa',grad())
# DXT1/3/5 with random blocks, PIL as the reference decoder
def dds(fourcc,blockbytes,w=32,h=20):
    bx,by=(w+3)//4,(h+3)//4
    body=bytes(random.randrange(256) for _ in range(bx*by*blockbytes))
    hdr=b'DDS '+struct.pack('<7I',124,0x81007,h,w,len(body),0,1)+b'\0'*44+struct.pack('<2I4s5I',32,4,fourcc,0,0,0,0,0)+struct.pack('<5I',0x1000,0,0,0,0)
    return hdr+body
for cc,bb in ((b'DXT1',8),(b'DXT3',16),(b'DXT5',16)):
    n=cc.decode().lower()+'.dds'; open(os.path.join(d,n),'wb').write(dds(cc,bb)); add(n,Image.open(os.path.join(d,n)),tol=2)
# PFM (float, bottom-up) and Radiance HDR (flat, uncompressed): expected values computed here
fl=[[(x/(W-1),y/(H-1),((x+y)%5)/4.0) for x in range(W)] for y in range(H)]
with open(os.path.join(d,'c.pfm'),'wb') as f:
    f.write(b'PF\n%d %d\n-1.0\n'%(W,H))
    for y in range(H-1,-1,-1): f.write(b''.join(struct.pack('<3f',*p) for p in fl[y]))
q=lambda v:0 if v<=0 else 255 if v>=1 else int(v*255+0.5)
ref=Image.new('RGB',(W,H)); ref.putdata([tuple(q(c) for c in p) for row in fl for p in row]); add('c.pfm',ref,tol=1)
with open(os.path.join(d,'g.pfm'),'wb') as f:
    f.write(b'Pf\n%d %d\n1.0\n'%(W,H))
    for y in range(H-1,-1,-1): f.write(b''.join(struct.pack('>f',p[0]) for p in fl[y]))
ref=Image.new('L',(W,H)); ref.putdata([q(p[0]) for row in fl for p in row]); add('g.pfm',ref,tol=1)
def rgbe(r,g,b):
    m=max(r,g,b)
    if m<1e-32: return (0,0,0,0)
    man,e=math.frexp(m); s=man*256.0/m
    return (int(r*s),int(g*s),int(b*s),e+128)
def unrgbe(R,G,B,E):
    if E==0: return (0,0,0)
    s=math.ldexp(1.0,E-136); return (R*s,G*s,B*s)
with open(os.path.join(d,'r.hdr'),'wb') as f:
    f.write(b'#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y %d +X %d\n'%(H,W)); exp=[]
    for row in fl:
        for p in row:
            e4=rgbe(*p); f.write(bytes(e4)); exp.append(tuple(q(c) for c in unrgbe(*e4)))
ref=Image.new('RGB',(W,H)); ref.putdata(exp); add('r.hdr',ref,tol=1)

bad=0; out=os.path.join(d,'_out.rgba')
for f,ref,size,tol in cases:
    r=subprocess.run([exe,f,out],capture_output=True)
    if r.returncode: print('FAIL %-12s %s'%(os.path.basename(f),r.stderr.decode('utf-8','replace').strip())); bad+=1; continue
    w,h=map(int,r.stdout.split()); mine=open(out,'rb').read()
    if (w,h)!=size or len(mine)!=len(ref): print('SIZE',os.path.basename(f),(w,h),size); bad+=1; continue
    mx=max(abs(a-b) for a,b in zip(mine,ref)); mean=sum(abs(a-b) for a,b in zip(mine,ref))/len(ref)
    ok=mx<=tol; bad+=not ok
    print('%s %-12s %s max diff %d (allowed %d) mean %.3f'%('ok  ' if ok else 'DIFF',os.path.basename(f),size,mx,tol,mean))
print('bad =',bad); sys.exit(bad)
