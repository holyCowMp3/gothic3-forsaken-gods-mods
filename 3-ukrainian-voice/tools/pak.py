import os,struct,zlib,re
D=os.environ["GAME"].rstrip("/")+"/Data/"   # GAME = the game folder
class Pak:
    def __init__(s,fn):
        s.f=open(D+fn,'rb'); h=s.f.read(48); s.off=struct.unpack_from('<QQQ',h,24); s.files={}; s.f.seek(s.off[1]); s.d=s.f.read(); s.p=0
        s.p+=36; s.name(); s.dir()
    def u(s,f): r=struct.unpack_from('<'+f,s.d,s.p); s.p+=struct.calcsize('<'+f); return r
    def name(s):
        n,=s.u('I'); 
        if not n: return ''
        r=s.d[s.p:s.p+n].decode('latin1'); s.p+=n+1; return r
    def dir(s):
        n,=s.u('I')
        for _ in range(n): s.p+=36; s.name(); s.dir()
        n,=s.u('I')
        for _ in range(n):
            s.p+=36; o,c,z,e,k=s.u('QQQII'); nm=s.name(); s.name(); s.files[nm]=(o,c,z,e,k)
    def get(s,nm):
        o,c,z,e,k=s.files[nm]; s.f.seek(o); d=s.f.read(c); return zlib.decompress(d) if c!=z else d
