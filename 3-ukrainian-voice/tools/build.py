"""Packs raw/ into build/Speech_English.mod, a mod layer that the game mounts over Speech_English.pak/.p00. Originals stay untouched.
   build.py [N]  - only every N-th line, for a test.   Audio: loudness of the original line, format of the original file. Lips: .xlip from word times."""
import subprocess,sys,json,hashlib,struct,io,time,re,os,collections
from pathlib import Path
from multiprocessing import Pool
W=Path(__file__).resolve().parent;sys.dont_write_bytecode=True;sys.path.insert(0,str(W))
import numpy as np,soundfile as sf,soxr,pak
RATE=44100;VD='voice/English audio Pool with xlip (Converted)/';LD='English_LipSyncData/'
KEY=lambda t:hashlib.md5((t['voice']+'|'+t['say']).encode()).hexdigest()
def index():
    P={n:pak.Pak(n) for n in('Speech_English.pak','Speech_English.p00')};I=collections.defaultdict(dict)
    for n,p in P.items():                       # .p00 lies over .pak
        for f,(o,c,*_) in p.files.items():
            if c==0: continue                   # "deleted" marks of the patch
            b,e=f.rsplit('/',1)[1].rsplit('.',1);b=b.lower()
            if b.endswith('_english'): I[b[:-8]].setdefault(e.lower(),{})[f]=n
    return P,I
# mouth shapes read from the English files: 1 closed/m b p, 2 f v, 3 th, 4 k g h, 5 ee y sh, 6 s z, 7 t d n, 8 r, 9 w oo, 10 e, 11 a, 12 l, 13 o
M={**dict.fromkeys('мбпmbp',(1,)),**dict.fromkeys('фвfvw',(2,)),**dict.fromkeys('кгґхkghcq',(4,)),**dict.fromkeys('ійшщжчiyjšśżźćч',(5,)),**dict.fromkeys('сзцszx',(6,)),**dict.fromkeys('тднtdnń',(7,)),
   'р':(8,),'r':(8,),'у':(9,),'u':(9,),'ó':(9,),'е':(10,),'e':(10,),'ę':(10,),'а':(11,),'a':(11,),'ą':(13,),'и':(11,),'л':(12,),'l':(12,),'ł':(9,),'о':(13,),'o':(13,),'ї':(5,5),'є':(5,10),'ю':(5,9),'я':(5,11)}
