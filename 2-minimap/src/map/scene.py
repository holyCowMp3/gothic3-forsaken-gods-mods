# collects every placed mesh and tree of the world into scene.bin for topdown.c
import re,struct,collections,numpy as np
from pak import *; from gen import table
q=Pak('Projects_compiled.pak'); M=Pak('_compiledMesh.pak'); P0=Pak('_compiledMesh.p00')
mesh={n.rsplit('/',1)[-1].lower():(p,n) for p in (M,P0) for n in p.files if n.lower().endswith('.xcmsh') and p.files[n][2]}
lod={}
for n in M.files:
    if n.lower().endswith('.xlmsh') and M.files[n][2]:
        x=re.search(rb'[\w!]+\.xcmsh',M.get(n),re.I)
        if x:
            v=x.group(0).lower().decode()
            for k in range(3):
                if v[k:] in mesh: mesh[n.rsplit('/',1)[-1].lower()]=mesh[v[k:]]; break
MT=Pak('_compiledMaterial.pak'); mat={n.rsplit('/',1)[-1].lower():n for n in MT.files}
IM=Pak('_compiledImage.pak'); img={n.rsplit('/',1)[-1].lower():n for n in IM.files}
memo={}; bad=collections.Counter()
def color(m):
    if m in memo: return memo[m]
    r=None; n=mat.get(m.lower())
    if n:
        d=MT.get(n); N=table(d)[1] if d[:8]==b'GENOMFLE' else [x.decode('latin1') for x in re.findall(rb'[\w/ ]+\.(?:tga|jpg|bmp|dds)',d,re.I)]
        c=[x for x in N if x.lower().endswith('.tga')]; c=[x for x in c if 'diffuse' in x.lower() and 'detailmap' not in x.lower() and 'dirtmap' not in x.lower()] or c
        for x in c:
            f=img.get(x.rsplit('/',1)[-1].lower()[:-4]+'.ximg')
            if not f: continue
            d=IM.get(f); i=d.find(b'DXT',0,200)
            if i<0: bad['nodxt']+=1; continue
            five=d[i+3:i+4]!=b'1'; bs=16 if five else 8; a0=i+16; size,=struct.unpack_from('<I',d,i+8); nb=int(size*.74)//bs
            v=np.frombuffer(d,'u1',nb*bs,a0).reshape(nb,bs)[:,8 if five else 0:][:,:4].copy().view('<u2').astype(float).astype(int)
            if five: 
                al=np.frombuffer(d,'u1',nb*bs,a0).reshape(nb,bs)[:,:2].max(1)>100
                if al.sum()>10: v=v[al]
            r=tuple(int(x) for x in (((v>>11)*255/31).mean(),((v>>5&63)*255/63).mean(),((v&31)*255/31).mean())); break
    if r is None: bad['nocolor']+=1; bad[m]+=1
    memo[m]=r; return r
