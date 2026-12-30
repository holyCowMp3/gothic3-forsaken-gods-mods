import pickle,re,struct,collections,numpy as np
from gen import table
S,Q,I,items=pickle.load(open('q.pkl','rb')); W=pickle.load(open('w.pkl','rb'))
f=[x for x in W if x.endswith('0419E5445AAD}.lrentdat')][0]; d=W[f]; t,N=table(d)
def mats(d,t):
    b=np.frombuffer(d,'u1',t); out=[]
    for o in range(4):
        a=np.frombuffer(d,'<f4',(t-o)//4,o); n=len(a)-16
        with np.errstate(all='ignore'):
            ok=(a[3:3+n]==0)&(a[7:7+n]==0)&(a[11:11+n]==0)&(a[15:15+n]==1)
            i=np.nonzero(ok)[0]
            r=[np.stack([a[i+k*4+j] for j in range(3)],1).astype(float) for k in range(3)]
            L=np.stack([(x*x).sum(1) for x in r],1); g=(L>1e-4).all(1)&(L<1e4).all(1)&(abs((r[0]*r[1]).sum(1))<1e-2*L[:,0])
        out+=[int(x)*4+o for x in i[g]]
    return sorted(out)
m=mats(d,t); print(len(m),m[:12])
for p in m[:6]+m[3000:3004]: print(p,d[p-40:p].hex(' '),'|',[round(x,1) for x in struct.unpack_from('<3f',d,p+48)])
