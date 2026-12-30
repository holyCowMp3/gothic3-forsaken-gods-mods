// Script_Minimap.dll - round minimap in place of the compass for Gothic 3 Forsaken Gods (Engine/Game.dll of CP 2.01).
// The game loads every scripts\Script_*.dll by itself; deleting this file removes the minimap and brings the compass back.
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned u32; typedef void*H; typedef unsigned short wc;
#define A __stdcall
#define T __attribute__((thiscall))
#define W __declspec(dllimport)
W H A GetModuleHandleA(const char*); W void*A GetProcAddress(H,const char*); W int A VirtualProtect(void*,u32,u32,u32*); W H A CreateFileA(const char*,u32,u32,void*,u32,u32,H);
W int A ReadFile(H,void*,u32,u32*,void*); W int A WriteFile(H,const void*,u32,u32*,void*); W u32 A SetFilePointer(H,long,long*,u32); W int A CloseHandle(H); W u32 A GetModuleFileNameA(H,char*,u32); W u32 A GetTickCount(void); W H A LoadLibraryA(const char*);
W int A FlushInstructionCache(H,void*,u32); W u32 A GetCurrentProcessId(void); W int A IsBadReadPtr(const void*,u32); W int A QueryPerformanceCounter(void*); W int A QueryPerformanceFrequency(void*);
W u32 A GetPrivateProfileIntA(const char*,const char*,int,const char*); W int A WritePrivateProfileStringA(const char*,const char*,const char*,const char*);
W short A GetAsyncKeyState(int); W u32 A MapVirtualKeyA(u32,u32); W H A GetForegroundWindow(void); W void A keybd_event(u8,u8,u32,u32); W void A mouse_event(u32,u32,u32,int,u32); W int A SetCursorPos(int,int); W H A SetWindowsHookExA(int,void*,H,u32); W long A CallNextHookEx(H,int,u32,void*); W int A GetCursorPos(void*); W int A ScreenToClient(H,void*); W int A ClientToScreen(H,void*); W u32 A GetCurrentThreadId(void); W H A CreateThread(void*,u32,void*,void*,u32,void*); W void A Sleep(u32); W u32 A GetWindowThreadProcessId(H,u32*); W int __cdecl wsprintfA(char*,const char*,...); W int __cdecl wsprintfW(wc*,const wc*,...); W int A DrawTextW(H,const wc*,int,long*,u32);
W H A CreateCompatibleDC(H); W H A CreateDIBSection(H,const void*,u32,void**,H,u32); W H A SelectObject(H,H); W H A CreateFontA(int,int,int,int,int,u32,u32,u32,u32,u32,u32,u32,u32,const char*); W u32 A SetTextColor(H,u32); W int A SetBkMode(H,int); W int A DeleteObject(H); W int A GdiFlush(void);
void*__cdecl memset(void*d,int c,u32 n){volatile u8*p=d;while(n--)*p++=(u8)c;return d;}
void*__cdecl memcpy(void*d,const void*s,u32 n){volatile u8*p=d;const u8*q=s;while(n--)*p++=*q++;return d;}
int _fltused=0;
#define V(o,i) ((*(void***)(o))[i])
#define D0(i) ((long(A*)(void*))V(d,i))(d)
#define DS(s,v) ((long(A*)(void*,u32,u32))V(d,57))(d,s,v)
#define DT(t,s,v) ((long(A*)(void*,u32,u32,u32))V(d,67))(d,t,s,v)
#define DM(s,v) ((long(A*)(void*,u32,u32,u32))V(d,69))(d,0,s,v)
#define REL(p) do{if(p){((u32(A*)(void*))V(p,2))(p);p=0;}}while(0)
static float rt(float x){__asm__("sqrtss %1,%0":"=x"(x):"x"(x));return x;}

static u8 *eng,*gam; static H me; static char dir[300]; static int ready,bad;
static void*(A*pSess)(void); static void*(T*pHero)(void*); static u8(T*pRun)(void*); static void*(T*pCam)(void*); static void*(A*pQM)(void); static void*(A*pIM)(void); static u8(T*pAv)(void*); static void*(__attribute__((stdcall))*pInv)(void*); static int(T*pStk)(void*,void*,int,u32,int); static void*(T*pQEnt)(void*,void*);
static void*(T*pGui)(void*); static u8(T*pPage)(void*); static u8(T*pDead)(void*,void*); static void*(T*pLoc)(void*,void*); static const wc*(T*pWT)(void*); static void(T*pWD)(void*); static void*(T*pBs)(void*,const char*); static void(T*pBd)(void*); static void*(T*pLs)(void*,void*); static void(T*pLd)(void*);
typedef struct{long l,t,r,b;}Rc; static void(T*pWR)(void*,Rc*); static void(T*pMv)(void*,int,int,int,int); static int wheel_; static int wOpen(void);
// settings
static int zi=1,show=1,north=0,size=140; static int kOut=0x1A,kIn=0x1B,kHide=0x2B,kMode=0x28,kNext=0x27,kSmall=0x0C,kBig=0x0D; static int bars=1; static float sz=140;
static const float zoom[]={4500,8000,14000,26000,50000,95000}; static float rad=8000;
// resources
static void *tMap,*tAt,*tTx,*sb,*dv; static int N; static float X0,Z1,U; static int aw,ah;
static int painted; static u32 tick0;
typedef struct{float x,y,z,w;u32 c;float u,v;}Vx;
typedef struct{char q[48];float x,y,z;u8 kind,track;}Tg; static Tg tg[96]; static int nt; static char track[48]; static int autoT=1; static wc title[160]; static wc shown[200]; static int txH;
#ifdef DBG
static void lg(const char*f,int a,int b,int c,int e){char s[300];u32 n;long z;H h;char p[320];wsprintfA(p,"%sMinimap.log",dir);h=CreateFileA(p,4,3,0,4,0,0);if(h==(H)-1)return;n=wsprintfA(s,f,a,b,c,e);WriteFile(h,s,n,&n,0);CloseHandle(h);}
#else
#define lg(...) ((void)0)
#endif
static int ini(const char*k,int v){char p[320];wsprintfA(p,"%sMinimap.ini",dir);return GetPrivateProfileIntA("Minimap",k,v,p);}
static void put(const char*k,int v){char p[320],s[16];wsprintfA(p,"%sMinimap.ini",dir);wsprintfA(s,"%d",v);WritePrivateProfileStringA("Minimap",k,s,p);}

