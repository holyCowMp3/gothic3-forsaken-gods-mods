from pak import *
import re,collections,pickle
k=Pak('Strings.pak'); d=k.get('stringtable.ini'); t=d.decode('utf-16') if d[:2]==b'\xff\xfe' else d.decode('utf-8','replace')
L=t.split('\n'); print(L[:3],[x[:300] for x in L if x.startswith('QUESTDESC_Meryl_To')])
S={}
for l in L:
    if '=' in l: a,b=l.split('=',1); S[a]=b.strip()
Q={}
k=Pak('Quests.pak')
for x in k.files:
    d=dict((l.split('=',1)+[''])[:2] for l in k.get(x).decode('latin1').replace('\r','').split('\n') if l); Q[d['Name']]=d
I=[]
k=Pak('Infos.pak')
for x in k.files: I.append(dict(l.split('=',1) for l in k.get(x).decode('latin1').replace('\r','').split('\n') if '=' in l))
items=sorted({e for q in Q.values() if q['Type']=='0' for e in q['DeliveryEntities'].split(';')}|{i for f in I for i in f.get('CondItems','').split(';') if i})
pickle.dump((S,Q,I,items),open('q.pkl','wb'))
print(len(items),items)
W={}
for fn in ('Projects_compiled.pak','Projects_compiled.p00','Templates.pak'):
    try: k=Pak(fn)
    except Exception as e: print(fn,e); continue
    for f in k.files:
        if fn[0]=='P' and 'G3_World_01' not in f: continue
        if f.endswith(('.lrgeo','.lrgeodat','.xnav','.wrl')) or not k.files[f][2]: continue
        W[fn+':'+f]=k.get(f)
pickle.dump(W,open('w.pkl','wb')); print(len(W),sum(map(len,W.values())))
for i in items+['It_Amulet_Eberhard']:
    b=i.encode(); h=[(f.rsplit('/',1)[-1],len(re.findall(re.escape(b)+rb'(?![\w])',d))) for f,d in W.items() if b in d]; h=[x for x in h if x[1]]; print(i,h[:6])
