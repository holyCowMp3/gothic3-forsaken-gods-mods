import sys,dis,xl,re,collections
def want(files):
    c=collections.Counter()
    for f in files:
        for l in open(f):
            g=re.match(r'\s*([\d.]+)% x87\s+([\d.]+)% (\w+)\s+([0-9a-f]{8})',l)
            if g: c[(g[3],int(g[4],16)-0x10000000)]+=float(g[2])
    return c
if __name__=='__main__':
    M={}; ok=bad=0
    for (mn,a),v in want(sys.argv[1:]).most_common():
        if v<0.05: continue
        x=M.get(mn) or M.setdefault(mn,xl.X(dis.load(mn)))
        try: (c,fx),i=x.translate(a); ok+=v; print('ok   %4.1f %s %x n=%d x87=%d size=%d depth=%d'%(v,mn,a,i['n'],i['nf'],len(c),i['an']['mx']))
        except xl.Fail as e: bad+=v; print('FAIL %4.1f %s %x: %s'%(v,mn,a,e))
    print('covered %.1f of %.1f'%(ok,ok+bad)); print({k:(len(x.sqrt),len(x.ftol),len(x.ci)) for k,x in M.items()})