static int tex(void*d,int w,int h,int l,u32 f,void**t){return ((long(A*)(void*,u32,u32,u32,u32,u32,u32,void**,void*))V(d,23))(d,w,h,l,0,f,1,t,0);}
static u8*lock(void*t,int l,int*p){struct{int p;u8*b;}r={0,0};if(((long(A*)(void*,u32,void*,void*,u32))V(t,19))(t,l,&r,0,0)<0)return 0;*p=r.p;return r.b;}
static void unlock(void*t,int l){((long(A*)(void*,u32))V(t,20))(t,l);}
static int load(void*d){
  char p[320];wsprintfA(p,"%sMinimap.map",dir);H f=CreateFileA(p,0x80000000,1,0,3,0x08000000,0);if(f==(H)-1)return 0;
  struct{u32 m,n;float x,z,u;u32 w,h,r;}hd;u32 g;ReadFile(f,&hd,32,&g,0);if(g!=32||hd.m!=0x4d4d3347)goto no;N=hd.n;X0=hd.x;Z1=hd.z;U=hd.u;aw=hd.w;ah=hd.h;
  int pi;if(tex(d,aw,ah,1,21,&tAt)<0)goto no;u8*b=lock(tAt,0,&pi);if(!b)goto no;for(int y=0;y<ah;y++)ReadFile(f,b+y*pi,aw*4,&g,0);unlock(tAt,0);
  int L=0;for(int w=N;w>=4;w/=2)L++;if(tex(d,N,N,L,0x31545844,&tMap)<0)goto no;
  for(int l=0,w=N;l<L;l++,w/=2){b=lock(tMap,l,&pi);if(!b)goto no;if(pi==w*2)ReadFile(f,b,w*w/2,&g,0);else for(int y=0;y<w/4;y++)ReadFile(f,b+y*pi,w*2,&g,0);unlock(tMap,l);if(!g)goto no;}
  if(tex(d,512,256,1,21,&tTx)<0)goto no;CloseHandle(f);return 1;
no:CloseHandle(f);REL(tAt);REL(tMap);REL(tTx);return 0;}

// two lines under the title: quest name and distance, drawn with GDI so that every language works
static u8*bits;
static int raster(const wc*s,int px,u32 fl){ // white text into the memory picture, returns its height
  static H dc,bm;static H font;static int fp;long r[4]={6,4,506,252};
  if(!dc){struct{u32 a;long w,h;u16 p,b;u32 c[6];}bi={40,512,-256,1,32};dc=CreateCompatibleDC(0);bm=CreateDIBSection(dc,&bi,0,(void**)&bits,0,0);if(!bm)return 0;SelectObject(dc,bm);SetBkMode(dc,1);SetTextColor(dc,0xffffff);}
  if(!bits)return 0;if(!font||fp!=px){if(font){H o=CreateFontA(-px,0,0,0,600,0,0,0,1,0,0,4,0,"Tahoma");SelectObject(dc,o);DeleteObject(font);font=o;}else SelectObject(dc,font=CreateFontA(-px,0,0,0,600,0,0,0,1,0,0,4,0,"Tahoma"));fp=px;}
  for(int i=0;i<512*256;i++)((u32*)bits)[i]=0;if(fl&1)r[0]=0,r[2]=512;int hh=DrawTextW(dc,s,-1,r,fl);GdiFlush();hh+=8;return hh>256?256:hh;}
static void blit(void*t,int X0_,int Y0_,int H_){ // light letters with a dark outline
  int pi;u8*b=bits?lock(t,0,&pi):0;if(!b)return;
  for(int y=0;y<H_;y++){u32*o=(u32*)(b+(Y0_+y)*pi)+X0_;for(int x=0;x<512;x++){int a=bits[(y*512+x)*4+1],m=0;
      for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){int X=x+i-1,Y=y+j-1;if(X<0||Y<0||X>511||Y>255||i*i+j*j>5)continue;int q=bits[(Y*512+X)*4+1];if(q>m)m=q;}
      int sh=m*200/255,al=a+sh*(255-a)/255;int c=al?a*255/al:0;o[x]=(u32)al<<24|c*244/255<<16|c*226/255<<8|c*186/255;}}
  unlock(t,0);}
static void text(const wc*s,int px){txH=raster(s,px,0x10|0x800);blit(tTx,0,0,256);}

static int same(const char*a,const char*b){while(*a&&*a==*b)a++,b++;return *a==*b;}
static void cpy(char*d,const char*s){int i=0;for(;i<47&&s[i];i++)d[i]=s[i];d[i]=0;}
static const char*cs(void*p){const char*s=*(const char**)p;return s?s:"";}
static Tg tw[96]; static int nw;
static void put_(void*q,float x,float y,float z,int kind){
  char n[48];cpy(n,cs((u8*)q+12));if(nw>=96)return;for(int i=0;i<nw;i++)if(tw[i].x==x&&tw[i].z==z&&same(tw[i].q,n))return;
  Tg*t=tw+nw++;cpy(t->q,n);t->x=x;t->y=y;t->z=z;t->kind=kind;t->track=0;}
// people who are not needed yet wait in a store in the sea in the north-east: they are not shown
static u8*who(void*q,void*name){if(!*cs(name))return 0;u8*e=pQEnt(q,name);if(!e||pDead(q,e))return 0;float*p=(float*)(e+0x70);return (p[0]==0&&p[2]==0)||(p[0]>88000&&p[2]>59500)?0:e;}
static void add(void*q,void*name,int kind){u8*e=who(q,name);if(e){float*p=(float*)(e+0x70);put_(q,p[0],p[1],p[2],kind);}}
#include "goals.h"
static int status(const char*name){u8*m=pQM();void***v=m?*(void****)(m+0x14):0;int n=v?*(int*)(m+0x18):0;for(int i=0;i<n&&n<4096;i++)if(v[i]){u8*q=((void*(T*)(void*))V(v[i],0))(v[i]);if(q&&same(cs(q+12),name))return *(int*)(q+0xac);}return 0;}
static int has(const char*item,int n){if(*item=='?')return status(item+1)!=0;  // is the thing already in the hero's bag?
  void*a[4]={0},*b[4]={0};pBs(a,"PC_Hero");pBs(b,item);u8*v=pInv(a);int k=0;if(v){int i=pStk(v,b,3,0,-1);if(i>=0&&i<*(int*)(v+0x34))k=*(int*)((*(u8***)(v+0x30))[i]+0x3c);}pBd(b);pBd(a);return k>=n;}
