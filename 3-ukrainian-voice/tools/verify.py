"""Reads a built layer back like the game does and compares it with the originals: verify.py build/X.m00"""
import sys,io,json,struct,collections,os
sys.dont_write_bytecode=True;sys.path.insert(0,'.')
import pak,numpy as np,soundfile as sf
from build import loud
f=os.path.abspath(sys.argv[1]);D=pak.D;O=pak.Pak('Speech_English.pak');Q=pak.Pak('Speech_English.p00');pak.D='';N=pak.Pak(f);pak.D=D
info=json.load(open(f[:-4]+'.json'));C=collections.Counter();rel=[];diff=[];mid=[]
print('files',len(N.files),'tail',N.d[N.p:].hex(),'offsets',N.off,'size',os.path.getsize(f))
end=48
for o,c in sorted((v[0],v[1]) for v in N.files.values()): assert o==end;end=o+c
assert end==N.off[0]
step=max(1,len(N.files)//3000)
for k,n in enumerate(N.files):
    d=N.get(n);C['in original' if n in O.files or n in Q.files else 'new name']+=1
    if n.endswith('.xlip'):
        z,=struct.unpack_from('<I',d,10);m,=struct.unpack_from('<I',d,16);E=[struct.unpack_from('<fI',d,20+8*i) for i in range(m)]
        ok=z==len(d)-9 and len(d)==29+8*m and all(1<=i<=13 for _,i in E) and all(a[0]<=b[0] for a,b in zip(E,E[1:])) and E[-1][1]==1;C['xlip ok' if ok else 'xlip BAD']+=1
    elif k%step==0:
        x,r=sf.read(io.BytesIO(d),dtype='float32');C['audio ok' if r==44100 and x.ndim==1 and np.isfinite(x).all() and np.abs(x).max()>.003 else 'audio BAD']+=1
g=[v for v in info.values() if v['had'] and v['lo'] and v['lo']>.004];db=[20*np.log10(v['loud']/v['target']) for v in g]
print(dict(C));print('loudness against original dB: mean %.2f, worst %.1f %.1f, off by >3 dB: %d of %d'%(np.mean(db),min(db),max(db),sum(abs(np.array(db))>3),len(db)));print('lines without voice in the original',sum(not v['had'] for v in info.values()))
def fmt(b): i=b.find(b'fmt ');return b[:4],b[i:i+28].hex(),b[i+28:i+52]
for n in [n for n in N.files if n.endswith('.wav')][:2]: print('wav new ',fmt(N.get(n)));print('wav orig',fmt((Q if n in Q.files else O).get(n)))
for n in [n for n in N.files if n.endswith('.ogg')][:1]: print('ogg new ',N.get(n)[:60].hex());print('ogg orig',(Q if n in Q.files else O).get(n)[:60].hex())
