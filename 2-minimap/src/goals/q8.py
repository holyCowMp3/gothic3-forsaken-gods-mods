import pickle,re,struct,collections,bisect,sys
from gen import table
exec(open('q4.py').read().split("def mats")[0].split("f=[x")[0]); exec("def mats"+open('q4.py').read().split("def mats")[1].split("m=mats(d,t); print")[0])
E,NT,Tn=pickle.load(open('e.pkl','rb'))
Tf={f.rsplit('/',1)[-1]:d for f,d in W.items() if f.startswith('Templates') and f.endswith('.tple') and '_deleted' not in f and f.rsplit('/',1)[-1] in Tn}
G={}   # template file -> (name, id)
for f,d in Tf.items():
    N,t=Tn[f]; m=mats(d,t)
    for p in m:
        i,=struct.unpack_from('<H',d,p-2)
        if 0<i<len(N) and d[p-5:p-2]==b'\1\0\0' and d[p-22:p-18]==b'\0\0\0\0': G[f]=(N[i],d[p-38:p-22])
print(len(Tf),len(G),G.get('Story Items_It_Key_Kazus.tple'))
byname=collections.defaultdict(list)
for f,(n,g) in G.items(): byname[n].append((f,g))
raw={f:d for f,d in W.items() if f in E}
def world(g):
    r=[]
    for f,d in raw.items():
        k=d.find(g)
        while k>=0:
            st=[x[2] for x in E[f]]; j=bisect.bisect_right(st,k+60)-1
            if j>=0: r.append((E[f][j][0],tuple(round(v) for v in E[f][j][1])))
            k=d.find(g,k+1)
    return r
def named(ts):  # entities whose record names this treasure set
    r=[]
    for f,N in NT.items():
        if ts in N and f in raw:
            b=struct.pack('<H',N.index(ts)); d=raw[f]; st=[x[2] for x in E[f]]
            for m in re.finditer(rb'\x02\x00\x00\x00'+re.escape(b),d): 
                j=bisect.bisect_right(st,m.start())-1
                if j>=0: r.append((E[f][j][0],tuple(round(v) for v in E[f][j][1])))
    return r
def holders(item):
    out=collections.OrderedDict()
    for f0,g in byname.get(item,[]):
        for w in world(g): 
            if w[0]!=item: out[w]='direct'
        for f,d in Tf.items():
            if f!=f0 and g in d:
                n=G.get(f,(f,b''))
                if f.startswith('TreasureSets') or n[0].startswith('TS_'):
                    for f2,(N2,t2) in Tn.items():
                        if n[0] in N2 and f2 in G and f2!=f:
                            for w in world(G[f2][1]): out[w]=n[0]+' via '+f2
                            out[('T:'+G[f2][0],0)]=n[0]
                    for w in named(n[0]): out[w]=n[0]
                elif n[1]:
                    out[('T:'+n[0],0)]='template'
                    for w in world(n[1]): out[w]='via '+f
    return out
if __name__=='__main__':
    al=collections.defaultdict(list)
    for f,e in E.items():
        for n,p,a,b in e: al[n].append(tuple(round(x) for x in p))
    for i in sorted(set(items)|{'It_Amulet_Eberhard'}):
        h=holders(i); print('==',i,'lying:',len(al[i]),al[i][:2],'held by',len(h))
        for k,v in list(h.items())[:9]: print('    ',k,v[:70])