static void goals(u8*q,u8*h){
  const char*qn=cs(q+12);int type=*(int*)(q+0x14),c=*(int*)(q+0x58);u32*am=*(u32**)(q+0x60),*ct=*(u32**)(q+0x6c);int na=*(int*)(q+0x64),nc=*(int*)(q+0x70);
  u8*L[64],*F[32];int nl=0,nf=0,n0=nw;const char*giver="";u8*m=pIM();u8**v=m?*(u8***)(m+0x2c):0;int n=v?*(int*)(m+0x30):0;if(n>8192)n=0;
  for(int i=0;i<n;i++)if(v[i]&&same(cs(v[i]+0x20),qn)){int k=*(int*)(v[i]+0x28);if(k==6)giver=cs(v[i]+0x14);if((k==7||k==8)&&*(int*)(v[i]+0x30)!=7&&nl<64&&pAv(v[i]))L[nl++]=v[i];else if(k==7&&*(int*)(v[i]+0x30)!=7&&!v[i][0x18]&&nf<32)F[nf++]=v[i];}
  // the persons named in the quest; the one who gave it only waits for the answer
  if(type)for(int k=0;k<c&&k<16;k++){if(am&&ct&&k<na&&k<nc&&ct[k]>=am[k])continue;void*nm=*(u8**)(q+0x54)+4*k;
    if(type==6){u8*e=who(q,nm);if(e){float x=*(float*)(e+0x70)-*(float*)(h+0x70),z=*(float*)(e+0x78)-*(float*)(h+0x78);int talk=0;for(int i=0;i<nl;i++)talk|=same(cs(L[i]+0x14),cs(nm));if(x*x+z*z<1500*1500&&!talk)continue;}} // he already goes with the hero
    add(q,nm,type==7||((type==1||type==12)&&same(cs(nm),giver))?2:1);}
  // those who have something to say about it now
  for(int i=0;i<nl;i++){const char*o=cs(L[i]+0x14);if(!same(o,giver)&&!same(o,cs(q+0x78)))add(q,L[i]+0x14,1);}
  for(int i=0;i<sizeof goal/sizeof*goal;i++)if(same(goal[i].q,qn)&&!(goal[i].item&&has(goal[i].item,goal[i].n))){
    if(!goal[i].who)put_(q,goal[i].x,0,goal[i].z,1);else{void*a[4]={0};pBs(a,goal[i].who);add(q,a,1);pBd(a);}}
  // nobody to go to: then those who will have something to say later (after a fight, for example)
  int k1=0;for(int i=n0;i<nw;i++)k1|=tw[i].kind==1;if(!k1)for(int i=0;i<nf;i++){const char*o=cs(F[i]+0x14);if(!same(o,giver)&&!same(o,cs(q+0x78)))add(q,F[i]+0x14,1);}
  if(!same(cs(q+0x78),"PC_Hero"))add(q,q+0x78,type==7?1:2);}
#ifdef DBG
static void allq(void){u8*m=pQM(),*h=pHero(pSess());void***v=*(void****)(m+0x14);int n=*(int*)(m+0x18),none=0;u32 t=GetTickCount();
  for(int i=0;i<n;i++){u8*q=((void*(T*)(void*))V(v[i],0))(v[i]);if(!q)continue;nw=0;goals(q,h);int k1=0;for(int j=0;j<nw;j++)k1+=tw[j].kind==1;lg("Q %s status %d goals %d back %d\r\n",(int)cs(q+12),*(int*)(q+0xac),k1,nw-k1);for(int j=0;j<nw;j++)lg("    kind %d at %d %d\r\n",tw[j].kind,(int)tw[j].x,(int)tw[j].z,0);}
  lg("all quests %d ms %d\r\n",n,GetTickCount()-t,0,0);nw=0;}
#endif
static void*Q[256]; static int run;
#ifdef DBG
static int on=3;
#endif
static int scan(int all){
#ifdef DBG
  if(!(on&2))return 0;
#endif
  // collects the goals, one running quest per frame; 1 = the list is new
  static int at;static u32 wait;static void*was;u32 now=GetTickCount();u8*m=pQM();if(!m){nt=0;at=0;return 0;}void***v=*(void****)(m+0x14);int n=*(int*)(m+0x18);u8*s=pSess(),*h=s?pHero(s):0;if(!h||!v||n<0||n>4096){at=0;return 0;}
  if(was!=h){was=h;all=1;}if(all)at=0;else if(!at&&(int)(now-wait)<0)return 0;if(!at)nw=0;
  while(at<n){void**p=v[at++];u8*q=p?((void*(T*)(void*))V(p,0))(p):0;if(!q||*(int*)(q+0xac)!=1)continue;goals(q,h);if(!all)return 0;}
  at=0;wait=now+500;for(int i=0;i<nw;i++)tg[i]=tw[i];nt=nw;return 1;}
