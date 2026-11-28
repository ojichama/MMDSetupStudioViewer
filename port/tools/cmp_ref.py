# 本家の絵（ref）と新しい窓の絵（new）を突き合わせる。
#   cmp_ref.py <state.txt> <ref.bmp> <viewer.exe> <pmx> <vmd> <frame> <outdir>
import sys,subprocess,re,os
from PIL import Image, ImageChops, ImageFilter
import numpy as np
state,ref,exe,pmx,vmd,frame,out=sys.argv[1:8]
os.makedirs(out,exist_ok=True)
txt=open(state,encoding='cp932',errors='replace').read()
def mat(label):
    rows=re.findall(r'^\s*'+label+r'\s*\[\d\]\s*=\s*(.+)$',txt,re.M)
    return np.array([[float(x) for x in r.split()] for r in rows[:4]])
mv=mat('world')@mat('view')
R=Image.open(ref).convert('RGB'); W,H=R.size
shot=os.path.join(out,'new.bmp')
r=subprocess.run([exe,pmx,vmd,'--screenshot',shot,'--frames',frame,'--no-ui','--size','%dx%d'%(W,H),'--background','0,0,0','--modelview',','.join('%.6f'%v for v in mv.flatten())],capture_output=True)
print(r.stdout.decode('utf-8','replace').strip().splitlines()[-1])
N=Image.open(shot).convert('RGB')
assert N.size==R.size,(N.size,R.size)
r_=np.asarray(R).astype(np.int32); n_=np.asarray(N).astype(np.int32)
# 新しい窓の「モデルが写っている画素」を基準に、ずれ（カメラ追従の差）を探す
nm=(n_.sum(2)>24)
best=None
rb=(r_.sum(2)>24)
for dy in range(-40,41,2):
    for dx in range(-60,61,2):
        sh=np.roll(np.roll(nm,dy,0),dx,1)
        d=np.abs(np.roll(np.roll(n_,dy,0),dx,1)-r_).sum(2)[sh].mean()
        if best is None or d<best[0]: best=(d,dx,dy)
_,dx,dy=best
for ddy in range(dy-2,dy+3):
    for ddx in range(dx-2,dx+3):
        sh=np.roll(np.roll(nm,ddy,0),ddx,1)
        d=np.abs(np.roll(np.roll(n_,ddy,0),ddx,1)-r_).sum(2)[sh].mean()
        if d<best[0]: best=(d,ddx,ddy)
_,dx,dy=best
print('shift dx=%d dy=%d'%(dx,dy))
ns=np.roll(np.roll(n_,dy,0),dx,1); ms=np.roll(np.roll(nm,dy,0),dx,1)
# 輪郭の近くは外す（本家には輪郭線がある）: マスクを 4 画素ぶん縮める
mi=Image.fromarray((ms*255).astype(np.uint8)).filter(ImageFilter.MinFilter(9))
inner=np.asarray(mi)>0
diff=np.abs(ns-r_)
d=diff[inner]
print('pixels compared: %d'%inner.sum())
print('abs diff per channel  mean R %.1f G %.1f B %.1f   median %.0f %.0f %.0f   p90 %.0f %.0f %.0f'%(*d.mean(0),*np.median(d,0),*np.percentile(d,90,0)))
print('mean colour  ref R %.1f G %.1f B %.1f   new R %.1f G %.1f B %.1f'%(*r_[inner].mean(0),*ns[inner].mean(0)))
for t in (8,16,32,64): print('  pixels with max-channel diff > %2d: %.1f%%'%(t,100*(d.max(1)>t).mean()))
Image.fromarray(ns.astype(np.uint8)).save(os.path.join(out,'new_aligned.png'))
vis=np.clip(diff*4,0,255).astype(np.uint8); vis[~inner]=0
Image.fromarray(vis).save(os.path.join(out,'diff_x4.png'))
# 並べた絵（左: 本家、右: 新しい窓）。モデルの周りだけ
ys,xs=np.where(ms); x0,x1,y0,y1=max(xs.min()-20,0),min(xs.max()+20,W),max(ys.min()-20,0),min(ys.max()+20,H)
side=Image.new('RGB',((x1-x0)*3,y1-y0))
side.paste(R.crop((x0,y0,x1,y1)),(0,0)); side.paste(Image.fromarray(ns.astype(np.uint8)).crop((x0,y0,x1,y1)),(x1-x0,0)); side.paste(Image.fromarray(vis).crop((x0,y0,x1,y1)),(2*(x1-x0),0))
side.save(os.path.join(out,'side.png')); print('side',side.size)
