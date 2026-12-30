import re,struct,pickle,sys,os
G=os.environ["GAME"].rstrip("/")+"/"
class Mod: pass
def load(name):
    pk=f'{name}.pkl'
    if os.path.exists(pk):
        m=Mod(); m.__dict__=pickle.load(open(pk,'rb')); return m
    m=Mod(); m.name=name; fn=G+name+'.dll'
    if name=='PhysXLoader': raise 1
    d=open(fn,'rb').read(); pe=struct.unpack_from('<I',d,60)[0]
    m.stamp=struct.unpack_from('<I',d,pe+8)[0]; m.base=struct.unpack_from('<I',d,pe+24+28)[0]; m.size=struct.unpack_from('<I',d,pe+24+56)[0]
    ns=struct.unpack_from('<H',d,pe+6)[0]; oh=struct.unpack_from('<H',d,pe+20)[0]
    sec=[(d[pe+24+oh+40*i:pe+24+oh+40*i+8].rstrip(b'\0').decode(),)+struct.unpack_from('<IIII',d,pe+24+oh+40*i+8) for i in range(ns)]
    img=bytearray(m.size)
    for n,vs,va,rs,ro in sec: img[va:va+min(rs,vs or rs)]=d[ro:ro+min(rs,vs or rs)]
    m.img=bytes(img)
    rr,rs=struct.unpack_from('<II',d,pe+24+96+5*8); rel=set(); o=rr
    while o<rr+rs:
        pg,bs=struct.unpack_from('<II',m.img,o)
        if not bs: break
        for k in range((bs-8)//2):
            e=struct.unpack_from('<H',m.img,o+8+2*k)[0]
            if e>>12==3: rel.add(pg+(e&0xfff))
        o+=bs
    m.rel=rel
    imp={}; o=struct.unpack_from('<I',d,pe+24+96+8)[0]
    cs=lambda r:m.img[r:m.img.index(b'\0',r)].decode('latin1')
    while True:
        ilt,_,_,nm,iat=struct.unpack_from('<IIIII',m.img,o)
        if not nm: break
        i=0
        while True:
            v=struct.unpack_from('<I',m.img,(ilt or iat)+4*i)[0]
            if not v: break
            imp[iat+4*i]=(cs(nm),'#%d'%(v&0xffff) if v>>31 else cs(v+2)); i+=1
        o+=20
    m.imp=imp; exp={}
    er=struct.unpack_from('<I',d,pe+24+96)[0]
    if er:
        nn,af,an,ao=struct.unpack_from('<IIII',m.img,er+24)
        for i in range(nn):
            exp.setdefault(struct.unpack_from('<I',m.img,af+4*struct.unpack_from('<H',m.img,ao+2*i)[0])[0],[]).append(cs(struct.unpack_from('<I',m.img,an+4*i)[0]))
    m.exp=exp; ins={}; starts=[]; prev=True
    rx=re.compile(r'\s*([0-9a-f]+): ((?:[0-9a-f]{2}[ \t])+)\s*(.*)$')
    for l in open(name+'.raw',errors='replace'):
        g=rx.match(l)
        if not g: continue
        a=int(g[1],16)-m.base; t=re.sub(r'\s+',' ',re.sub(r'<[^>]*>','',g[3])).strip()
        if t.startswith('int3'): prev=True; continue
        if prev: starts.append(a)
        prev=False; ins[a]=(bytes.fromhex(g[2].replace(' ','')),t)
    if name=='fmodex': # aligned with nops, not int3: take call targets and code addresses kept in tables
        S=set(starts)
        for a,(b,x) in ins.items():
            if b[0]==0xe8 and len(b)==5:
                y=a+5+struct.unpack('<i',b[1:])[0]
                if y in ins: S.add(y)
        for r in m.rel:
            v=struct.unpack_from('<I',m.img,r)[0]-m.base
            if v in ins and r not in ins and v%16==0: S.add(v)
        starts=sorted(S)
    m.ins=ins; m.starts=starts; pickle.dump(m.__dict__,open(pk,'wb')); return m
if __name__=='__main__':
    for n in sys.argv[1:]:
        m=load(n); print(n,hex(m.base),hex(m.stamp),len(m.ins),len(m.starts),len(m.rel),len(m.imp),len(m.exp))