static void quests(int next){   // which of the running quests is followed
  run=0;u8*m=pQM(),*s=pSess(),*h=s?pHero(s):0;if(!m||!h)return;void***v=*(void****)(m+0x14);int n=*(int*)(m+0x18);if(!v||n<0||n>4096)return;
  for(int i=0;i<n&&run<256;i++){if(!v[i])continue;u8*q=((void*(T*)(void*))V(v[i],0))(v[i]);if(!q||*(int*)(q+0xac)!=1)continue;for(int j=0;j<nt;j++)if(same(tg[j].q,cs(q+12))){Q[run++]=q;break;}}
  if(next){int k=-1;for(int i=0;i<run;i++)if(!autoT&&same(cs((u8*)Q[i]+12),track))k=i;k++;if(k<run){autoT=0;cpy(track,cs((u8*)Q[k]+12));}else autoT=1;}
  void*tq=0;for(int i=0;i<run;i++)if(!autoT&&same(cs((u8*)Q[i]+12),track))tq=Q[i];if(!tq)autoT=1;
  if(autoT){float b=1e30f;track[0]=0;for(int i=0;i<nt;i++){float x=tg[i].x-*(float*)(h+0x70),z=tg[i].z-*(float*)(h+0x78),e=x*x+z*z;int g1=tg[i].kind==1;for(int j=0;j<nt&&!g1;j++)if(tg[j].kind==1&&same(tg[j].q,tg[i].q))break;else if(j==nt-1)g1=1;if(g1&&e<b){b=e;cpy(track,tg[i].q);}}
    for(int i=0;i<run;i++)if(same(cs((u8*)Q[i]+12),track))tq=Q[i];}
  title[0]=0;if(tq){u32 us[8]={0};pLoc((u8*)tq+0x24,us);const wc*w=pWT(us);int i=0;for(;w&&i<150&&w[i];i++)title[i]=w[i];title[i]=0;pWD(us);}
  for(int i=0;i<nt;i++)tg[i].track=same(tg[i].q,track);
}

static void quad(void*d,float cx,float cy,float hw,float hh,float ux,float uy,float x,float y,float w,float h,float tw,float th,u32 c){ // (ux,uy) = screen direction of the picture's up
  Vx q[4];float rx=-uy,ry=ux;static const signed char k[4][2]={{-1,1},{1,1},{-1,-1},{1,-1}};
  for(int i=0;i<4;i++){float a=k[i][0]*hw,b=k[i][1]*hh;q[i]=(Vx){cx+a*rx+b*ux-.5f,cy+a*ry+b*uy-.5f,0,1,c,(x+(k[i][0]>0?w:0))/tw,(y+(k[i][1]<0?h:0))/th};}
  ((long(A*)(void*,u32,u32,void*,u32))V(d,83))(d,5,2,q,28);}
static void bind(void*d,void*t){((long(A*)(void*,u32,void*))V(d,65))(d,0,t);}
// Wine can miss the release of Ctrl, Shift or Alt when the window is left with the key held; it then stays "pressed" for as long as Steam runs,
// and lists (inventory, dialogs) take every click for Ctrl+click. So these keys are let go whenever the game gets the focus.
static void unstick(void){
  static int in;u32 pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);int f=pid==GetCurrentProcessId();
  if(f&&!in)for(int v=0xa0;v<=0xa5;v++)if(GetAsyncKeyState(v)&0x8000){keybd_event(v,MapVirtualKeyA(v,0),2|(v==0xa3||v==0xa5),0);lg("let go of key %x\r\n",v,0,0,0);}
  in=f;}
static void keys(int*next){
  static u8 was[7];int k[7]={kOut,kIn,kHide,kMode,kNext,kSmall,kBig};u32 pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid!=GetCurrentProcessId())return;
  for(int i=0;i<7;i++){u32 vk=MapVirtualKeyA(k[i],1);int dn=vk&&(GetAsyncKeyState(vk)&0x8000);int hit=dn&&!was[i];was[i]=dn;if(!hit)continue;lg("key %d vk %d\r\n",i,vk,0,0);
    if(i==2){show=!show;put("Show",show);continue;}if(!show)continue;
    if(wOpen()&&(i<2||i>4)){wheel_+=i==1||i==6?120:-120;continue;}
    if(i==0&&zi<5)put("Zoom",++zi);if(i==1&&zi>0)put("Zoom",--zi);if(i==3){north=!north;put("North",north);}if(i==4)*next=1;if(i>4){void*g=pGui(pSess());if(g&&pPage(g))continue;if(i==5&&size>60)put("Size",size-=10);if(i==6&&size<210)put("Size",size+=10);}}}
