// the detailed world map on the game's own map page: drawn over the picture of the item "world map"
static void*wmap; static u32 wmSeen; static int world=1,mOver,mDown,mClick; static struct{long x,y;}mPos; static float wk,wt,wx,wz; static Rc wR; static void*tLb;
static const struct{const char*key;float x,z;}town[12]={{"MAP_World_Myrtana_Ardea_01",88204,-10446},{"MAP_World_Myrtana_Silden_01",-31949,75797},{"MAP_World_Myrtana_Geldern_01",-59744,40504},{"MAP_World_Myrtana_Gotha_01",33764,46507},{"MAP_World_Myrtana_Faring_01",56175,54505},{"MAP_World_Myrtana_Vangard_01",82655,38355},
 {"MAP_World_Myrtana_KapDun_01",52125,-28032},{"MAP_World_Myrtana_Trelis_01",-45300,9200},{"MAP_World_Myrtana_Montera_01",7313,20822},{"GO_Enclave_Okara",-5800,64200},{"GO_Enclave_Nemora",-75300,2900},{"GO_Enclave_Reddock",73300,-9800}};
static int inR(long x,long y){return x>=wR.l&&x<wR.r&&y>=wR.t&&y<wR.b;}
static int wOpen(void){return wmap&&GetTickCount()-wmSeen<250;}
#ifdef DBG
static int eat;
#endif
// the wheel over the map belongs to the map; clicks are left to the game: when it does not see the button go up, it takes no more clicks anywhere
static long A msgs(int c,u32 w,u32*m){
  if(c>=0&&(w&1)&&wOpen()&&mOver){u32 t=m[1];if(t==0x20a){wheel_+=(short)(m[2]>>16);m[1]=0;}
#ifdef DBG
    else if(eat&&t>=0x201&&t<=0x203)m[1]=0;
#endif
  }
#ifdef DBG
  if(c>=0&&(w&1)&&m[1]>=0x201&&m[1]<=0x203)lg("  mouse %d at %d %d\r\n",m[1],(short)m[3],m[3]>>16,0);
#endif

  return CallNextHookEx(0,c,w,m);}
static void rect(void*d,float x0,float y0,float x1,float y1,u32 c0,u32 c1,int across){ // plain or shaded rectangle: c0 -> c1 to the right (across) or down
  float u=(640+64)/(float)aw,v=(512+64)/(float)ah;Vx q[4]={{x0-.5f,y0-.5f,0,1,c0,u,v},{x1-.5f,y0-.5f,0,1,across?c1:c0,u,v},{x0-.5f,y1-.5f,0,1,across?c0:c1,u,v},{x1-.5f,y1-.5f,0,1,c1,u,v}};((long(A*)(void*,u32,u32,void*,u32))V(d,83))(d,5,2,q,28);}
static void uni(void*loc,wc*o,int max){u32 us[8]={0};pLoc(loc,us);const wc*w=pWT(us);int i=0;for(;w&&i<max-1&&w[i];i++)o[i]=w[i];o[i]=0;pWD(us);}
static int lw[12];
static int labels(void*d,int px){
  static int done;if(tLb&&done==px)return 1;if(!tLb&&tex(d,1024,512,1,21,&tLb)<0){tLb=0;return 0;}done=px;
  for(int i=0;i<12;i++){u32 s[8]={0},l[8]={0};wc t[48];pBs(s,town[i].key);pLs(l,s);uni(l,t,48);pLd(l);pBd(s);lw[i]=raster(t,px,1|0x20|0x800);blit(tLb,(i&1)*512,(i>>1)*80,80);}
  return 1;}
