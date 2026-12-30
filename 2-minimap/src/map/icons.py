# 1024x1024 BGRA atlas: still rims (0,0,512,512); turning bezel (512,0,512,512); 128 px cells from y=512: arrow, goal, person
import numpy as np,struct,sys
from PIL import Image,ImageDraw,ImageFont,ImageFilter
S=4; n=512*S; C=n/2; yy,xx=np.mgrid[0:n,0:n].astype('f4'); dx=(xx-C+.5)/S; dy=(yy-C+.5)/S; r=np.hypot(dx,dy); th=np.arctan2(dx,-dy)
rng=np.random.default_rng(3); noise=np.array(Image.fromarray((rng.random((256,256))*255).astype('u1')).resize((n,n),Image.BICUBIC)).astype('f4')/255-.5
R0,R1,R2,R3=190,199,235,246      # inner rim R0..R1, dark band R1..R2, outer rim R2..R3
a=np.zeros((n,n,4),'f4')
def cov(m): return np.clip(m*S+.5,0,1)
def over(c,m):
    m=m[...,None]; al=a[...,3:]; na=m+al*(1-m); a[...,:3]=np.where(na>0,(c*m+a[...,:3]*al*(1-m))/np.maximum(na,1e-6),0); a[...,3:]=na
def torus(r0,r1):
    t=np.clip((r-(r0+r1)/2)/((r1-r0)/2),-1,1); nz=np.sqrt(np.maximum(1-t*t,0)); nx=dx/np.maximum(r,1)*t; ny=dy/np.maximum(r,1)*t
    d=np.clip(nx*-.5+ny*-.62+nz*.6,0,1); sp=np.clip(nx*-.36+ny*-.45+nz*.82,0,1)**26
    base=np.array([150,112,54.],'f4'); c=base*(.28+1.05*d+.10*noise)[...,None]+np.array([255,232,170.],'f4')*(sp*.75)[...,None]
    over(np.clip(c,0,255),cov(np.minimum(r-r0,r1-r)))
v=np.clip((r-150)/40,0,1)**2*.5; a[...,3]=np.where(r<R0+4,v,0)                      # soft shade on the map edge
over(np.array([12,9,6.],'f4')*np.ones((n,n,1),'f4'),cov(np.minimum(r-(R0-2),R3+3-r)))    # dark outline
band=np.array([46,40,34.],'f4')*(.75+.5*np.clip(-(dx+dy)/330+.5,0,1)+.35*noise)[...,None]; over(band,cov(np.minimum(r-R1+1,R2+1-r)))
sh=np.clip(1-np.minimum(r-R1,R2-r)/6,0,1)*.55*((r>R1)&(r<R2)); over(np.zeros((n,n,3),'f4'),sh)
torus(R0,R1); torus(R2,R3)
rims=Image.fromarray(np.clip(np.dstack([a[...,:3],a[...,3]*255]),0,255).astype('u1'))
# turning part
T=Image.new('L',(n,n),0); D=ImageDraw.Draw(T); F=ImageFont.truetype(sys.argv[1],int(float(sys.argv[2])*S)); M=(R1+R2)/2
for k in range(72):
    g=np.radians(k*5); q=k%18
    if min(q,18-q)<2: continue
    l,w=(9,1.5) if k%9==0 else (6,1.1) if k%2==0 else (3,.8)
    p=lambda R,o:(C+(np.sin(g)*R+np.cos(g)*o)*S,C+(-np.cos(g)*R+np.sin(g)*o)*S)
    if k%9==0: D.polygon([p(M+9,0),p(M,5),p(M-9,0),p(M,-5)],fill=255)
    else: D.polygon([p(R2-2,-w),p(R2-2,w),p(R2-2-l*1.3,w),p(R2-2-l*1.3,-w)],fill=255)
L=Image.new('L',(n,n),0); N=Image.new('L',(n,n),0)
for i,ch in enumerate('NESW'):
    c=Image.new('L',(n,n),0); ImageDraw.Draw(c).text((C,C-M*S),ch,font=F,fill=255,anchor='mm',stroke_width=int(1.0*S),stroke_fill=255); c=c.rotate(-90*i,Image.BICUBIC)
    (N if i==0 else L).paste(255,(0,0),c)