static void draw(void*d,u8*h,u8*cam,float sw,float sh,int next){
  static u32 last;u32 now=GetTickCount();float dt=(now-last)*.001f;last=now;if(dt>.2f)dt=.2f;rad+=(zoom[zi]-rad)*(dt*10>1?1:dt*10);{void*g=pGui(pSess());float to=g&&pPage(g)&&size>100?100:size;sz+=(to-sz)*(dt*12>1?1:dt*12);}
  if(scan(0)||next)quests(next);
  float hx=*(float*)(h+0x70),hz=*(float*)(h+0x78),fx=*(float*)(h+0x60),fz=*(float*)(h+0x68),cx=*(float*)(cam+0x60),cz=*(float*)(cam+0x68),l;
  l=rt(fx*fx+fz*fz);if(l<1e-4f)fx=0,fz=1,l=1;fx/=l;fz/=l;l=rt(cx*cx+cz*cz);if(l<1e-4f)cx=0,cz=1,l=1;cx/=l;cz/=l;if(north)cx=0,cz=1;
  // the interface is laid out for a height of 768; the compass stood at (66,710), the bars begin at x=128
  float u=sh/768,D=123*u*sz/100,R=D*.5f*249/256,ox=5*u+R,oy=sh-4*u-R;if(!bars&&sz>100){float lim=128*u-ox,t=oy;oy=sh-88*u-(lim>0&&lim<R?rt(R*R-lim*lim):R);if(oy>t)oy=t;}
  float r=D*.5f*193/256;Vx v[98];
#define WX(sx,sy) (hx+((sx)*cz+(sy)*cx)*k)
#define WZ(sx,sy) (hz+(-(sx)*cx+(sy)*cz)*k)
  float k=rad/r;static float cs_[97][2];if(cs_[0][1]==0){float a=1,b=0,c=.99785892f,s=.06540313f;for(int i=0;i<97;i++){cs_[i][0]=b;cs_[i][1]=a;float t=a*c-b*s;b=b*c+a*s;a=t;}}
  for(int i=0;i<98;i++){float sx=i?cs_[i-1][0]*r:0,sy=i?cs_[i-1][1]*r:0;v[i]=(Vx){ox+sx-.5f,oy-sy-.5f,0,1,0xffffffff,(WX(sx,sy)-X0)/(U*N),(Z1-WZ(sx,sy))/(U*N)};}
  bind(d,tMap);((long(A*)(void*,u32,u32,void*,u32))V(d,83))(d,6,96,v,28);
  bind(d,tAt);float a=(float)aw,b=(float)ah;
#define SX(x,z) ((((x)-hx)*cz-((z)-hz)*cx)/k)
#define SY(x,z) ((((x)-hx)*cx+((z)-hz)*cz)/k)
  quad(d,ox,oy,D/2,D/2,0,-1,0,0,512,512,a,b,0xffffffff);quad(d,ox,oy,D/2,D/2,-cx,-cz,512,0,512,512,a,b,0xffffffff);
  int best=-1;float bd=1e30f;for(int pass=0;pass<2;pass++)for(int i=0;i<nt;i++){Tg*t=tg+i;if(t->track!=pass)continue;float x=SX(t->x,t->z),y=SY(t->x,t->z),e=rt(x*x+y*y),w=(t->track?9.f:6.f)*u,lim=r-w*.6f;
      if(t->track&&t->kind==1&&e<bd)bd=e,best=i;int out=e>lim;if(out){if(!pass)w*=.75f;x*=lim/e;y*=lim/e;}quad(d,ox+x,oy-y,w,w,0,-1,128*t->kind,512,128,128,a,b,pass?0xffffffff:0xc0ffffff);}
  if(best<0)for(int i=0;i<nt;i++)if(tg[i].track){float x=SX(tg[i].x,tg[i].z),y=SY(tg[i].x,tg[i].z),e=rt(x*x+y*y);if(e<bd)bd=e,best=i;}
  float ax=fx*cz-fz*cx,ay=fx*cx+fz*cz;quad(d,ox,oy,8*u,8*u,ax,-ay,0,512,128,128,a,b,0xffffffff);
  void*gm=pGui(pSess());if(best>=0&&title[0]&&!(gm&&pPage(gm))){static u32 lt;static int lpx;int m=(int)(bd*k/100);m=m<100?m/5*5:m/10*10;int px=(int)(12*u);if(px>34)px=34;wc s[200];static const wc fm[]=L"%s\n%d \x043c";wsprintfW(s,fm,title,m);
    int i=0;while(s[i]&&s[i]==shown[i])i++;if((s[i]!=shown[i]&&now-lt>400)||px!=lpx){lt=now;lpx=px;i=0;do shown[i]=s[i];while(s[i++]);text(s,px);}
    bind(d,tTx);quad(d,5*u+256,oy-R-6*u-txH*.5f,256,txH*.5f,0,-1,0,0,512,txH,512,256,0xffffffff);}
}
static void setup(void*d){
  static const u16 rs[][2]={{7,0},{14,0},{15,0},{27,1},{19,5},{20,6},{171,1},{206,0},{22,1},{28,0},{137,0},{52,0},{174,0},{168,15},{8,3},{194,0},{136,1},{152,0},{9,2},{26,0},{29,0},{128,0}};
  for(int i=0;i<sizeof rs/sizeof*rs;i++)DS(rs[i][0],rs[i][1]);
  static const u8 ts[][3]={{0,1,4},{0,2,2},{0,3,0},{0,4,4},{0,5,2},{0,6,0},{0,11,0},{0,24,0},{1,1,1},{1,4,1}};for(int i=0;i<sizeof ts/3;i++)DT(ts[i][0],ts[i][1],ts[i][2]);
  static const u8 sm[][2]={{1,3},{2,3},{5,2},{6,2},{7,2},{8,0},{9,0},{11,0}};for(int i=0;i<sizeof sm/2;i++)DM(sm[i][0],sm[i][1]);
  ((long(A*)(void*,void*))V(d,107))(d,0);((long(A*)(void*,void*))V(d,92))(d,0);((long(A*)(void*,u32))V(d,89))(d,0x144);}
// health, endurance and mana go in one row under the quick slots; the game itself puts them back only when the picture size changes
static u8(T*pVis)(void*); static u8*page; static float vH=768;
#ifdef DBG
static u8*hp; static void(T*pAn)(void*,u32,u32);
#endif
// Each bar has an invisible placeholder in the page, and the game keeps the bar where its placeholder is. So only placeholders are moved:
// the bars themselves are resized by the game's show/hide animation (after dialogs and pages) and must be left alone while it runs.
static void layout(void){
  static const u16 at[4]={0xa0,0xe4,0x128,0x1b0};static const u32 vt[4]={0x326254,0x32601c,0x32636c,0x32658c};u8*w[4]={0},*h[4]={0};static Rc old[4];static u32 calm[4];
  if(!bars||!page||*(u8**)page!=gam+0x327c0c)return;
  for(int i=0;i<4;i++)for(int j=0;j<4;j++)if(*(u8**)(page+at[i])==gam+vt[j])w[j]=page+at[i];
  for(int i=0;i<4;i++)for(int j=0;j<7;j++)if(w[i]&&*(u8**)(page+0x14+j*0x14+0x10)==w[i])h[i]=page+0x14+j*0x14;
  if(!h[0]||!h[1]||!h[2]||!h[3])return;Rc p,q[4];pWR(page,&p);for(int i=0;i<4;i++)pWR(h[i],q+i);
  int W_=p.r-p.l,H_=p.b-p.t;if(H_>200)vH=H_;int bw=q[0].r-q[0].l,g=5*H_/768;if(H_<200||bw<=0)return;int x=(W_-3*bw-2*g)/2;u32 now=GetTickCount();
#ifdef DBG
#endif
  for(int i=0;i<4;i++){int X=i<3?x+i*(bw+g):(W_-(q[3].r-q[3].l))/2,Y=H_-(i<3?29:90)*H_/768,cw=q[i].r-q[i].l,ch=q[i].b-q[i].t;
    Rc r;pWR(w[i],&r);if(r.l!=old[i].l||r.t!=old[i].t||r.r!=old[i].r||r.b!=old[i].b){lg("  bar %d at %d %d width %d\r\n",i,r.l-p.l,r.t-p.t,r.r-r.l);old[i]=r;calm[i]=now;}
    if((q[i].l-p.l!=X||q[i].t-p.t!=Y)&&now-calm[i]>300&&r.r-r.l==cw&&r.b-r.t==ch&&pVis(w[i])){pMv(h[i],X,Y,cw,ch);lg("holder %d moved to %d %d width %d\r\n",i,X,Y,cw);}}}
