# renders the world in 16 tiles at double resolution, shades it, adds trees and writes map8k.png
import subprocess,numpy as np,os,struct
from PIL import Image,ImageFilter
from concurrent.futures import ThreadPoolExecutor
X0,Z1,S,N=-135000.,160000.,256000.,8192
T=4; n=N//T; u=S/N; pad=8
tr=np.fromfile('trees.bin','<f4').reshape(-1,5)
def tile(a):
    tx,ty=a; m=(n+2*pad)*2; x0=X0+(tx*n-pad)*u; z1=Z1-(ty*n-pad)*u; f=f't{tx}{ty}'
    subprocess.run(['./topdown',str(x0),str(z1),str(u/2),str(m),str(m),f],check=True)
    z=np.fromfile(f+'.z','<f4').reshape(m,m); c=np.fromfile(f+'.c','u1').reshape(m,m,4); nn=np.fromfile(f+'.n','<f4').reshape(m,m,3)
    for e in 'zcn': os.remove(f+'.'+e)
    void=z<-1e8; sh=.42+.95*np.clip(nn[...,0]*-.5+nn[...,1]*.70+nn[...,2]*.5,0,1)
    col=c[...,:3].astype('f4'); g=col.mean(-1,keepdims=True); col=g+(col-g)*1.35
    im=col*sh[...,None]*1.75
    zz=np.where(void,0,z); hi=np.clip((zz-9000)/22000,0,1)[...,None]; im=im*(1-.25*hi)+np.array([205,200,190.])*.25*hi
    w=c[...,3]==1; im[w]=(52,92,118); im[void]=(38,58,74)
    im=np.clip(im,0,255); im=im.reshape(m//2,2,m//2,2,3).mean((1,3)); zl=zz[::2,::2]
    M=m//2; yy,xx=np.mgrid[0:M,0:M]
    # trees: soft round crowns with a small shadow, lowest first
    q=tr[(tr[:,0]>x0-900)&(tr[:,0]<x0+M*u+900)&(tr[:,2]<z1+900)&(tr[:,2]>z1-M*u-900)]; q=q[np.argsort(q[:,1])]
    for x,y,zc,r,k in q:
        cx=(x-x0)/u; cy=(z1-zc)/u; R=max(2.2,r/u*.8); b=int(R+4)
        l,t=int(cx)-b,int(cy)-b; l0,t0,r0,b0=max(l,0),max(t,0),min(l+2*b+1,M),min(t+2*b+1,M)
        if l0>=r0 or t0>=b0: continue
        X=xx[t0:b0,l0:r0]+.5-cx; Y=yy[t0:b0,l0:r0]+.5-cy
        s=np.clip(R+.5-np.hypot(X-R*.3,Y-R*.3),0,1)*.4; P=im[t0:b0,l0:r0]; P*=(1-s)[...,None]
        d=np.hypot(X,Y); a=np.clip(R+.5-d,0,1)[...,None]; lit=np.clip(1-(X+Y)/(R*2.6),.55,1.45)[...,None]
        base=np.array([44,70,44.] if k else [66,88,42.]); P*=1-a; P+=a*base*lit
    return tx,ty,np.clip(im[pad:-pad,pad:-pad],0,255).astype('u1')
out=np.zeros((N,N,3),'u1')
with ThreadPoolExecutor(5) as ex:
    for tx,ty,im in ex.map(tile,[(x,y) for y in range(T) for x in range(T)]): out[ty*n:(ty+1)*n,tx*n:(tx+1)*n]=im
im=Image.fromarray(out); im.save('map8k.png',compress_level=1); im.resize((1400,1400),Image.LANCZOS).save('all.png')
def px(x,z): return int((x-X0)/u),int((Z1-z)/u)
for nme,(x,z) in {'a':(12000,20000),'b':(-37000,75000)}.items():
    a,b=px(x,z); im.crop((a-450,b-450,a+450,b+450)).save(f'crop_{nme}.png')
