import re,struct,dis,xl
class ESP:
    """how many argument bytes each call with an unknown target removes from the stack"""
    def __init__(s,X,MODS,oth=None): s.oth={} if oth is None else oth; s.imc={}; s.X=X; s.m=X.m; s.MODS=MODS; s.pop={}; s.N={}; s.done=set()
    def clean(s,x):
        # bytes removed by a known function = operand of its first reachable ret
        if x in s.pop: return s.pop[x]
        s.pop[x]=0; seen=set(); W=[x]; r=None; m=s.m
        while W and r is None and len(seen)<6000:
            a=W.pop()
            while a in m.ins and a not in seen:
                seen.add(a); b,t=m.ins[a]
                if t.startswith('ret'): g=re.search(r'0x([0-9a-f]+)|(\d+)$',t); r=(struct.unpack('<H',b[1:3])[0] if b[0]==0xc2 else 0); break
                y=s.X.tgt(a,b) if b[0]!=0xe8 else None
                if t.startswith('jmp'):
                    if y is None: break
                    a=y; continue
                if y is not None: W.append(y)
                a+=len(b)
        s.pop[x]=r or 0; return s.pop[x]
    def known(s,a):
        b,t=s.m.ins[a]
        if b[0]==0xe8:
            y=s.X.tgt(a,b); t=s.m.ins.get(y,(b'',''))[1]
            if not t.startswith('jmp dword ptr [0x'): return s.clean(y)
            t='call'+t[3:]
        g=re.match(r'call dword ptr \[0x([0-9a-f]+)\]$',t)
        if g:
            i=s.m.imp.get(int(g[1],16)-s.m.base)
            if i:
                for nm,x in s.MODS.items():
                    E=s.oth.get(nm) or s.oth.setdefault(nm,ESP(x,s.MODS,s.oth))
                    if E.m.name.lower()+'.dll'==i[0].lower():
                        if not hasattr(E,'byname'): E.byname={q:rva for rva,n in E.m.exp.items() for q in n}
                        if i[1] in E.byname: return E.clean(E.byname[i[1]])
        return None
    def run(s,start):
        if start in s.done: return []
        s.done.add(start); m=s.m; S={}; W=[(start,({},0),None)]; eqs=[]; hint={}; order=[]; subs=set(); cnt=0
        add=lambda d,k:(d[0],d[1]+k)
        def eq(p,q):
            c=dict(p[0]); 
            for k,v in q[0].items(): c[k]=c.get(k,0)-v
            c={k:v for k,v in c.items() if v}; k=q[1]-p[1]
            if c: eqs.append((c,k))
        while W:
            a,d,bp=W.pop(); psh=0
            while a in m.ins:
                if a in S:
                    if d and S[a]: eq(d,S[a])
                    break
                S[a]=d; cnt+=1
                if cnt>20000: return []
                b,t=m.ins[a]; nx=a+len(b); o=t.split()[0]
                if o=='push': d=d and add(d,4); psh+=4
                elif o=='pop': d=d and add(d,-4); psh=max(0,psh-4)
                elif re.match(r'(sub|add) esp, (0x)?[0-9a-f-]+$',t):
                    v=int(t.split(', ')[1],0); d=d and add(d,v if o=='sub' else -v); psh=0
                elif t=='mov ebp, esp': bp=d
                elif t=='mov esp, ebp': d=bp; psh=0
                elif t=='leave': d=bp and add(bp,-4); psh=0
                elif re.match(r'lea esp, \[ebp - ',t): d=bp and add(bp,int(t.split('- ')[1][:-1],0)); psh=0
                elif re.match(r'lea esp, \[ebp\]',t): d=bp
                elif re.match(r'(and|add|sub|mov|lea) esp',t): d=None
                elif o=='call':
                    if b[0]==0xe8: subs.add(s.X.tgt(a,b))
                    n=s.known(a)
                    if n is None:
                        n2=m.ins.get(nx,(b'',''))[1]
                        if re.match('add esp, ',n2) and int(n2.split(', ')[1],0)<=max(psh,4) or n2=='pop ecx' and psh: n=0; hint[nx]=0; order.append(nx); s.N[nx]=0
                    if n is None:
                        hint[nx]=psh; order.append(nx)
                        if d: c=dict(d[0]); c[nx]=c.get(nx,0)-1; d=(c,d[1])
                        psh=0
                    else: d=d and add(d,-n); psh=max(0,psh-n)
                elif o.startswith('ret'):
                    if d: eq(d,({},0))
                    break
                y=s.X.tgt(a,b) if o!='call' else None
                if o=='jmp':
                    if y is None: break
                    if y in m.ins and s.X.bounds(y)[0]!=s.X.bounds(start)[0]: subs.add(y); break
                    a=y; psh=0; continue
                if y is not None: W.append((y,d,bp))
                a=nx
        val={k:0 for k in order if s.N.get(k)==0}
        def prop():
            ch=True
            while ch:
                ch=False
                for c,k in eqs:
                    u=[v for v in c if v not in val]
                    if len(u)==1:
                        r=k-sum(c[v]*val[v] for v in c if v in val)
                        if r%c[u[0]]==0 and 0<=r//c[u[0]]<=80: val[u[0]]=r//c[u[0]]; ch=True
        prop()
        for v in order:
            if v not in val: val[v]=hint[v]; prop()
        s.N.update(val); return [x for x in subs if x in m.ins]
    def reach(s,start,depth):
        F=[start]
        for _ in range(depth): F=[y for x in F for y in s.run(x)]