P=Image.new('L',(n,n),0); d=ImageDraw.Draw(P); pt=lambda x,y:(C+x*S,C+y*S)
d.polygon([pt(0,-255),pt(15,-R2+3),pt(0,-R2-3),pt(-15,-R2+3)],fill=255)           # north point outside
d.polygon([pt(0,-R0+20),pt(9,-R1+1),pt(-9,-R1+1)],fill=255)                          # and inside
def emboss(mask,base,hi):
    m=np.array(mask).astype('f4')/255; b=np.array(mask.filter(ImageFilter.GaussianBlur(1.1*S))).astype('f4')/255; gy,gx=np.gradient(b); lit=np.clip(.95-(gx+gy)*S*2.6,.35,1.7)[...,None]
    o=np.array(mask.filter(ImageFilter.MaxFilter(2*S*2//2*1+1))).astype('f4')/255; o=np.array(Image.fromarray((o*255).astype('u1')).filter(ImageFilter.GaussianBlur(.6*S))).astype('f4')/255
    over(np.array([10,7,4.],'f4')*np.ones((n,n,1),'f4'),np.clip(o,0,1)*.95); over(np.clip(np.array(base,'f4')*lit,0,255),m)
a=np.zeros((n,n,4),'f4'); emboss(T,(176,140,82),0); emboss(L,(236,212,158),0); emboss(P,(214,58,34),0); emboss(N,(244,84,52),0)
bez=Image.fromarray(np.clip(np.dstack([a[...,:3],a[...,3]*255]),0,255).astype('u1'))
def down(im,s):
    q=np.array(im).astype('f4'); q[...,:3]*=q[...,3:]/255; h=q.shape[0]//S; q=q.reshape(h,S,h,S,4).mean((1,3)); al=np.maximum(q[...,3:],1)/255; q[...,:3]/=al; return Image.fromarray(np.clip(q,0,255).astype('u1'))
A=Image.new('RGBA',(1024,1024),(0,0,0,0)); A.paste(down(rims,S),(0,0)); A.paste(down(bez,S),(512,0))
def cell(i,f):
    im=Image.new('RGBA',(128*S,128*S),(0,0,0,0)); f(ImageDraw.Draw(im),S); A.paste(down(im,S),(128*i,512))
Q=lambda p:[(x*S,y*S) for x,y in p]
def arrow(d,s):
    d.polygon(Q([(64,4),(108,118),(64,94),(20,118)]),fill=(20,12,6,255)); d.polygon(Q([(64,20),(64,84),(31,106)]),fill=(255,246,220,255)); d.polygon(Q([(64,20),(97,106),(64,84)]),fill=(206,176,120,255))
def goal(d,s):
    d.ellipse([8*s,8*s,120*s,120*s],fill=(24,16,6,255)); d.ellipse([15*s,15*s,113*s,113*s],fill=(255,190,40,255)); d.polygon(Q([(54,28),(74,28),(70,74),(58,74)]),fill=(40,22,4,255)); d.ellipse([54*s,81*s,74*s,101*s],fill=(40,22,4,255))
def back(d,s):
    d.ellipse([8*s,8*s,120*s,120*s],fill=(6,18,26,255)); d.ellipse([15*s,15*s,113*s,113*s],fill=(110,205,235,255)); d.ellipse([47*s,28*s,81*s,62*s],fill=(6,30,44,255)); d.pieslice([33*s,66*s,95*s,128*s],180,360,fill=(6,30,44,255))
def town(d,s):
    p=[(22,108),(22,46),(30,46),(30,56),(40,56),(40,46),(48,46),(48,62),(54,62),(54,24),(62,24),(62,34),(70,34),(70,24),(78,24),(78,62),(84,62),(84,46),(92,46),(92,56),(102,56),(102,46),(110,46),(110,108)]
    c=Q(p); d.line(c+[c[0]],fill=(16,11,6,255),width=14*s,joint='curve'); d.polygon(c,fill=(232,212,166,255)); d.pieslice([52*s,74*s,80*s,130*s],180,360,fill=(16,11,6,255)); d.rectangle([20*s,109*s,112*s,128*s],fill=(0,0,0,0)); d.rectangle([20*s,105*s,112*s,111*s],fill=(16,11,6,255))
def ring(d,s): d.ellipse([4*s,4*s,124*s,124*s],outline=(16,11,6,255),width=13*s); d.ellipse([7*s,7*s,121*s,121*s],outline=(255,236,170,255),width=7*s)
def white(d,s): d.rectangle([0,0,128*s,128*s],fill=(255,255,255,255))
for i,f in enumerate((arrow,goal,back,town,ring,white)): cell(i,f)
A.paste(Image.open('cursor.png').convert('RGBA'),(768,512))   # the game's own cursor
A.save('atlas.png'); b=np.array(A)[...,[2,1,0,3]]
open('atlas.head','wb').write(struct.pack('<4sIfff3I',b'G3MM',8192,-135000.,160000.,256000./8192,1024,1024,0)+b.tobytes())
# preview on the map at the texture's size and at the size on the player's screen
W=Image.open('crop_a.png').crop((200,200,712,712)).convert('RGBA'); w=np.array(W); w[...,3]=np.where(np.hypot(*(np.mgrid[0:512,0:512]-255.5))<R0+4,255,0); W=Image.fromarray(w)
W.alpha_composite(A.crop((0,0,512,512))); W.alpha_composite(A.crop((512,0,1024,512)).rotate(-25,Image.BICUBIC)); W.alpha_composite(A.crop((0,512,128,640)).resize((58,58),Image.LANCZOS),(227,227))
o=Image.new('RGBA',(900,512),(86,104,58,255)); o.alpha_composite(W); o.alpha_composite(W.resize((302,302),Image.LANCZOS),(560,105)); o.save('pv.png')
