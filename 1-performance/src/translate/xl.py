import re,struct,itertools
class Fail(Exception): pass
class Unknown(Exception):
    def __init__(s,a): s.a=a
FI=re.compile(r'^(mov|lea|push|pop|nop|xorps|andps|orps|cvt|movs|unpck|shufps|sqrtss|addss|subss|mulss|divss|minss|maxss|cdq|cwde|not |xchg|bswap|rep movs|movd|xmm)')
def fret(name):
    g=re.search(r'@@(?:[ABEFIJMNQRUV][A-D]|[CDKLSTY])([AEGIY])(.)',name)
    if not g: return None
    return 1 if g[2] in 'MNO' else 0
class X:
    def __init__(s,m):
        s.m=m; s.eff_memo={}; s.busy=set(); s.sqrt=set(); s.ftol=set(); s.ci={}
        import bisect; s.bis=bisect
        im=m.img
        for a in m.starts:
            b=im[a:a+24]
            if b[:4]==b'\x83\xec\x0c\xdd' and b[4:6]==b'\x14\x24' and b[6]==0xe8 and b[11]==0xe8:
                t=a+16+struct.unpack_from('<i',b,12)[0]; k=t;ok=False;n=0
                while k in m.ins and n<60:
                    if m.ins[k][1]=='fsqrt': ok=True;break
                    k+=len(m.ins[k][0]); n+=1
                s.ci[a]=(1,1)
                if ok: s.sqrt.add(a)
        # _ftol2 family can sit right after other code, so search by bytes
        for pat in (b'\x55\x8b\xec\x83\xec\x20\x83\xe4\xf0\xd9\xc0\xd9\x54\x24\x18\xdf\x7c\x24\x10',):
            i=-1
            while True:
                i=im.find(pat,i+1)
                if i<0: break
                s.ftol.add(i); 
                for r in m.rel: pass
        for g in re.finditer(rb'\x83\x3d....\x00\x74\x2d\x55\x8b\xec\x83\xec\x08\x83\xe4\xf8\xdd\x1c\x24\xf2\x0f\x2c\x04\x24\xc9\xc3',im,re.S): s.ftol.add(g.start())
    def tgt(s,a,b):
        n=len(b)
        if b[0] in(0xe8,0xe9): return a+n+struct.unpack('<i',b[1:5])[0]
        if b[0]==0xeb or 0x70<=b[0]<0x80: return a+n+struct.unpack('b',b[1:2])[0]
        if b[0]==0x0f and 0x80<=b[1]<0x90: return a+n+struct.unpack('<i',b[2:6])[0]
        return None
    def bounds(s,a):
        i=s.bis.bisect_right(s.m.starts,a)-1; return s.m.starts[i],(s.m.starts[i+1] if i+1<len(s.m.starts) else 1<<30)
    # ---- stack effect of calls: (in,out) or None
    def calleff(s,a):
        b,t=s.m.ins[a]
        if b[0]==0xe8:
            x=s.tgt(a,b); return s.eff(x)
        g=re.match(r'call dword ptr \[0x([0-9a-f]+)\]$',t)
        if g:
            iat=int(g[1],16)-s.m.base
            if iat in s.m.imp:
                dl,nm=s.m.imp[iat]; r=fret(nm)
                if r is None and not dl.lower().startswith(('kernel32','user32','advapi32','winmm','ole32')): return None
                return (0,r or 0)
        return None
    def eff(s,x):
        im=s.m.img
        if im[x:x+2]==b'\xff\x25': # jump to an imported C runtime function
            nm=s.m.imp.get(struct.unpack_from('<I',im,x+2)[0]-s.m.base,('',''))[1]
            if nm in('_ftol','_ftol2','_ftol2_sse'): return (1,0)
            if nm in('_CIsin','_CIcos','_CItan','_CIsqrt','_CIacos','_CIasin','_CIatan','_CIexp','_CIlog','_CIlog10'): return (1,1)
            if nm in('_CIpow','_CIatan2','_CIfmod'): return (2,1)
            if nm in('sqrt','sin','cos','tan','acos','asin','atan','atan2','pow','exp','log','log10','floor','ceil','fabs','fmod','ldexp'): return (0,1)
            if nm in('abs','memcpy','memset','memmove','malloc','free','rand','strlen','strcmp'): return (0,0)
            return None
        if im[x:x+2]==b'\x83\x3d' and im[x+6:x+8]==b'\x00\x74' and im[x+9+im[x+8]:x+15+im[x+8]]==b'\x83\xec\x0c\xdd\x14\x24': return (1,1) # _CIxxx with an SSE2 variant
        if x in s.ftol: return (1,0)
        if x in s.ci: return s.ci[x]
        if x in s.eff_memo: return s.eff_memo[x]
        if x in s.busy: return None
        if x in s.m.exp:
            r=[fret(n) for n in s.m.exp[x]]
            if r[0] is not None: s.eff_memo[x]=(0,r[0]); return s.eff_memo[x]
        s.busy.add(x); r=None
        try:
            for k in (0,1,2):
                try: an=s.solve(x,k); r=(k,an['ret'] or 0); break
                except Fail as e:
                    if 'underflow' not in str(e): break
        finally: s.busy.discard(x)
        s.eff_memo[x]=r; return r
    # ---- depth simulation
    def sim(s,start,nin,asm):
        m=s.m; lo,hi=s.bounds(start); D={start:nin}; W=[start]; rets=set(); lead={start}; mx=nin; unk={}
        while W:
            a=W.pop(); d=D[a]
            while True:
                if a not in m.ins: raise Fail('undecoded %x'%a)
                b,t=m.ins[a]; nx=a+len(b); op=t.split(' ')[0]; succ=None
                if b[0]==0x9b and len(b)==1: pass
                elif 0xd8<=b[0]<=0xdf:
                    d=s.fdepth(b,t,d); mx=max(mx,d[1]); d=d[0]
                elif op.startswith('call'):
                    e=s.calleff(a)
                    if e is None:
                        # never guess what a direct call does with values it can see on the x87 stack
                        if d>0 and (b[0]==0xe8 or 'ptr [0x' in t): raise Fail('unknown call %x with live x87 values'%a)
                        if a not in asm: raise Unknown(a)
                        unk[a]=d; e=(0,asm[a])
                    if d<e[0]: raise Fail('underflow call %x'%a)
                    d+=e[1]-e[0]; mx=max(mx,d)
                elif op.startswith('ret'): 
                    if d>1: raise Fail('ret depth %d'%d)
                    rets.add(d); break
                elif op=='jmp':
                    x=s.tgt(a,b)
                    if x is None: raise Fail('indirect jmp')
                    if not(lo<=x<hi):
                        e=s.eff(x)
                        if e is None: raise Fail('tail unknown')
                        if d!=e[0]: raise Fail('tail depth')
                        rets.add(e[1]); break
                    succ=[x]
                elif b[0]==0x0f and 0x80<=b[1]<0x90 or 0x70<=b[0]<0x80:
                    x=s.tgt(a,b)
                    if not(lo<=x<hi): raise Fail('jcc out')
                    succ=[x,nx]
                elif op in('loop','jecxz','loope','loopne','int','ud2','hlt','iretd','sysenter'): raise Fail(op)
                elif op=='emms' or re.search(r'\bmm[0-7]\b',t): raise Fail('mmx')
                elif b[0] in(0x64,0x65,0x2e,0x36,0x3e,0x26) and len(b)>1 and 0xd8<=b[1]<=0xdf: raise Fail('seg x87')
                if succ is None:
                    if nx in D:
                        if D[nx]!=d: raise Fail('join %x'%nx)
                        lead.add(nx); break
                    if nx in m.ins and D.get(nx) is None: D[nx]=d
                    a=nx; continue
                for x in succ:
                    lead.add(x)
                    if x in D:
                        if D[x]!=d: raise Fail('join %x'%x)
                    else: D[x]=d; W.append(x)
                break
        if len(rets)>1: raise Fail('ret mix')
        return dict(D=D,ret=(rets.pop() if rets else 0),lead=lead,mx=mx,unk=unk)
    def fdepth(s,b,t,d):
        o=b[0];r=b[1];g=(r>>3)&7;mem=r<0xc0
        def need(n):
            if d<n: raise Fail('underflow %s'%t)
        if mem:
            if o in(0xd8,0xdc,0xda,0xde): need(1); return (d-(g==3),d)
            if o==0xd9:
                if g==0: return (d+1,d+1)
                if g==2: need(1); return(d,d)
                if g==3: need(1); return(d-1,d)
                if g in(5,7): return(d,d)
                raise Fail(t)
            if o in(0xdb,0xdf):
                if g==0 or g==5: return(d+1,d+1)
                if g==2: need(1); return(d,d)
                if g in(1,3,7): need(1); return(d-1,d)
                raise Fail(t)
            if o==0xdd:
                if g==0: return(d+1,d+1)
                if g==2: need(1);return(d,d)
                if g in(1,3): need(1);return(d-1,d)
                raise Fail(t)
        i=r&7
        if o==0xd8: need(i+1); return(d-(g==3),d)
        if o==0xd9:
            if r<0xc8: need(i+1); return(d+1,d+1)
            if r<0xd0: need(i+1); return(d,d)
            if r==0xd0: return(d,d)
            if r in(0xe0,0xe1,0xe4,0xfa,0xfe,0xff,0xfc,0xf0): need(1);return(d,d)
            if 0xe8<=r<=0xee: return(d+1,d+1)
            if r in(0xf1,0xf3,0xf9): need(2);return(d-1,d)
            if r in(0xf2,0xfb): need(1);return(d+1,d+1)
            if r in(0xf8,0xf5,0xfd): need(2);return(d,d)
            raise Fail(t)
        if o==0xda:
            if r==0xe9: need(2);return(d-2,d)
            if r<0xe0: need(i+1);return(d,d)
        if o==0xdb:
            if r in(0xe2,): return(d,d)
            if r<0xe0 or 0xe8<=r<0xf8: need(i+1);return(d,d)
        if o==0xdc: need(i+1);return(d,d)
        if o==0xdd:
            if 0xd0<=r<0xd8: need(i+1);return(d,d)
            if 0xd8<=r<0xe0: need(i+1);return(d-1,d)
            if 0xe0<=r<0xf0: need(i+1);return(d-(r>=0xe8),d)
        if o==0xde:
            if r==0xd9: need(2);return(d-2,d)
            if g!=2 and g!=3: need(i+1);return(d-1,d)
        if o==0xdf:
            if r==0xe0: return(d,d)
            if 0xe8<=r<0xf8: need(i+1);return(d-1,d)
        raise Fail(t)
    def solve(s,start,nin=0,limit=400):
        want=None
        if start in s.m.exp: want=fret(s.m.exp[start][0])
        sols=[];n=0;st=[{}];last=None
        while st:
            asm=st.pop(); n+=1
            if n>limit: raise Fail('too many unknown calls')
            try:
                r=s.sim(start,nin,asm)
                if want is not None and r['ret']!=want: last=Fail('ret type'); continue
                r['asm']=asm; sols.append(r)
                if len(sols)>8: break
            except Unknown as u: st.append({**asm,u.a:1}); st.append({**asm,u.a:0})
            except Fail as e: last=e
        if not sols: raise last or Fail('no solution')
        sols.sort(key=lambda r:sum(r['asm'].values())); b=sols[0]
        for r in sols[1:]:
            for a in set(r['asm'])|set(b['asm']):
                if r['asm'].get(a)!=b['asm'].get(a) and b['unk'].get(a,0)!=0: raise Fail('ambiguous call %x'%a)
            if sum(r['asm'].values())==sum(b['asm'].values()): raise Fail('ambiguous')
        return b
    def flive(s,a):
        # are the integer flags still needed at address a?
        for _ in range(60):
            if a not in s.m.ins: return True
            b,t=s.m.ins[a]; o=t.split(' ')[0]
            if o=='jmp':
                a=s.tgt(a,b)
                if a is None: return False
                continue
            if o[0]=='j' or o.startswith(('set','cmov','adc','sbb','lahf','pushf','rcl','rcr','fcmov')): return True
            if o in('test','cmp','and','or','xor','add','sub','neg','call','ret','bt','sahf','comiss','ucomiss','comisd','ucomisd','fcomi','fcompi','fucomi','fucompi','fcomip','fucomip'): return False
            a+=len(b)
        return True
    # ---- translation
    def translate(s,start):
        if start in s.ftol or start in s.sqrt: raise Fail('runtime helper')
        try: return s.trans(start,False)
        except Fail as e:
            if str(e)!='fnstsw': raise
            return s.trans(start,True)
    def trans(s,start,late):
        m=s.m; k=0
        try: an=s.solve(start,0)
        except Fail as e:
            if 'underflow' not in str(e): raise
            an=s.solve(start,1); k=1
        D=an['D']; lead=an['lead']; lo,hi=s.bounds(start)
        for x in lead:
            if start<x<start+5: raise Fail('branch into entry')
        used=set(); cw=False; nf=0
        for a in D:
            b,t=m.ins[a]
            for g in re.findall(r'xmm(\d)',t): used.add(int(g))
            if 0xd8<=b[0]<=0xdf:
                nf+=1
                if b[0]==0xd9 and b[1]<0xc0 and (b[1]>>3)&7==5: cw=True
        free=[r for r in (7,6,5,4,3,2,1,0) if r not in used]
        if len(free)<3+late: raise Fail('no regs')
        T=free.pop(); SR=free.pop() if late else None; h=max(0,an['mx']-len(free)); w=len(free)-h
        if w<2: raise Fail('regs need %d have %d'%(an['mx']+1,len(free)+1))
        halves=[(q,p) for q in free[w:] for p in (0,1)]; pool=free[:w]; O=[]
        if k>w: raise Fail('entry regs')
        st0=tuple(pool[:k]); callafter=[]; S={start:st0}; W=[start]; done=set(); uid=[0]
        E=lambda *z:O.extend(z)
        def L(): uid[0]+=1; return ('L',-uid[0])
        def rr(p,op,d,r): E(bytes([p,0x0f,op,0xc0|d<<3|r]) if p else bytes([0x0f,op,0xc0|d<<3|r]))
        def mv(d,r):
            if d==r: return
            if isinstance(r,tuple):
                if isinstance(d,tuple): mv(T,r); mv(d,T); return
                rr(0,0x28,d,r[0])
                if r[1]: rr(0x66,0x15,d,d)
            elif isinstance(d,tuple):
                if d[1]: rr(0x66,0x14,d[0],r)
                else: rr(0xf2,0x10,d[0],r)
            else: rr(0,0x28,d,r)
        def spill(z,pin):
            hf=[q for q in halves if q not in z]
            for j in range(len(z)-1,-1,-1):
                if j not in pin and isinstance(z[j],int):
                    if not hf: raise Fail('no half')
                    v=z[j]; mv(hf[0],v); z[j]=hf[0]; return v
            raise Fail('no victim')
        def ens(z,ix):
            for j in ix:
                if isinstance(z[j],tuple):
                    fr=[q for q in pool if q not in z]
                    if fr: mv(fr[0],z[j]); z[j]=fr[0]
                    else:
                        o=z[j]
                        for v in range(len(z)-1,-1,-1):
                            if v not in ix and isinstance(z[v],int): break
                        else: raise Fail('no victim')
                        x=z[v]; mv(T,o); mv(o,x); mv(x,T); z[j]=x; z[v]=o
        def rawbytes(a,pre,off):
            b=m.ins[a][0]; i=off; out=bytearray(pre)
            while i<len(b):
                if a+i in m.rel:
                    if out: E(bytes(out)); out=bytearray()
                    E(('A',struct.unpack('<I',b[i:i+4])[0]-m.base)); i+=4
                else: out.append(b[i]); i+=1
            if out: E(bytes(out))
        def mem(a,p,op,reg): b=m.ins[a][0]; rawbytes(a,[p,0x0f,op,(b[1]&0xc7)|reg<<3],2)
        def real(a,opc,reg): b=m.ins[a][0]; rawbytes(a,[opc,(b[1]&0xc7)|reg<<3],2)
        DN=b'\x8d\x64\x24\xf8'; UP=b'\x8d\x64\x24\x08'
        def push(rs): # rs: top first -> real x87
            if not rs: return
            E(DN)
            for r in reversed(rs): E(bytes([0xf2,0x0f,0x11,0x04|r<<3,0x24]) if isinstance(r,int) else bytes([0x66,0x0f,0x17 if r[1] else 0x13,0x04|r[0]<<3,0x24]),b'\xdd\x04\x24')
            E(UP)
        def pull(rs):
            if not rs: return
            E(DN)
            for r in rs: E(b'\xdd\x1c\x24',bytes([0xf2,0x0f,0x10,0x04|r<<3,0x24]) if isinstance(r,int) else bytes([0x66,0x0f,0x16 if r[1] else 0x12,0x04|r[0]<<3,0x24]))
            E(UP)
        def cst(p,op,reg,i): E(bytes([p,0x0f,op,0x05|reg<<3]),('C',i))
        def shuffle(src,dst):
            mvs={d:r for r,d in zip(src,dst) if r!=d}
            if any(isinstance(q,tuple) for q in list(mvs)+list(mvs.values())):
                # halves: resolve cycles through the real x87 stack, simple moves directly
                q=dict(mvs); 
                while True:
                    c=[d for d in q if d not in q.values()]
                    if not c: break
                    q.pop(c[0])
                if q: push(list(src)); pull(list(dst)); return
            while mvs:
                for d in list(mvs):
                    if d not in mvs.values(): mv(d,mvs.pop(d)); break
                else:
                    d=next(iter(mvs)); mv(T,d); 
                    for q in mvs:
                        if mvs[q]==d: mvs[q]=T
        def alloc(z):
            for r in pool:
                if r not in z: return r
            return spill(z,(0,))
        def cmpsave(a,b2):
            if late: rr(0,0x28,SR,a); rr(0x66,0x14,SR,b2)
        def cmpr(a,b2,nxt):
            lv=s.flive(nxt); cmpsave(a,b2)
            if lv:
                if not late: raise Fail('fnstsw')
                return None
            rr(0x66,0x2f,a,b2); return 'c'
        nb=[0]
        def mark():
            if getattr(s,'cov',False): E(b'\xc6\x05',('V',nb[0]),b'\x01')
            nb[0]+=1
        AR={0:0x58,1:0x59,4:0x5c,5:0x5c,6:0x5e,7:0x5e}
        while W:
            a=W.pop()
            if a in done: continue
            z=list(S[a]); fresh=None; lc=False; E(('D',a)); mark()
            while True:
                done.add(a); b,t=m.ins[a]; nx=a+len(b); op=t.split(' ')[0]; o=b[0]; term=False
                if len(z)!=D[a]: raise Fail('internal depth')
                if o==0x9b and len(b)==1: pass
                elif 0xd8<=o<=0xdf:
                    r=b[1]; g=(r>>3)&7; i=r&7
                    if halves:
                        if r<0xc0: ens(z,[0] if (o in(0xd8,0xdc,0xda,0xde) or g in(1,2,3,7)) and not(o==0xd9 and g==7) else [])
                        elif o==0xd9 and r<0xc8: ens(z,[i])
                        elif o==0xd9 and (r in(0xe0,0xe1,0xe4,0xfa)): ens(z,[0])
                        elif o==0xd9 or (o==0xdd and 0xd8<=r<0xe0) or r==0xe0 and o==0xdf or r==0xe2 and o==0xdb: pass
                        elif (o,r)in((0xda,0xe9),(0xde,0xd9)): ens(z,[0,1])
                        else: ens(z,[0,i] if i else [0])
                    if r<0xc0:
                        if o in(0xd8,0xdc,0xda,0xde):
                            if o==0xd8: ld=lambda x:mem(a,0xf3,0x5a,x)
                            elif o==0xdc: ld=lambda x:mem(a,0xf2,0x10,x)
                            elif o==0xda: ld=lambda x:mem(a,0xf2,0x2a,x)
                            else: ld=lambda x:(real(a,0xdf,0),pull([x]))
                            if g in(2,3):
                                if o==0xdc and not late:
                                    if s.flive(nx): raise Fail('fnstsw')
                                    mem(a,0x66,0x2f,z[0]); fresh='c'
                                else: ld(T); fresh=cmpr(z[0],T,nx)
                                lc=True
                                if g==3: z.pop(0)
                            elif g in(5,7): ld(T); rr(0xf2,AR[g],T,z[0]); mv(z[0],T)
                            elif o==0xdc: mem(a,0xf2,AR[g],z[0])
                            else: ld(T); rr(0xf2,AR[g],z[0],T)
                        elif o==0xd9 and g==0: x=alloc(z); mem(a,0xf3,0x5a,x); z.insert(0,x)
                        elif o==0xd9 and g in(2,3):
                            rr(0xf2,0x5a,T,z[0]); mem(a,0xf3,0x11,T)
                            if g==3: z.pop(0)
                        elif o==0xd9: rawbytes(a,[],0)
                        elif o==0xdd and g==0: x=alloc(z); mem(a,0xf2,0x10,x); z.insert(0,x)
                        elif o==0xdd and g in(2,3):
                            mem(a,0xf2,0x11,z[0])
                            if g==3: z.pop(0)
                        elif o==0xdb and g==0: x=alloc(z); mem(a,0xf2,0x2a,x); z.insert(0,x)
                        elif o==0xdb and g in(2,3) and not cw:
                            rr(0xf2,0xe6,T,z[0]); mem(a,0x66,0x7e,T)
                            if g==3: z.pop(0)
                        elif g in(0,5): x=alloc(z); rawbytes(a,[],0); pull([x]); z.insert(0,x)
                        elif g in(1,3,7): push([z[0]]); rawbytes(a,[],0); z.pop(0)
                        elif g==2: push([z[0]]); rawbytes(a,[],0); E(b'\xdd\xd8')
                        else: raise Fail(t)
                    elif o==0xd8:
                        if g in(2,3):
                            fresh=cmpr(z[0],z[i],nx); lc=True
                            if g==3: z.pop(0)
                        elif g in(5,7): mv(T,z[i]); rr(0xf2,AR[g],T,z[0]); mv(z[0],T)
                        else: rr(0xf2,AR[g],z[0],z[i])
                    elif o==0xd9:
                        if r<0xc8: x=alloc(z); mv(x,z[i]); z.insert(0,x)
                        elif r<0xd0: z[0],z[i]=z[i],z[0]
                        elif r==0xd0: pass
                        elif r==0xe0: cst(0x66,0x57,z[0],0)
                        elif r==0xe1: cst(0x66,0x54,z[0],16)
                        elif r==0xe4: rr(0x66,0x57,T,T); fresh=cmpr(z[0],T,nx); lc=True
                        elif r==0xee: x=alloc(z); rr(0x66,0x57,x,x); z.insert(0,x)
                        elif 0xe8<=r<0xee: x=alloc(z); cst(0xf2,0x10,x,32+8*(r-0xe8)); z.insert(0,x)
                        elif r==0xfa: rr(0xf2,0x51,z[0],z[0])
                        else:
                            ni={0xfe:1,0xff:1,0xfc:1,0xf0:1,0xf1:2,0xf3:2,0xf9:2,0xf2:1,0xfb:1,0xf8:2,0xf5:2,0xfd:2}[r]; nd=D_after=s.fdepth(b,t,len(z))[0]
                            push(z[:ni]); E(bytes(b)); no=nd-len(z)+ni; rs=z[:ni]
                            while len(rs)<no:
                                if halves: raise Fail('trans regs')
                                rs.append(alloc(z+rs))
                            z=rs[:no]+z[ni:]; 
                            if r in(0xf8,0xf5): E(b'\xdf\xe0') if False else None; fresh='r'; 
                            if r in(0xf8,0xf5): # status word must be read before the values are taken back
                                n2=m.ins.get(nx)
                                if not n2 or n2[0]!=b'\xdf\xe0': raise Fail('fprem')
                                E(b'\xdf\xe0'); done.add(nx); nx+=2
                            pull(z[:no]); fresh=None
                    elif o in(0xda,0xdb) and r<0xe0:
                        cc={0xda:[0x73,0x75,0x77,0x7b],0xdb:[0x72,0x74,0x76,0x7a]}[o][g]; l=L(); E(('J',bytes([cc]),l)); mv(z[0],z[i]); E(l)
                    elif (o,r)in((0xda,0xe9),(0xde,0xd9)): fresh=cmpr(z[0],z[1],nx); lc=True; z=z[2:]
                    elif o==0xdb and r==0xe2: pass
                    elif o in(0xdb,0xdf) and 0xe8<=r<0xf8:
                        rr(0x66,0x2f,z[0],z[i]); 
                        if o==0xdf: z.pop(0)
                    elif o==0xdc:
                        if g in(4,6): mv(T,z[0]); rr(0xf2,AR[g],T,z[i]); mv(z[i],T)
                        elif g in(0,1,5,7): rr(0xf2,AR[g],z[i],z[0])
                        else: raise Fail(t)
                    elif o==0xdd:
                        if r<0xd8: mv(z[i],z[0])
                        elif r<0xe0:
                            if i: z[i]=z[0]
                            z.pop(0)
                        else:
                            fresh=cmpr(z[0],z[i],nx); lc=True
                            if r>=0xe8: z.pop(0)
                    elif o==0xde:
                        if i==0: raise Fail(t)
                        if g in(4,6): rr(0xf2,AR[g],z[0],z[i]); z[i]=z[0]
                        else: rr(0xf2,AR[g],z[i],z[0])
                        z.pop(0)
                    elif o==0xdf and r==0xe0:
                        if fresh!='c':
                            if not late or not lc: raise Fail('fnstsw')
                            lv=s.flive(nx); rr(0,0x28,T,SR); rr(0x66,0x15,T,T)
                            if lv: E(b'\x9c')
                            rr(0x66,0x2f,SR,T)
                            if lv: E(b'\x9f\x9d')
                            else: fresh='c'
                        if fresh=='c': E(b'\x9f')
                    else: raise Fail(t)
                elif op.startswith('call'):
                    if late: callafter.append(a)
                    x=s.tgt(a,b) if o==0xe8 else None
                    if halves and (x in s.sqrt or x in s.ftol): ens(z,[0])
                    if x in s.sqrt: rr(0xf2,0x51,z[0],z[0])
                    elif x in s.ftol:
                        l1=L(); l2=L(); v=z.pop(0); E(bytes([0xf2,0x0f,0x2c,0xc0|v]),b'\x3d\0\0\0\x80',('J',b'\x75',l1)); push([v]+z); E(b'\xe8',('R',x)); pull(z); E(('J',None,l2),l1,b'\x99',l2)
                    else:
                        e=s.calleff(a) or (0,an['asm'].get(a,0)); push(z)
                        if o==0xe8: E(b'\xe8',('R',x))
                        else: rawbytes(a,[],0)
                        z=z[e[0]:]; 
                        if e[1]: z.insert(0,alloc(z))
                        E(('K',nx,e[1],e[0])); pull(z)
                    fresh=None; lc=False
                elif op.startswith('ret'): push(z); rawbytes(a,[],0); term=True
                elif op=='jmp':
                    x=s.tgt(a,b); term=True
                    if not(lo<=x<hi): push(z); E(b'\xe9',('R',x))
                    else:
                        if x not in S: S[x]=tuple(z); W.append(x)
                        shuffle(z,S[x]); E(('J',None,('D',x)))
                elif s.tgt(a,b) is not None:
                    x=s.tgt(a,b); cc=bytes([b[1]-0x10 if o==0x0f else o])
                    if x not in S: S[x]=tuple(z); W.append(x)
                    if tuple(z)==S[x]: E(('J',cc,('D',x)))
                    else: l=L(); E(('J',bytes([cc[0]^1]),l)); shuffle(z,S[x]); E(('J',None,('D',x)),l)
                    fresh=None
                else:
                    if not FI.match(t): fresh=None
                    rawbytes(a,[],0)
                if term: break
                if nx in lead or nx in done:
                    if nx not in S: S[nx]=tuple(z)
                    shuffle(z,S[nx])
                    if nx in done: E(('J',None,('D',nx))); break
                    z=list(S[nx]); fresh=None; lc=False; E(('D',nx)); mark()
                a=nx
        return s.layout(O),dict(fp=int(any(re.match(r'(mov|lea) esp, \[?ebp|leave',m.ins[a][1]) for a in D)),ent=[(x,p,D[x],S[x]) for x,p in s.lastd.items() if x in S],k=k,calls=s.lastk,nb=nb[0],nf=nf,n=len(D),T=T,pool=[p for p in pool[:an['mx']]+[T,SR]+[q[0] for q in halves] if p is not None],used=used,an=an)
    def identity(s,start):
        # the original bytes, movable to another address (control for tests)
        m=s.m; lo,hi=s.bounds(start); A=[a for a in sorted(s.solve_D(start))]; lo=min(A); hi=max(a+len(m.ins[a][0]) for a in A); a=lo; out=bytearray(); fx=[]
        out+=m.img[lo:hi]
        for a in A:
            b,t=m.ins[a]; x=s.tgt(a,b)
            if x is not None and not lo<=x<hi or b[0]==0xe8:
                o=a-lo+len(b)-4
                if len(b)<5: return None
                out[o:o+4]=struct.pack('<I',x&0xffffffff); fx.append(('R',o))
            for i in range(len(b)):
                if a+i in m.rel: out[a+i-lo:a+i-lo+4]=struct.pack('<I',struct.unpack('<I',m.img[a+i:a+i+4])[0]-m.base); fx.append(('A',a+i-lo))
        return bytes(out),fx,lo
    def solve_D(s,start):
        for k in (0,1):
            try: return s.solve(start,k)['D']
            except Fail as e:
                if 'underflow' not in str(e): raise
    def layout(s,O):
        s.lastk=[]; s.lastd={}
        O2=[]
        for i,x in enumerate(O): # drop jumps to the next label
            if x[0]=='J' and x[1] is None:
                j=i+1; hit=False
                while j<len(O) and isinstance(O[j],tuple) and O[j][0] in 'DL':
                    if O[j]==x[2]: hit=True
                    j+=1
                if hit: continue
            O2.append(x)
        def jl(x,lng): return (5 if x[1] is None else 6) if lng else 2
        lng=set()
        while True:
            pos={};p=0
            for i,x in enumerate(O2):
                if isinstance(x,bytes): p+=len(x)
                elif x[0]=='K': pass
                elif x[0] in 'DL': pos[x]=p
                elif x[0]=='J': p+=jl(x,i in lng)
                else: p+=4
            p=0;ch=False
            for i,x in enumerate(O2):
                if isinstance(x,bytes): p+=len(x)
                elif x[0] in 'DLK': pass
                elif x[0]=='J':
                    p+=jl(x,i in lng)
                    if i not in lng and not -128<=pos[x[2]]-p<=127: lng.add(i); ch=True
                else: p+=4
            if not ch: break
        out=bytearray(); fx=[]
        for i,x in enumerate(O2):
            if isinstance(x,bytes): out+=x
            elif x[0]=='K': s.lastk.append((x[1],len(out),x[2]))
            elif x[0]=='D': s.lastd[x[1]]=len(out)
            elif x[0]=='L': pass
            elif x[0]=='J':
                e=len(out)+jl(x,i in lng); d=pos[x[2]]-e
                if i in lng: out+=(b'\xe9' if x[1] is None else bytes([0x0f,x[1][0]+0x10]))+struct.pack('<i',d)
                else: out+=(b'\xeb' if x[1] is None else x[1])+struct.pack('b',d)
            else: fx.append((x[0],len(out))); out+=struct.pack('<I',x[1]&0xffffffff)
        return bytes(out),fx