static void clip(void*d,int on){long r[4]={wR.l,wR.t,wR.r,wR.b};if(on)((long(A*)(void*,void*))V(d,75))(d,r);DS(174,on);}
static int titleOf(const char*q,wc*o){for(int i=0;i<run;i++)if(same(cs((u8*)Q[i]+12),q)){uni((u8*)Q[i]+0x24,o,150);return 1;}o[0]=0;return 0;}
static void drawWorld(void*d,u8*h,float sw,float sh,int next){
  static u32 last,lastq,opened;static int was,hk,moved;static long px,py,sx0,sy0;static wc cap[200],shownW[200];static int capPx;static char capQ[48];
  u32 now=GetTickCount();float dt=(now-last)*.001f;last=now;int fresh=dt>.3f;if(dt>.2f)dt=.2f;if(fresh)opened=now;
  if(!hk){hk=1;SetWindowsHookExA(3,msgs,0,GetCurrentThreadId());}
  Rc r;pWR(wmap,&r);float S=sh/vH;r.l=(int)(r.l*S);r.r=(int)(r.r*S);r.t=(int)(r.t*S);r.b=(int)(r.b*S);wR=r;float w=r.r-r.l,ht=r.b-r.t,u=sh/768; // the interface counts in its own unitsif(w<64||ht<64)return;
  float hx=*(float*)(h+0x70),hz=*(float*)(h+0x78),fx=*(float*)(h+0x60),fz=*(float*)(h+0x68),l=rt(fx*fx+fz*fz);if(l<1e-4f)fx=0,fz=1,l=1;fx/=l;fz/=l;
  float kmax=228000/w,kmin=11;if(ht*kmax>U*N)kmax=U*N/ht;
  if(wk==0){wk=wt=kmax;wx=-5300;wz=42000;}else if(fresh){wk=wt;if(wt<kmax*.9f){wx=hx;wz=hz;}}
  // mouse: the same point the game shows its cursor at
  GetCursorPos(&mPos);ScreenToClient(GetForegroundWindow(),&mPos);long mx=(int)(mPos.x*S),my=(int)(mPos.y*S);
  int over=inR(mx,my);mOver=over;float ox=(r.l+r.r)*.5f,oy=(r.t+r.b)*.5f;u32 pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);int btn=pid==GetCurrentProcessId()&&(GetAsyncKeyState(1)&0x8000)!=0,click=0;
  if(btn&&!was){mDown=over&&!fresh;moved=0;sx0=mx;sy0=my;px=mx;py=my;}
  if(btn&&mDown){if((mx-sx0)*(mx-sx0)+(my-sy0)*(my-sy0)>16*u)moved=1;if(moved){wx-=(mx-px)*wk;wz+=(my-py)*wk;}px=mx;py=my;}
  if(!btn){if(was&&mDown&&!moved)click=1;mDown=0;}was=btn;
  // zoom towards the cursor (or the middle, when it is elsewhere)
  while(wheel_>=120){wheel_-=120;wt/=1.3f;}while(wheel_<=-120){wheel_+=120;wt*=1.3f;}if(wt<kmin)wt=kmin;if(wt>kmax)wt=kmax;
  float ax=over?mx-ox:0,ay=over?my-oy:0,k0=wk;wk+=(wt-wk)*(dt*14>1?1:dt*14);{float e=wt-wk;if(e<.01f&&e>-.01f)wk=wt;}wx+=ax*(k0-wk);wz-=ay*(k0-wk);
  {float a=w*.5f*wk,b=ht*.5f*wk,x0=X0+a,x1=X0+U*N-a,z0=Z1-U*N+b,z1=Z1-b;if(x0<-119300+a)x0=-119300+a;if(x1>108700-a)x1=108700-a;if(x0>x1)x0=x1=(x0+x1)/2;if(wx<x0)wx=x0;if(wx>x1)wx=x1;if(wz<z0)wz=z0;if(wz>z1)wz=z1;}
  if(scan(fresh)||next)quests(next);