SZ={0:4,1:12,3:12,4:4,5:4,12:8}
def load(d):
    old=d[:8]!=b'GENOMFLE'; out=[]; done=0
    if old: bad['oldmesh']+=1; t=len(d); N=[]
    else: t,N=table(d)
    # sub-mesh: material index (u16), number of streams (u32), then the streams in any order
    for m in re.finditer(rb'(?s)(..)([\x02-\x10])\x00\x00\x00(?=[\x00-\x7f]\x00\x00\x00\x01\x00\x01)',d[:t]):
        if m.start()<done: continue
        mi,=struct.unpack('<H',m.group(1)); p=m.end(); pos=ix=None; k=m.group(2)[0]
        if old:
            x=re.search(rb'([\w!]+\.xshmat)$',d[max(0,m.start()-100):m.start()+2],re.I)
            if not x: continue
            mi=len(N); N.append(x.group(1).decode('latin1'))
        if mi>=len(N) or not N[mi].lower().endswith('.xshmat'): continue
        for j in range(k):
            if p+11>t: break
            ty,v,b,c=struct.unpack_from('<IHBI',d,p)
            if v!=1 or b!=1: bad['stream break']+=1; break
            p+=11; s=SZ.get(ty,None)
            if s is None:
                s=next((s for s in (8,12,16,4,6) if d[p+s*c+4:p+s*c+7]==b'\x01\x00\x01'),None)
                if s is None:
                    if j<k-1: bad['stream type %d'%ty]+=1
                    s=8
            if ty==1: pos=np.frombuffer(d,'<f4',3*c,p)
            if ty==0: ix=np.frombuffer(d,'<u4',c,p)
            p+=s*c
        done=p
        if pos is None: bad['nopos']+=1; continue
        if ix is None: ix=np.arange(len(pos)//3)
        ix=ix[:len(ix)//3*3]
        if len(ix)==0 or ix.max()*3+2>=len(pos): bad['idx']+=1; continue
        out.append((N[mi],pos,ix))
    if not out: bad['empty mesh']+=1
    return out
inst=collections.defaultdict(list); trees=[]; seen=set(); noent=0
for k in q.files:
    if not(k.startswith('G3_World_01') and k.endswith('.node')) or 'Lowpoly' in k or 'Depthmesh' in k: continue
    d=q.get(k)
    if d[:8]!=b'GENOMFLE': bad['oldnode '+k.rsplit('/',1)[-1]]+=1; continue
    t,N=table(d); E=[m.start() for m in re.finditer(rb'S\x00\x01\x00.{16}\x00{4}[\x00\x01]{7}',d[:t],re.S)]+[t]
    res={i for i,n in enumerate(N) if n.lower().endswith(('.xcmsh','.xlmsh','.spt'))}
    for a,b in zip(E,E[1:]):
        g=d[a+4:a+20]
        w=struct.unpack_from('<16f',d,a+0x2b+64)
        hit=[struct.unpack_from('<H',d,m.end())[0] for m in re.finditer(rb'\x1e\x00\x02\x00\x00\x00',d[a:b])] if 0 else [struct.unpack_from('<H',d,a+m.end())[0] for m in re.finditer(rb'\x1e\x00\x02\x00\x00\x00',d[a:b]) if a+m.end()+2<=t]
        f=[N[h] for h in hit if h in res]
        if not f: continue
        if g in seen: bad['dupe']+=1; continue
        seen.add(g); f=f[0]
        if f.lower().endswith('.spt'): trees.append((f,w))
        else: inst[f.lower()].append(w)
print('instances',sum(map(len,inst.values())),'meshes',len(inst),'trees',len(trees))
W=np.array([w for v in inst.values() for w in v]); print('translation range',W[:,12:15].min(0),W[:,12:15].max(0)); print('w row',np.unique(W[:,15])[:5])
skip=re.compile(r'depthmesh|lowpoly|_col\b|collision|dummy|skydome|_sky_|oceanmesh_low|border_.*_lod',re.I)
o=open('scene.bin','wb'); nt=0; miss=collections.Counter()
for f,ws in inst.items():
    if skip.search(f): bad['skipped '+f[:30]]+=len(ws); continue
    if f not in mesh: miss[f]+=len(ws); continue
    p,n=mesh[f]; ms=load(p.get(n)); L=[]
    for m,pos,ix in ms:
        c=color(m)
        l=m.lower()  # PATHCOL: roads and town ground are lifted so that they read well on a small map
        if c and re.search(r'path_|street|_road',l): c=(98,82,58)
        elif c and 'ground_city' in l: c=(72,63,50)
        if c is None and re.search('water',m,re.I): c=(40,70,85)
        if c is None or re.search(r'invisible|shadow|collision',m,re.I): continue
        kind=1 if re.search('water|ocean|sea_',m,re.I) else 2 if re.search('roof',m,re.I) else 3 if re.search('road|path|street',m,re.I) else 0
        L.append((c,kind,pos,ix)); nt+=len(ix)//3*len(ws)
    o.write(struct.pack('<II',len(L),len(ws)))
    for w in ws: o.write(struct.pack('<16f',*w))
    for c,kind,pos,ix in L: o.write(struct.pack('<4B2I',*c,kind,len(pos)//3,len(ix))+pos.tobytes()+ix.astype('<u4').tobytes())
o.close()
with open('trees.bin','wb') as o:
    for f,w in trees:
        s=re.search(r'_(XS|S|M|L|XL)_',f); r={'XS':90,'S':160,'M':260,'L':380,'XL':480}[s.group(1) if s else 'M']; o.write(struct.pack('<5f',w[12],w[13],w[14],r*max(.3,abs(w[5]))if 0 else r,1. if re.search('fir|pine|spruce',f,re.I) else 0.))
print('triangles',nt,'missing',sum(miss.values()),miss.most_common(8)); print('materials',len(memo)); print(bad.most_common(40)); print(collections.Counter(f for f,_ in trees).most_common(8))
water=[m for m in memo if re.search('water|ocean|sea_',m,re.I)]; print('water',water)
