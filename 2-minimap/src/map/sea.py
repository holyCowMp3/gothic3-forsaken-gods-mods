# smooths the stepped border between the sea surface and the empty area outside the world
import numpy as np
from PIL import Image,ImageFilter
Image.MAX_IMAGE_PIXELS=None
a=np.array(Image.open('map8k.png').convert('RGB')); V=np.array([38,58,74]); W=np.array([52,92,118])
v=(a==V).all(2); s=(a==W).all(2); w=v|s; n=16; h=a.shape[0]//n
f=lambda m:m.reshape(h,n,h,n).mean((1,3)).astype('f4')
g=lambda m,r:np.array(Image.fromarray((m*255).astype('u1')).filter(ImageFilter.GaussianBlur(r))).astype('f4')/255
S,A=f(s),f(w); q=np.zeros_like(S); d=np.zeros_like(S)
for r in (14,40): x,y=g(S,r),g(A,r); q+=x; d+=y
m=np.where(d>.02,q/np.maximum(d,.02),S); m=np.clip((m-.15)/.7,0,1); m=m*m*(3-2*m)
# keep inland water as it is: only pixels near the empty area change
near=np.clip(g(f(v),30)*12,0,1); m=1-(1-m)*near
M=np.array(Image.fromarray((m*255).astype('u1')).resize(a.shape[:2],Image.BICUBIC)).astype('f4')/255
rng=np.random.default_rng(1); M=M[w][:,None]
a[w]=np.clip(V+(W-V)*M+rng.random((len(M),1))-.0,0,255).astype('u1')
im=Image.fromarray(a); im.save('map8k_s.png',compress_level=1); im.resize((1000,1000),Image.LANCZOS).save('v_all_s.png')
