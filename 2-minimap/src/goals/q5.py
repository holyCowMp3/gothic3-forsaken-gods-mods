import pickle,re,struct,collections
from gen import table
exec(open('q4.py').read().split("m=mats(d,t); print")[0])
BAD=[]
def ents(d):
    if d[:8]!=b'GENOMFLE': return []
    try: t,N=table(d)
    except Exception: BAD.append(len(d)); return []
    m=mats(d,t); R=[]
    for p in m:
        if p+128>t or d[p+64+12:p+64+16]!=b'\0\0\0\0' : continue
        i,=struct.unpack_from('<H',d,p-2)
        if i<len(N) and d[p-6:p-2]==b'\0\0\0\0' and struct.unpack_from('<f',d,p+124)[0]==1: R.append((p,N[i],struct.unpack_from('<3f',d,p+64+48)))
    return [(n,pos,p,R[k+1][0] if k+1<len(R) else t) for k,(p,n,pos) in enumerate(R)]
E={}; NT={}
for f,d in W.items():
    if f.endswith('.lrentdat') or f.endswith('.node'):
        e=ents(d)
        if e: E[f]=e; NT[f]=table(d)[1]
print({f.rsplit('/',1)[-1][:40]:len(e) for f,e in E.items() if f.endswith('lrentdat')})
# templates: treasure sets and what is inside; item template ids
Tn={}
for f,d in W.items():
    if f.startswith('Templates') and f.endswith('.tple') and d[:8]==b'GENOMFLE' and '_deleted' not in f:
        try: t,N=table(d)
        except Exception: BAD.append(f); continue
        g=d.find(b'GENOMETP'); n=struct.unpack_from('<I',d,g+8)[0] if g>0 else 0
        Tn[f.rsplit('/',1)[-1]]=(N,d,t)
pickle.dump((E,NT,{k:(v[0],v[2]) for k,v in Tn.items()}),open('e.pkl','wb'))
al=collections.defaultdict(list)
for f,e in E.items():
    for n,p,a,b in e: al[n].append((tuple(round(x) for x in p),f.rsplit('/',1)[-1][:28]))
print(sum(map(len,al.values())))
for i in items+['It_Amulet_Eberhard']:
    print(i,len(al[i]),al[i][:4],'TS:',[k[:60] for k,(N,d,t) in Tn.items() if i in N and 'reasure' in str(N[:30])][:4])
c=collections.Counter(n for n in al if re.search('chest|truhe|treasure',n,re.I)); print(len(c),list(c)[:40])

print('unreadable',len(BAD),BAD[:10])