#include "world.h"
static void frame(void*d){
  static u32 nf,np;nf++;np+=painted;int p=painted;painted=0;
#ifdef DBG
  if(on&1)
#endif
  if(p)layout();page=0;unstick();if(bad)return;int next=0;keys(&next);
#ifdef DBG
  static u32 t1,f0,us;u32 t=GetTickCount();
  if(t-t1>1000){u8*s=pSess(),*h=s?pHero(s):0,*c=s?pCam(s):0;lg("t %d frames %d painted %d run %d\r\n",t,nf-f0,np,s?pRun(s):-1);if(h)lg("  hero %d %d %d quests %d\r\n",(int)*(float*)(h+0x70),(int)*(float*)(h+0x74),(int)*(float*)(h+0x78),nt);if(h)lg("  fwd %d %d us/frame %d\r\n",(int)(1000**(float*)(h+0x60)),(int)(1000**(float*)(h+0x68)),nf>f0?us/(nf-f0):0,0);
    static int once;if(nt&&once<2){once++;for(int i=0;i<nt;i++)lg("  tg %s kind %d at %d %d\r\n",(int)tg[i].q,tg[i].kind,(int)tg[i].x,(int)tg[i].z);if(nt)lg("  chosen %s\r\n",(int)track,0,0,0);}t1=t;f0=nf;np=0;us=0;}
  {static int st;static u32 t0;if(p&&!t0)t0=t;
   // time ms, action: 1 key (scan), 2 mark for a picture, 3 cursor to x,y of the map in %, 4 wheel, 5 button, 6 minimap size keys
   
#ifdef TALK
static const struct{u16 t;u8 a;short x,y;}sc[]={{1500,5,1},{1620,5,0},{3300,2,0},{3500,1,1},{5000,2,1},{5200,1,1},{6700,2,2},{6900,1,1},{8400,2,3}};
#else
static const struct{u16 t;u8 a;short x,y;}sc[]={{1500,1,23},{2400,11,811,124},{2600,5,1},{2720,5,0},{3200,2,0},{3650,11,763,124},{3850,5,1},{4000,11,745,150},{4150,11,690,300},{4550,2,1},{5000,11,745,150},{5150,11,763,124},{5300,5,0},{5700,1,23},{6500,1,50},{7700,7,2},{7950,5,1},{8070,5,0},{8500,8},{8600,2,2},{9100,11,600,250},{9300,5,1},{9450,11,560,270},{9600,11,450,300},{9800,5,0},{10200,2,3},{10700,1,50},{11600,1,23},{12500,11,811,124},{12700,5,1},{12820,5,0},{13300,2,4},{13750,11,763,124},{13950,5,1},{14100,11,745,150},{14250,11,690,300},{14650,2,5},{15100,11,745,150},{15250,11,763,124},{15400,5,0},{15800,1,23}};
#endif

   if(t0&&st<sizeof sc/sizeof*sc&&t-t0>sc[st].t){int a=sc[st].a,x=sc[st].x,y=sc[st].y;st++;lg("t %d action %d %d %d\r\n",t-t0,a,x,y);
     if(a==1){keybd_event((u8)MapVirtualKeyA(x,1),x,0,0);}if(a==2)lg("SHOT %d\r\n",x,0,0,0);
     if(a==3){long q[2]={(int)((wR.l+(wR.r-wR.l)*x/100)/2.557f),(int)((wR.t+(wR.b-wR.t)*y/100)/2.557f)};ClientToScreen(GetForegroundWindow(),q);SetCursorPos(q[0],q[1]);}
     if(a==4)mouse_event(0x800,0,0,x,0);if(a==5)mouse_event(x?2:4,0,0,0,0);if(a==7&&x<nt){long q[2]={(int)(((wR.l+wR.r)*.5f+(tg[x].x-wx)/wk)/2.557f),(int)(((wR.t+wR.b)*.5f-(tg[x].z-wz)/wk)/2.557f)};ClientToScreen(GetForegroundWindow(),q);SetCursorPos(q[0],q[1]);lg("to quest %s kind %d track %d auto %d\r\n",(int)tg[x].q,tg[x].kind,tg[x].track,autoT);}if(a==9)allq();if(a==13){on=x;lg("parts on: %d\r\n",x,0,0,0);}if(a==10)eat=x;if(a==11){long q[2]={x,y};ClientToScreen(GetForegroundWindow(),q);SetCursorPos(q[0],q[1]);}if(a==8){lg("chosen %s auto %d\r\n",(int)track,autoT,0,0);}if(a==6&&hp){if(!pAn)pAn=(void*)GetProcAddress(GetModuleHandleA("GFC.dll"),"?AnimateWindow@CFFGFCWnd@@QAE_NKK@Z");if(pAn)for(int i=0;i<3;i++)pAn(hp+(i==1?0x44:i==2?0x88:0),200,x?0x10:0x10010);}}
   static u32 up;static int hk;if(st&&sc[st-1].a==1&&hk!=st){hk=st;up=t;}if(up&&t-up>120){keybd_event((u8)MapVirtualKeyA(sc[hk-1].x,1),sc[hk-1].x,2,0);up=0;}}
  long long q0,q1,qf;QueryPerformanceFrequency(&qf);QueryPerformanceCounter(&q0);
#endif
  int wo=wOpen();if((!p||!show)&&!wo)return;u8*s=pSess();if(!s)return;u8*h=pHero(s),*c=pCam(s);if(!h||!c)return;c=((void*(T*)(void*))V(c,26))(c);if(!c)return; // same way to the camera as the game's compass
  if(dv!=d){tMap=tAt=tTx=tLb=sb=0;dv=d;}
  if(!tMap){if(!load(d)){bad=1;lg("load failed\r\n",0,0,0,0);return;}shown[0]=0;}
  if(!sb&&((long(A*)(void*,u32,void**))V(d,59))(d,1,&sb)<0){sb=0;return;}
  void*bb=0,*rt0=0,*ds=0;if(((long(A*)(void*,u32,u32,u32,void**))V(d,18))(d,0,0,0,&bb)<0)return;struct{u32 f,t,u,p,m,q,w,h;}de;((long(A*)(void*,void*))V(bb,12))(bb,&de);
  if(D0(41)<0){REL(bb);return;}
  ((long(A*)(void*))V(sb,4))(sb);((long(A*)(void*,u32,void**))V(d,38))(d,0,&rt0);((long(A*)(void*,void**))V(d,40))(d,&ds);
  if(rt0!=bb)((long(A*)(void*,u32,void*))V(d,37))(d,0,bb);((long(A*)(void*,void*))V(d,39))(d,0);struct{u32 x,y,w,h;float a,b;}vp={0,0,de.w,de.h,0,1};((long(A*)(void*,void*))V(d,47))(d,&vp);
  setup(d);if(p&&show)draw(d,h,c,(float)de.w,(float)de.h,next);if(wo)drawWorld(d,h,(float)de.w,(float)de.h,next);
  if(rt0!=bb)((long(A*)(void*,u32,void*))V(d,37))(d,0,rt0);((long(A*)(void*,void*))V(d,39))(d,ds);((long(A*)(void*))V(sb,5))(sb);D0(42);REL(rt0);REL(ds);REL(bb);
#ifdef DBG
  QueryPerformanceCounter(&q1);us+=(u32)((int)(q1-q0)/(int)((int)qf/1000000));
#endif
}
static long A present(void*d,void*a,void*b,H w,void*r){if(ready)frame(d);return ((long(A*)(void*,void*,void*,H,void*))V(d,17))(d,a,b,w,r);}
static long A reset(void*d,void*p){REL(sb);return ((long(A*)(void*,void*))V(d,16))(d,p);}
// the compass' OnPaint: tells that the interface is on screen; the old compass is painted only while the minimap is hidden
__attribute__((used)) int __cdecl hide(u8*compass){painted=1;page=compass-0x2b8;return show&&!bad;}
static u8*tramp;
__attribute__((naked)) static void paint(void){__asm__("pushl %ecx\n pushl %ecx\n call _hide\n addl $4,%esp\n popl %ecx\n testl %eax,%eax\n je 1f\n ret\n 1: pushl %esi\n movl %ecx,%esi\n jmp *_cont\n");}
void*cont;
static int patch(u8*p,const char*was,const u8*mask,int n,const u8*now){u32 o;for(int i=0;i<n;i++)if(mask[i]&&p[i]!=(u8)was[i])return 0;if(!now)return 1;if(!VirtualProtect(p,n,64,&o))return 0;memcpy(p,now,n);VirtualProtect(p,n,o,&o);FlushInstructionCache((H)-1,p,n);return 1;}
static void rel(u8*at,u8 op,u8*from,void*to){at[0]=op;*(int*)(at+1)=(int)((u8*)to-from-5);}
#ifdef INJ
#include "hk.h"
__attribute__((used)) static void __cdecl hklog(u32*r,int i){ // r: edi esi ebp esp ebx edx ecx eax, ret, args
  u32*a=(u32*)r[3];int g=i<4;u8*l=(u8*)(i==0||i==1?r[6]:i==2||i==3?r[1]:r[6]);
  if(i==2&&*(int*)(l+0x194)==0)return;
  lg("%s eax %d ecx %x esi %x\r\n",(int)HK[i].s,r[7],r[6],r[1]);
  if(g)lg("   state %d drag %d pressed %d single %d\r\n",*(int*)(l+0x194),l[0x198],*(int*)(l+0x1a4),l[0x1b6]);
  lg("   args %x %x %x %x\r\n",a[1],a[2],a[3],a[4]);if(i==4&&a[2])lg("   code %d kind %d\r\n",((int*)a[2])[2],((int*)a[2])[12],0,0);}