#define MX(x) (ox+((x)-wx)/wk)
#define MY(z) (oy-((z)-wz)/wk)
  float a=(float)aw,b=(float)ah;clip(d,1);bind(d,tMap);{float iu=1/(U*N),x0=wx-w*.5f*wk,z1=wz+ht*.5f*wk;Vx q[4];for(int i=0;i<4;i++){float X=i&1?w:0,Y=i&2?ht:0;q[i]=(Vx){r.l+X-.5f,r.t+Y-.5f,0,1,0xffffffff,(x0+X*wk-X0)*iu,(Z1-z1+Y*wk)*iu};}((long(A*)(void*,u32,u32,void*,u32))V(d,83))(d,5,2,q,28);}
  int lp=(int)(14*u);if(lp>44)lp=44;int lab=labels(d,lp);
  bind(d,tAt);for(int i=0;i<12;i++)quad(d,MX(town[i].x),MY(town[i].z),8.5f*u,8.5f*u,0,-1,384,512,128,128,a,b,0xffffffff);
  if(lab){bind(d,tLb);for(int i=0;i<12;i++)quad(d,(int)MX(town[i].x)+.5f,(int)(MY(town[i].z)+(i==11?-8*u-lp*1.35f:8*u)+40)+.5f,256,40,0,-1,(i&1)*512,(i>>1)*80,512,80,1024,512,0xffffffff);}
  bind(d,tAt);
  int hov=-1;float hb=1e30f;for(int i=0;i<nt;i++){float x=MX(tg[i].x)-mx,y=MY(tg[i].z)-my,e=x*x+y*y;if(over&&e<hb&&e<100*u*u)hb=e,hov=i;}
  if(click){if(hov<0)hov=-1;else if(!autoT&&same(tg[hov].q,track))autoT=1;else{autoT=0;cpy(track,tg[hov].q);}if(hov>=0){char hq[48];cpy(hq,tg[hov].q);quests(0);hov=-1;for(int i=0;i<nt;i++)if(same(tg[i].q,hq))hov=i;}}
  int best=-1;float bd=1e30f;for(int pass=0;pass<2;pass++)for(int i=0;i<nt;i++){Tg*t=tg+i;if(t->track!=pass)continue;float x=MX(t->x),y=MY(t->z),s=(t->track?10.f:7.5f)*u;if(i==hov)s*=1.2f;
      quad(d,x,y,s,s,0,-1,128*t->kind,512,128,128,a,b,pass||i==hov?0xffffffff:0xd8ffffff);if(t->track)quad(d,x,y,s*1.35f,s*1.35f,0,-1,512,512,128,128,a,b,0xffffffff);
      float X=t->x-hx,Z=t->z-hz,e=X*X+Z*Z+(t->kind==1?0:1e12f);if(t->track&&e<bd)bd=e,best=i;}
  quad(d,MX(hx),MY(hz),11*u,11*u,fx,-fz,0,512,128,128,a,b,0xffffffff);
  if(hov>=0)best=hov;
  // caption: the quest under the cursor, otherwise the chosen one
  if(best>=0){float X=tg[best].x-hx,Z=tg[best].z-hz;int m=(int)(rt(X*X+Z*Z)/100);m=m<100?m/5*5:m/10*10;wc t[150];static const wc fm[]=L"%s\n%d \x043c";if(titleOf(tg[best].q,t)){wsprintfW(cap,fm,t,m);int cp=(int)(13*u);if(cp>38)cp=38;int i=0;while(cap[i]&&cap[i]==shownW[i])i++;if(cap[i]!=shownW[i]||cp!=capPx){i=0;do shownW[i]=cap[i];while(cap[i++]);capPx=cp;shown[0]=0;text(cap,cp);}else if(shown[0]){shown[0]=0;text(cap,cp);}
      rect(d,r.l,r.b-txH-26*u,r.r,r.b,0x00000000,0xc0000000,0);bind(d,tTx);quad(d,r.l+10*u+256,r.b-txH*.5f-6*u,256,txH*.5f,0,-1,0,0,512,txH,512,256,0xffffffff);bind(d,tAt);}}
  // frame: soft shade inside, dark edge, golden line
  {float e=16*u,x0=r.l,y0=r.t,x1=r.r,y1=r.b;u32 s=0x90000000,g=0xffa8894a,g2=0xff5c4824,k=0xff0c0a07;rect(d,x0,y0,x0+e,y1,s,0,1);rect(d,x1-e,y0,x1,y1,0,s,1);rect(d,x0,y0,x1,y0+e,s,0,0);
   float o=3*u,i=1.4f*u;rect(d,x0,y0,x1,y0+o,k,k,0);rect(d,x0,y1-o,x1,y1,k,k,0);rect(d,x0,y0,x0+o,y1,k,k,0);rect(d,x1-o,y0,x1,y1,k,k,0);
   rect(d,x0+i,y0+i,x1-i,y0+i*2,g,g,0);rect(d,x0+i,y1-i*2,x1-i,y1-i,g2,g2,0);rect(d,x0+i,y0+i,x0+i*2,y1-i,g,g2,0);rect(d,x1-i*2,y0+i,x1-i,y1-i,g,g2,0);}
  {float c=32*S*768/vH/2.557f*vH/768;quad(d,mx+c,my+c,c,c,0,-1,768,512,64,64,a,b,0xffffffff);} // the game's cursor is below the map by now, so it is drawn again
  clip(d,0);
#ifdef DBG
  static u32 lt;if(now-lt>1000){lt=now;lg("world rect %d %d %d %d\r\n",r.l,r.t,r.r,r.b);lg("  cursor %d %d over %d wheel %d\r\n",mx,my,over,wheel_);lg("  scale*100 %d centre %d %d quests %d\r\n",(int)(wk*100),(int)wx,(int)wz,nt);}
#endif
}
static int isWorld(u8*w){u8*m=*(u8**)(w+0x10);if(!m)return 0;const char*s=cs(m+0x18);for(;*s;s++)if(s[0]=='W'&&s[1]=='o'&&s[2]=='r'&&s[3]=='l'&&s[4]=='d')return 1;return 0;}
static void(T*oMap)(void*);
static void T mapPaint(u8*w){if(!world||bad||!isWorld(w)){oMap(w);return;}wmap=w;wmSeen=GetTickCount();if(!tMap||!tAt)oMap(w);}
static int slot(void**p,void*was,void*now){u32 o;if(*p!=was)return 0;VirtualProtect(p,4,4,&o);*p=now;VirtualProtect(p,4,o,&o);return 1;}