VOW=set('аеиіоуєїюяaeiouyąęó')
FMT=bytes.fromhex('666d7420140000001100010044ac0000be0a0000000404000200f907')
def wav(v): return b'RIFF'+struct.pack('<I',4+len(FMT)+8+len(v))+b'WAVE'+FMT+b'data'+struct.pack('<I',len(v))+v
def adpcm(x):   # IMA ADPCM in the game's 1024-byte blocks. By ffmpeg: libsndfile's encoder left a click at every block border
    n=-len(x)%2041;p=np.concatenate([x,np.zeros(n,np.float32)])
    v=subprocess.run(['ffmpeg','-v','error','-f','f32le','-ar',str(RATE),'-ac','1','-i','-','-c:a','adpcm_ima_wav','-block_size','1024','-trellis','4','-threads','1','-f','wav','-'],input=p.astype('<f4').tobytes(),capture_output=True,check=True).stdout
    j=v.find(b'data',12);v=v[j+8:];v=v[:len(p)//2041*1024];assert len(v)==len(p)//2041*1024;return v
def lips(words,dur,text):
    ws=[(w,max(0,a),min(dur,b)) for w,a,b in words if b>a and a<dur] or [(text,.05,max(.1,dur-.1))];E=[(0.,1)];last=0.
    for w,a,b in ws:
        a=max(a,last);b=max(b,a+.05);L=[(s,(1.7 if c in VOW else .8)/len(M[c])) for c in w.lower() if c in M for s in M[c]]
        if not L: continue
        if a-last>.09 and E[-1][1]!=1: E.append((last,1))
        k=(b-a)/sum(x for _,x in L);t=a
        for s,x in L:
            if s!=E[-1][1]: E.append((t,s))
            t+=x*k
        last=b
    E.append((min(last,dur),1));E=[e for i,e in enumerate(E) if i==0 or e[0]>=E[i-1][0]]
    b=struct.pack('<HI',1,len(E))+b''.join(struct.pack('<fI',t,s) for t,s in E)
    return b'GENOMFLE'+struct.pack('<HI',1,len(b)+14)+b+bytes.fromhex('efbeadde0100000000')
def breaks(b):   # step at the block borders against the usual step; about 1 = smooth
    d=np.abs(np.diff(sf.read(io.BytesIO(b),dtype='float32')[0]));return float(d[2040::2041].mean()/(d.mean()+1e-9))
def snr(x,b):    # how close the packed sound is to the source, dB
    y=sf.read(io.BytesIO(b),dtype='float32')[0];k=min(len(x),len(y));return float(10*np.log10((x[:k]**2).mean()/(((x[:k]-y[:k])**2).mean()+1e-12)))
def loud(x,r):                                  # level of the spoken parts
    n=max(1,int(r*.02));k=len(x)//n
    if k<2: return float(np.sqrt(np.mean(x*x)+1e-12))
    e=np.mean(x[:k*n].reshape(k,n)**2,1);return float(np.sqrt(e[e>=e.max()*.01].mean()+1e-12))
def limit(x,top=.93):                           # look-ahead limiter, only touches peaks above top
    from numpy.lib.stride_tricks import sliding_window_view as sw
    a=np.abs(x)
    if a.max()<=top: return x
    h=220;g=np.minimum(1,top/np.maximum(a,1e-9));g=sw(np.pad(g,2*h,constant_values=1.),2*h+1).min(1);g=np.convolve(g,np.hanning(2*h+3)[1:-1]/np.hanning(2*h+3).sum(),'valid')
    return np.clip(x*g[:len(x)],-top,top)
def init():
    global P,I;P,I=index()
def one(a):
    t,r,avg=a;i=t['id'];x,sr=sf.read(W/f"raw/{r['id']}.flac",dtype='float32');n=int(sr*.01);k=len(x)//n
    e=np.sqrt(np.mean(x[:k*n].reshape(k,n)**2,1));on=np.flatnonzero(e>max(e.max()*.006,1e-4));s=max(0,on[0]*n-int(.06*sr));z=min(len(x),(on[-1]+1)*n+int(.15*sr));x=x[s:z].copy();s/=sr
    m=int(.01*sr);x[:m]*=np.linspace(0,1,m);m=int(.04*sr);x[-m:]*=np.linspace(1,0,m)
    files=[(e,f,p) for e in('ogg','wav') for f,p in I[i].get(e,{}).items()];target=avg;lo=None
    if files:
        try:
            o,q=sf.read(io.BytesIO(P[files[-1][2]].get(files[-1][1])),dtype='float32');o=o if o.ndim==1 else o.mean(1);lo=loud(o,q)
            if lo>.004: target=lo
        except Exception as ex: return i,None,repr(ex)
    x=soxr.resample(x,sr,RATE,'VHQ');g=min(target/loud(x,RATE),8.);x=limit(x*g);out={}
    base=files[-1][1].rsplit('/',1)[1].rsplit('.',1)[0] if files else next((f.rsplit('/',1)[1].rsplit('.',1)[0] for f in I[i].get('xlip',{})),i.upper()+'_English')
    for e,f in [(e,f) for e,f,_ in files] or [('ogg',VD+base+'.ogg')]:
        b=io.BytesIO()
        if e=='ogg': sf.write(b,x,RATE,format='OGG',subtype='VORBIS')
        else: b=io.BytesIO(wav(adpcm(x)))
        out[f]=b.getvalue()
    d=len(x)/RATE;lp=lips([(w,p-s,q-s) for w,p,q in r['words']],d,t['text'])
    for f in I[i].get('xlip',{}) or [(LD if base.upper().startswith('SVM') else VD)+base+'.xlip']: out[f]=lp
    return i,out,dict(break_=max([breaks(b) for f,b in out.items() if f.endswith('.wav')] or [0]),snr=min(snr(x,b) for f,b in out.items() if not f.endswith('.xlip')),dur=d,gain=g,loud=loud(x,RATE),target=target,had=bool(files),lo=lo)
def stamp(): return struct.pack('<Q',int((time.time()+11644473600)*1e7))*3
def write(path,files,head):
    """files: iterable of dicts name->bytes; written as they come"""
    pos=48;L={};tmp=path.with_suffix('.tmp')
    with open(tmp,'wb') as f:
        f.write(bytes(48))
        for D in files:
            for n,b in D.items():
                if n in L: raise ValueError('double '+n)
                f.write(b);L[n]=(pos,len(b));pos+=len(b)
        T={};T.setdefault('',[[],[]])
        for n in L:
            p='';
            for q in n.split('/')[:-1]:
                c=p+q+'/'
                if c not in T: T[c]=[[],[]];T[p][0].append(c)
                p=c
            T[p][1].append(n)
        ts=stamp();S=lambda s:struct.pack('<I',len(s))+s.encode('latin1')+b'\0' if s else bytes(4);o=io.BytesIO()
        def d(p):
            o.write(ts+bytes(8)+struct.pack('<I',0x20010)+S(p)+struct.pack('<I',len(T[p][0])))
            for c in sorted(T[p][0],key=str.lower): d(c)
            o.write(struct.pack('<I',len(T[p][1])))
            for n in sorted(T[p][1],key=str.lower):
                a,c=L[n];o.write(ts+bytes(8)+struct.pack('<I',0x20020 if n.endswith('.xlip') else 0x60020)+struct.pack('<QQQII',a,c,c,0,0)+S(n)+S(n))
        d('');f.write(o.getvalue());end=f.tell();f.write(bytes(4));f.seek(0);f.write(head[:24]+struct.pack('<QQQ',pos,pos,end))
    os.replace(tmp,path);return len(L)
if __name__=='__main__':
    step=int(sys.argv[1]) if len(sys.argv)>1 else 1;t0=time.time();B=W/'build';B.mkdir(exist_ok=True)
    T=json.loads((W/'tasks.json').read_text())['tasks'];R={}
    for f in (W/'raw').glob('*.json'): r=json.loads(f.read_text());R[r['key']]=r
    T=T[::step];J=[(t,R[KEY(t)],.09) for t in T if KEY(t) in R];print('lines',len(T),'with voice',len(J));info={};bad=[]
    def flow():
        with Pool(10,init) as p:
            for i,o,m in p.imap_unordered(one,J,chunksize=8):
                if o is None: bad.append((i,m));continue
                info[i]=m;yield o
    with open(pak.D+'Speech_English.pak','rb') as f: head=f.read(48)
    out=B/('test.mod' if step>1 else 'Speech_English.mod');n=write(out,flow(),head)
    (B/(out.stem+'.json')).write_text(json.dumps(info));print('files',n,'MB',round(out.stat().st_size/1e6),'failed',len(bad),bad[:3],'s',round(time.time()-t0))