static void hooks(void){static u8 st[16][64];u32 o;VirtualProtect(st,sizeof st,64,&o);
  for(int i=0;i<sizeof HK/sizeof*HK;i++){u8*m=(u8*)GetModuleHandleA(HK[i].m);if(!m)continue;u8*p=m+HK[i].a,*q=st[i];for(int j=0;j<HK[i].n;j++)if(p[j]!=(u8)HK[i].b[j]){lg("other code %s\r\n",(int)HK[i].s,0,0,0);p=0;break;}if(!p)continue;
    int k=0;q[k++]=0x9c;q[k++]=0x60;q[k++]=0x8d;q[k++]=0x44;q[k++]=0x24;q[k++]=0x24;q[k++]=0x89;q[k++]=0x44;q[k++]=0x24;q[k++]=0x0c; // pushfd pushad; lea eax,[esp+36]; mov [esp+12],eax
    q[k++]=0x89;q[k++]=0xe0;q[k++]=0x6a;q[k++]=i;q[k++]=0x50;rel(q+k,0xe8,q+k,hklog);k+=5;q[k++]=0x83;q[k++]=0xc4;q[k++]=8;q[k++]=0x61;q[k++]=0x9d;memcpy(q+k,HK[i].b,HK[i].n);k+=HK[i].n;rel(q+k,0xe9,q+k,p+HK[i].n);
    VirtualProtect(p,HK[i].n,64,&o);rel(p,0xe9,p,q);FlushInstructionCache((H)-1,p,HK[i].n);}}
#endif
#ifdef INJ
static u32 A inj(void*z){static const struct{u16 t;u8 a;short x,y;}sc[]={{1000,1,23},{2200,11,819,74},{2500,5,1},{2620,5,0},{3300,2,0},{3900,11,768,74},{4200,5,1},{4320,5,0},{5000,2,1},{5600,11,811,124},{5900,5,1},{6020,5,0},{6100,5,1},{6220,5,0},{6900,2,2},{7500,11,763,124},{7800,5,1},{8000,11,750,140},{8200,11,690,300},{8700,2,3},{9200,11,745,150},{9400,11,763,124},{9600,5,0},{10200,1,23}};
  for(;;){Sleep(200);u8*s=pSess();if(s&&pRun(s)&&pHero(s))break;}Sleep(5000);hooks();Sleep(1000);u32 t0=GetTickCount();
  for(int i=0;i<sizeof sc/sizeof*sc;i++){while(GetTickCount()-t0<sc[i].t)Sleep(5);int a=sc[i].a,x=sc[i].x,y=sc[i].y;lg("t %d action %d %d %d\r\n",GetTickCount()-t0,a,x,y);
    if(a==1){keybd_event((u8)MapVirtualKeyA(x,1),x,0,0);Sleep(120);keybd_event((u8)MapVirtualKeyA(x,1),x,2,0);}if(a==2)lg("SHOT %d\r\n",x,0,0,0);
    if(a==5)mouse_event(x?2:4,0,0,0,0);if(a==11){long q[2]={x,y};ClientToScreen(GetForegroundWindow(),q);SetCursorPos(q[0],q[1]);}}return 0;}
#endif
static void init(void){
  static int done;if(done)return;done=1;
  GetModuleFileNameA(me,dir,290);int i=0,j=0;for(;dir[i];i++)if(dir[i]=='\\')j=i+1;dir[j]=0;char b[300];wsprintfA(b,"%sScript_Minimap.dll",dir);LoadLibraryA(b); // keep loaded
  eng=GetModuleHandleA("Engine.dll");gam=GetModuleHandleA("Game.dll");H sh=GetModuleHandleA("SharedBase.dll");if(!eng||!gam||!sh)return;
#define P(v,m,n) if(!(v=(void*)GetProcAddress((H)m,n))){lg("no export %s\r\n",(int)n,0,0,0);return;}
  P(pSess,gam,"?GetInstance@gCSession@@SGAAV1@XZ")P(pHero,gam,"?GetHero@gCSession@@QAEPAVeCDynamicEntity@@XZ")P(pRun,gam,"?IsGameRunning@gCSession@@QBE?B_NXZ")P(pCam,gam,"?GetCamera_PS@gCSession@@QAEPAVgCCameraAI_PS@@XZ")
  P(pQM,gam,"?GetInstance@gCQuestManager_PS@@SGPAV1@XZ")P(pQEnt,gam,"?GetEntity@gCQuest_PS@@IBEPAVgCEntity@@ABVbCString@@@Z")P(pIM,gam,"?GetInstance@gCInfoManager_PS@@SGPAV1@XZ")P(pAv,gam,"?IsAvailable@gCInfo_PS@@QBE_NXZ")P(pInv,gam,"?GetInventory@gCInfo_PS@@SGPAVgCInventory_PS@@ABVbCString@@@Z")P(pStk,gam,"?FindStackIndex@gCInventory_PS@@QBEHABVbCString@@W4gEInventoryFindQuality@@KH@Z")P(pDead,gam,"?IsDead@gCQuest_PS@@IBE_NPAVgCEntity@@@Z")
  P(pGui,gam,"?GetGUIManager@gCSession@@QBEPAVgCGUIManager@@XZ")P(pPage,gam,"?IsAnyMainPageOpen@gCGUIManager@@IBE_NXZ")
  H gfc=GetModuleHandleA("GFC.dll");if(!gfc)return;P(pWR,gfc,"?GetWindowRect@CFFGFCWnd@@QBEXAAVbCRect@@@Z")P(pMv,gfc,"?MoveWindow@CFFGFCWnd@@QAEXHHHH@Z")P(pVis,gfc,"?IsWindowVisible@CFFGFCWnd@@QBE_NXZ")
  P(pLoc,eng,"?GetString@eCLocString@@QBE?BVbCUnicodeString@@XZ")P(pWT,sh,"?GetText@bCUnicodeString@@QBEPB_WXZ")P(pWD,sh,"??1bCUnicodeString@@QAE@XZ")
  P(pBs,sh,"??0bCString@@QAE@PBD@Z")P(pBd,sh,"??1bCString@@QAE@XZ")P(pLs,eng,"??0eCLocString@@QAE@ABVbCString@@@Z")P(pLd,eng,"??1eCLocString@@QAE@XZ")
  world=ini("WorldMap",1);zi=ini("Zoom",1);if(zi<0||zi>5)zi=1;rad=zoom[zi];show=ini("Show",1);north=ini("North",0);size=ini("Size",140);if(size<60||size>210)size=140;sz=size;bars=ini("BarsBelow",1);kSmall=ini("KeySmaller",kSmall);kBig=ini("KeyBigger",kBig);kOut=ini("KeyZoomOut",kOut);kIn=ini("KeyZoomIn",kIn);kHide=ini("KeyHide",kHide);kMode=ini("KeyNorth",kMode);kNext=ini("KeyQuest",kNext);
#ifdef INJ
  CreateThread(0,0,inj,0,0,0);return;
#endif
  static const u8 all[16]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},im[11]={1,1,1,1,0,0,0,0,1,1,1};u8 n1[7],n2[11],n3[5];
  u8*pp=eng+0xae1f6,*r1=eng+0xacddd,*r2=eng+0xad374,*op=gam+0xbb8b0;static const char pw[]="\x8b\x51\x44\x56\x50\xff\xd2",rw[]="\x8b\x51\x40\x68\0\0\0\0\x50\xff\xd2",ow[]="\x56\x8b\xf1\xff\x15";
  if(!patch(pp,pw,all,7,0)||!patch(r1,rw,im,11,0)||!patch(r2,rw,im,11,0)||!patch(op,ow,all,5,0)){lg("other game version\r\n",0,0,0,0);return;}
  cont=op+3;n3[0]=0;rel(n3,0xe9,op,paint);patch(op,ow,all,3,0);
  n1[0]=0x56;n1[1]=0x50;rel(n1+2,0xe8,pp+2,present);patch(pp,pw,all,7,n1);
  for(int k=0;k<2;k++){u8*r=k?r2:r1;n2[0]=0x68;memcpy(n2+1,r+4,4);n2[5]=0x50;rel(n2+6,0xe8,r+6,reset);patch(r,rw,im,11,n2);}
  // OnPaint starts with push esi; mov esi,ecx; call [imp] (3+6 bytes): the jump covers 5 bytes, so the call is repeated in a stub
  {static u8 st[16];u32 o;VirtualProtect(st,16,64,&o);memcpy(st,op+3,6);rel(st+6,0xe9,st+6,op+9);FlushInstructionCache((H)-1,st,16);cont=st;}
  patch(op,ow,all,5,n3);
  oMap=(void*)(gam+0xbdf60);if(world&&!slot((void**)(gam+0x32daac),gam+0xbdf60,mapPaint)){world=0;lg("no map page\r\n",0,0,0,0);}
  ready=1;lg("ready\r\n",0,0,0,0);}
static u32 table[256];
void*__cdecl ScriptInitImpl(void){init();return table;}   // empty tables: no scripts of our own
int A DllMain(H h,u32 r,void*x){if(r==1)me=h;return 1;}
