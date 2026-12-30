/* Compares every replacement with the original machine code on random input, and times both. */
#include "fast.h"
#include "arc.h"
u8 *g_sb,*g_px; u8*g_en; static H out; static char b[400]; static void L(void){u32 n=0,k;while(b[n])n++;WriteFile(out,b,n,&k,0);}
static u32 seed=1; static u32 R(void){seed=seed*1664525u+1013904223u;return seed>>8;}
static u32 rs; static int __cdecl myrand(void){rs=rs*0x343fd+0x269ec3;return (rs>>16)&0x7fff;}
static float F(float a,float c){return a+(c-a)*((R()&0xffff)/65535.0f);}
static float in0[64],in1[64],in2[64],x0[128],x1[128];
static int close(float a,float c){ if(*(u32*)&a==*(u32*)&c)return 1; float d=a-c,m=(a<0?-a:a)+(c<0?-c:c); if(d<0)d=-d; return d<=m*2e-4f+2e-3f; }
static float fold(int(*f)(void),int*r){return 0;}
typedef __attribute__((thiscall)) int T1(void*,void*); typedef __attribute__((thiscall)) int T2(void*,void*,void*); typedef __attribute__((thiscall)) int T3(void*,void*,void*,void*);
typedef __attribute__((thiscall)) int TPF(void*,void*,float); typedef __attribute__((thiscall)) int TFP(void*,float,void*); typedef __attribute__((thiscall)) int TFFP(void*,float,float,void*); typedef __attribute__((thiscall)) float TF(void*);
static u32 cont[2000]; static u8 obj[2][0x400]; static u8 nodes[64][20];
static u8 an[9*0x24]; static u32 prims[64];
__attribute__((used)) static volatile u32 bz[8]; static NODE an2[9]; static float dsk[96][8],*dbase=dsk[0]; static int didx[96]; static float ident[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
static u32 nv[3]; static float npt[40][4]; static float*nptr[40]; static u8 nent[3*0x54],nglob[0x20]; static u32 mm[3]; static void*fobj[4];
static float sk0[160],sk1[160]; static u8 skg[0x40],skt[0x20],ska[0x90],sks[0x20],bones[4*68]; static u32 sktab[8],skix[10],skw[60]; static void*skl[1]; static void*skvt[2]; static int A sk3(void){return 3;}
__attribute__((thiscall)) static float ALIGN meshcb(void*m,float*d){ float c[9]={0}; NODE*t=an2; ao_factor(t,d,c,ident); return d[7]=c[0]+c[3]; }
static void*meshvf[4]={0,0,0,meshcb}; static void**meshvt=meshvf;
static int call(int i,void*fn,int side){ /* in-place object copies per side */
  float*t=side?x1:x0; const char*n=hooks[i].name; (void)n; u8*o=obj[side];
  switch(i){
   case 0: ((TPF*)fn)(in0,t,in1[0]);return 0;
   case 1:case 2:case 3:case 6: case 9: ((T1*)fn)(t,in1);return 0;
   case 4:case 5: ((T2*)fn)(in0,t,in1);return 0;
   case 7:case 8: t[0]=((TF*)fn)(in0);return 0;
   case 10:case 11:case 12: return ((T1*)fn)(in0,in1)&255;
   case 13:case 14:case 15: ((T2*)fn)(t,in1,in2);return 0;
   case 16: ((T2*)fn)(t,in1,in2);return 0;
   case 17: rs=seed; ((T1*)fn)(in0,t);return 0;
   case 18: { double v=in0[0]<0?-in0[0]:in0[0]; __asm__ volatile("fldl %1; call *%2; fstps %0":"=m"(t[0]):"m"(v),"r"(fn):"eax","ecx","edx","memory","cc");return 0;}
   case 19:case 20: ((TFP*)fn)(o,in0[60],t);return 0;
   case 21: ((TFFP*)fn)(o,in0[60],in0[61],t);return 0;
   case 22: return ((T1*)fn)(o,in1);
   case 23:case 24:case 26: ((T2*)fn)(in0,t,in1);return 0;
   case 25: ((TPF*)fn)(in0,t,in1[0]);return 0;
   case 27: ((T1*)fn)(o,nodes[0]);return 0;
   case 28: return ((T3*)fn)(o,in0,in1,in2);
   case 29: t[0]=((__attribute__((thiscall)) float(*)(void*,void*))fn)(in0,in1);return 0;
   case 30: ((T1*)fn)(t,in1);return 0;
   case 31: ((T2*)fn)(in0,(void*)(seed%9),t);return 0;
   case 32: return ((__attribute__((thiscall)) int(*)(void*))fn)(in0)&255;
   case 33: ((__attribute__((thiscall)) int(*)(void*,float))fn)(t,in1[0]);return 0;
   case 34: ((__attribute__((thiscall)) int(*)(void*))fn)(t);return 0;
   case 35:case 36:case 37: return ((T1*)fn)(in0,in1)&255;
   case 38: return ((T1*)fn)(o,in1);
   case 39: *(void**)(o+0x44)=in0; t[0]=((__attribute__((thiscall)) float(*)(void*,int,int))fn)(o,seed%4,seed%3);return 0;
   case 40: ((T2*)fn)(in0,t,in1);return 0;
   case 41: ((T2*)fn)(in0,t,in1);return 0;
   case 42: ((T2*)fn)(o,an,o+0x90);return 0;
   case 43: { __asm__ volatile("pushl %2; call *%3"::"c"(in0),"a"(in1),"r"(t),"r"(fn):"edx","memory","cc"); return 0;}
   case 44: { __asm__ volatile("pushl %2; call *%3"::"c"(in0),"a"(t),"r"(in1),"r"(fn):"edx","memory","cc"); return 0;}
   case 45: return call(18,fn,side);
   case 46: { __asm__ volatile("pushl %2; call *%3"::"c"(in0),"a"(t),"r"(in1),"r"(fn):"edx","memory","cc"); return 0;}
   case 47: { __asm__ volatile("pushl %3; call *%4":"=a"(n):"c"(in0),"d"(in1),"r"(t),"r"(fn):"memory","cc"); return (void*)n!=(void*)t;}
   case 48: { bz[0]=(u32)in0;bz[1]=(u32)(in0+4);bz[2]=(u32)(in0+8);bz[3]=(u32)(in0+12);bz[4]=(u32)t;bz[5]=*(u32*)&in0[60];bz[6]=(u32)fn; __asm__ volatile("pushl %%ebx; pushl _bz+20; pushl _bz+16; movl _bz,%%edi; movl _bz+4,%%esi; movl _bz+8,%%edx; movl _bz+12,%%ecx; call *_bz+24; popl %%ebx":::"eax","ecx","edx","esi","edi","memory","cc"); return 0;}
   case 49: { int r; __asm__ volatile("pushl %2; pushl %3; call *%4":"=a"(r):"a"(seed%3),"r"(nv),"r"(in1),"S"(fn):"ecx","edx","memory","cc"); return r&255;}
   case 50: { __asm__ volatile("call *%1"::"S"(t),"r"(fn):"eax","ecx","edx","memory","cc"); return 0;}
   case 51:case 52: for(int k=0;k<9;k++)t[k]=in1[k]*.02f; ((T3*)fn)(an2,in0,t,ident); return 0;
   case 53: { for(int k=0;k<96;k++)dsk[k][7]=-1; ((T1*)fn)(an2,&meshvt); for(int k=0;k<96;k++)t[k]=dsk[k][7]; return 0;}
   case 54:case 57: { u8*q=(u8*)t; return (u8*)((void*(__cdecl*)(void*,void*,u32))fn)(q+mm[0],q+mm[1],mm[2])-q; }
   case 55: { float*v=side?sk1:sk0; *(float**)(skg+0x10)=v; *(float**)(skg+0x14)=v+30; *(float**)(skg+0x18)=(mm[0]&1)?v+60:0; if(!side)((__attribute__((thiscall)) int(*)(void*,void*,void*,void*,void*))fn)(skt,0,ska,0,0); else e_Skin(skt,sks); for(int k=0;k<100;k++)t[k]=v[k]; return 0;}
   case 56: { u32*e=(u32*)obj[0]; int s0=mm[0]%5,n0=mm[1]%40; if(side)return e_Find((u8*)fobj,s0,n0,mm[2]%50); for(;s0<n0;s0++)if(e[5*s0+4]==mm[2]%50)return s0; return -1; }
  } return 0; }
static void setup(int i){ for(int k=0;k<64;k++){in0[k]=F(-50,50);in1[k]=F(-50,50);in2[k]=F(-3,3);} if(R()%8==0)in1[0]=in0[0];
  if(i==10||i==11){in0[0]=F(1,60);in1[0]=F(1,60);} if(i==12)for(int k=0;k<6;k++)in0[4*k+3]=F(500,5000);
  if(i==14&&R()%2){in2[3]=in2[7]=in2[11]=0;in2[15]=1;} if(i==14&&R()%9==0){in2[3]=in2[7]=in2[11]=in2[15]=0;}
  if(i==17){ if(R()%5==0)for(int k=0;k<3;k++)in0[3+k]=in0[k]; }
  for(int k=0;k<128;k++)x0[k]=x1[k]=in0[k&63];
  for(int s=0;s<2;s++){u8*o=obj[s];memset(o,0,0x400);}
  if(i==19||i==20){ int st=i==19?5:4,n=R()%6; float t=0; for(int k=0;k<n;k++){in0[k*st]=t;t+=(R()%4)*0.2f;} in0[60]=(R()%3)?F(-.2f,1.4f):in0[(n?R()%n:0)*st]; for(int s=0;s<2;s++){*(void**)obj[s]=in0;*(int*)(obj[s]+4)=n;} }
  if(i==21){in0[60]=F(0,3);in0[61]=in0[60]+F(-.3f,3);float r[12];for(int k=0;k<12;k++)r[k]=F(0,1);float p=F(-.2f,3),q=F(-.2f,3);u8 f=R()&1,g=R()&1;
    for(int s=0;s<2;s++){u8*o=obj[s];o[0x1ec]=f;o[0x1ed]=g;*(float*)(o+0x1f0)=p;*(float*)(o+0x1f4)=q;for(int k=0;k<4;k++){*(float*)(o+0x1fc+4*k)=r[k];*(float*)(o+0x210+4*k)=r[4+k];}} }
  if(i==22){ for(int k=0;k<6;k++)for(int c=0;c<4;c++){float v=c<3?F(-1,1):F(0,120);for(int s=0;s<2;s++)*(float*)(obj[s]+0x60+16*k+4*c)=v;} for(int k=0;k<18;k++){u8 v=R()%6,w=R()%6;for(int s=0;s<2;s++){obj[s][0xc0+k]=v;obj[s][0xd2+k]=w;}} }
  if(i==27){ /* 7 inner nodes, 8 leaves */ for(int k=0;k<7;k++){s16*c=(s16*)nodes[k];u16*e=(u16*)(nodes[k]+6);for(int j=0;j<3;j++){c[j]=(s16)F(-3000,3000);e[j]=(u16)F(1000,9000);}
      for(int j=0;j<2;j++){int ch=2*k+1+j;*(u32*)(nodes[k]+12+4*j)=ch<7?(u32)nodes[ch]:(u32)(((ch-7)<<1)|1);}}
    float h[6]={F(0,40),F(0,40),F(0,40),0,0,0},mid[3]={F(-50,50),F(-50,50),F(-50,50)}; float d[3]={h[0]*(R()&1?1:-1),h[1]*(R()&1?1:-1),h[2]*(R()&1?1:-1)}; u32 fl=R()%4?0:5;
    for(int s=0;s<2;s++){u8*o=obj[s];*(u32*)(o+4)=fl;for(int j=0;j<3;j++){*(float*)(o+0x28+4*j)=h[j];*(float*)(o+0x34+4*j)=d[j];*(float*)(o+0x40+4*j)=mid[j];*(float*)(o+0x6c+4*j)=.01f;*(float*)(o+0x78+4*j)=.005f;}
      *(u32*)(o+0x90)=100;*(u32*)(o+0x94)=0;*(u32**)(o+0x98)=cont+s*500;} memset(cont,0,sizeof cont); }
  if(i==32){int k=R()%9; if(k<3)in0[3+k]=(float)*(double*)(g_sb+0xaa600); else if(k<6)in0[k-3]=(float)*(double*)(g_sb+0xaa610);}
  if(i==34&&R()%9==0){x0[0]=x0[1]=x0[2]=x1[0]=x1[1]=x1[2]=0;}
  if(i==35||i==36||i==37){ for(int k=0;k<3;k++){ if(i<37){in0[3+k]=in0[k]+F(0,90);} else in1[3+k]=in1[k]+F(0,40);} if(i==35){in1[0]=F(0,20);} if(i==37)for(int k=0;k<6;k++)in0[4*k+3]=F(0,4000); }
  if(i==38){ in1[0]=F(0,40); for(int k=0;k<6;k++)for(int c=0;c<4;c++){float v=c<3?F(-1,1):F(0,150);for(int s=0;s<2;s++)*(float*)(obj[s]+0x60+16*k+4*c)=v;} }
  if(i==42){ for(int k=0;k<64;k++)prims[k]=k*7+1; /* root, pair, 2 pairs */ for(int k=0;k<7;k++){float*v=(float*)(an+k*0x24);for(int j=0;j<3;j++){v[j]=F(-60,10);v[3+j]=v[j]+F(10,90);}
      *(u32*)(an+k*0x24+0x18)=k==0?(u32)(an+0x24):k==1?(u32)(an+3*0x24):k==2?(u32)(an+5*0x24)|1:0; *(u32**)(an+k*0x24+0x1c)=prims+k*3; *(u32*)(an+k*0x24+0x20)=R()%4;}
    float h[3]={F(0,40),F(0,40),F(0,40)},m[3]={F(-50,50),F(-50,50),F(-50,50)},d[3]; for(int j=0;j<3;j++)d[j]=h[j]*(R()&1?1:-1);
    for(int s=0;s<2;s++){u8*o=obj[s];for(int j=0;j<3;j++){*(float*)(o+0x28+4*j)=h[j];*(float*)(o+0x34+4*j)=d[j];*(float*)(o+0x40+4*j)=m[j];}
      *(u32*)(o+0x90)=100;*(u32*)(o+0x94)=0;*(u32**)(o+0x98)=cont+s*500;} memset(cont,0,sizeof cont); }
  if(i==43||i==44)for(int k=0;k<3;k++)in0[k]=F(-1,1);
  if(i==48)in0[60]=F(0,1);
  if(i==49){ int n=R()%12; for(int k=0;k<n;k++){nptr[k]=npt[k];for(int j=0;j<3;j++)npt[k][1+j]=in1[j]+F(-9,9);} nv[1]=(u32)nptr;nv[2]=(u32)(nptr+n); *(void**)(g_en+0x6cd2f4)=nglob; *(void**)(nglob+0x10)=nent; *(void**)(nglob+0x14)=nent+sizeof nent; *(float*)(nglob+0x1c)=F(.1f,1); for(int k=0;k<3;k++){*(float*)(nent+k*0x54+0x48)=F(0,8);*(float*)(nent+k*0x54+0x4c)=F(0,8);} }
  if(i>=51&&i<=53){ int nl=i==53?12:4; memset(an2,0,sizeof an2); for(int k=0;k<96;k++){ float*d=dsk[k]; for(int j=0;j<3;j++){d[j]=F(-20,20)+(k/12)*3;d[3+j]=F(-1,1);} f_Normalize((V3*)(d+3)); d[6]=R()%6?F(0,9):0; didx[k]=k; }
    for(int j=0;j<3;j++)in0[3+j]=F(-1,1); f_Normalize((V3*)(in0+3)); an2[0].fl=8; for(int k=0;k<9;k++){ NODE*q=an2+k; for(int j=0;j<3;j++){q->pos[j]=F(-30,30);q->nrm[j]=F(-1,1);} q->area=R()%4?F(0,200):0; if(k){ q->fl=R()%7?10:2; q->disks=&dbase; q->idx=didx+(k-1)*nl; q->n=nl; an2[0].ch[k-1]=R()%8||i==53?q:0; } } }
  if(i==54||i==57){ mm[0]=R()%200;mm[1]=R()%200;mm[2]=R()%(R()%2?300:40); }
  if(i==55){ mm[0]=R(); for(int k=0;k<160;k++)sk0[k]=sk1[k]=F(-5,5); memset(ska,0,sizeof ska); for(int k=0;k<16;k++)*(float*)(ska+0x44+4*k)=k%5?0:1; for(int k=0;k<68;k++)((float*)bones)[k]=F(-2,2); int c=0; for(int k=0;k<4;k++){sktab[2*k]=c;sktab[2*k+1]=R()%4;c+=sktab[2*k+1];} for(int k=0;k<12;k++){skw[3*k+1]=0;*(float*)&skw[3*k+1]=F(0,1);skw[3*k+2]=R()%4;} for(int k=0;k<10;k++)skix[k]=R()%4;
    *(void**)(skt+4)=skg;*(u32*)(skt+0xc)=0;*(void**)(skt+0x14)=bones; *(void**)(skg+0x1c)=skix;*(u32*)(skg+0x28)=10;*(u32*)(skg+0x34)=1;*(void**)(skg+0x3c)=skl;skl[0]=sks;skvt[1]=sk3;*(void**)sks=skvt;*(void**)(sks+0xc)=sktab;*(void**)(sks+0x18)=skw; }
  if(i==56){ mm[0]=R();mm[1]=R();mm[2]=R(); fobj[2]=obj[0]; for(int k=0;k<200;k++)((u32*)obj[0])[k]=R()%50; }
  if(i==28){ u8 c=R()&1; float o3[3],w0=F(-.1f,.8f),w1=F(-.1f,.8f),T=F(-5,60); float dr[3]={F(-1,1),F(-1,1),F(-1,1)}; for(int j=0;j<3;j++)o3[j]=in0[j]+w0*(in1[j]-in0[j])+w1*(in2[j]*15-in0[j])-T*dr[j]; for(int j=0;j<3;j++)in2[j]*=15;
    for(int s=0;s<2;s++){u8*o=obj[s];o[0x8d]=c;*(float*)(o+0x88)=0;for(int j=0;j<3;j++){*(float*)(o+0x10+4*j)=o3[j];*(float*)(o+0x1c+4*j)=dr[j];}} }
}
static H load(const char*n){H h=LoadLibraryExA(n,0,1);wsprintfA(b,"%s %08x err %u\n",n,(u32)h,h?0:GetLastError());L();return h;}
static u8 ba[70000],bb[70000];
static void arctest(void){ const char*pk="Data\\_compiledPhysic.pak"; int bad=0; H r[4],v[4]; for(int k=0;k<4;k++){r[k]=CreateFileA(pk,0x80000000u,3,0,3,0,0);v[k]=a_Create(pk,0x80000000u,3,0,3,0x10000000,0);} long long sz=0,s2=0; GetFileSizeEx(r[0],&sz);a_Size(v[0],&s2); if(sz!=s2||!VX(v[0])||npak!=1)bad+=1000000;
  for(int n=0;n<6000;n++){ int k=R()%4; long long a=0,c=0; u32 g=0,h=0; u32 how=R()%3; long long d=how==0?(long long)(R()%146000)*1024:how==1?(long long)(R()%5000)-2500:-(long long)(R()%60000); int q=SetFilePointerEx(r[k],d,&a,how),w=a_Seek(v[k],d,&c,how); if(q!=w||(q&&a!=c))bad++;
    u32 len=R()%(R()%3?600:65000); q=ReadFile(r[k],ba,len,&g,0);w=a_Read(v[k],bb,len,&h,0); if(q!=w||g!=h)bad++; for(u32 j=0;j<g;j++)if(ba[j]!=bb[j]){bad++;break;} }
  long long f,t0,t1,t2; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); for(int n=0;n<2000;n++)CloseHandle(CreateFileA(pk,0x80000000u,3,0,3,0x10000000,0)); QueryPerformanceCounter(&t1); for(int n=0;n<2000;n++)a_Close(a_Create(pk,0x80000000u,3,0,3,0x10000000,0)); QueryPerformanceCounter(&t2);
  for(int k=0;k<4;k++)a_Close(v[k]); int us=0; for(int k=0;k<1024;k++)us+=vf[k].used;
  wsprintfA(b,"archive test: bad %d of 6000, leaked %d, open+close old %d ns new %d ns\n",bad,us,(int)((double)(t1-t0)*5e5/(double)f),(int)((double)(t2-t1)*5e5/(double)f));L(); }
/* loose-file misses: same answer and error as Windows, and a new file is seen at once */
static void misstest(void){ static const char*const f[]={"C:/fmt/Data/a.txt","C:/fmt/Data/A.TXT","C:\\fmt\\data\\b.txt","C:/fmt/Data/no/x.txt","C:/fmt/Data/sub/c.txt","C:/fmt/Data/sub","C:/fmt/Data/zzz.pak","C:/fmt/Data/","C:/fmt/a.txt","C:/fmt/Data/no/deep/x"}; int bad=0,k;
  a_MkDir("C:/fmt",0);a_MkDir("C:/fmt/Data",0);a_MkDir("C:/fmt/Data/sub",0);
  for(int st=0;st<4;st++){ if(st==1)a_Close(a_Create("C:/fmt/Data/a.txt",0x40000000,3,0,2,0,0)); if(st==2){a_Copy("C:/fmt/Data/a.txt","C:/fmt/Data/sub/c.txt",0);a_Move("C:/fmt/Data/a.txt","C:/fmt/Data/b.txt",1);} if(st==3){a_Delete("C:/fmt/Data/b.txt");a_MkDir("C:/fmt/Data/no",0);}
    for(int rp=0;rp<2;rp++)for(k=0;k<10;k++){ H a=CreateFileA(f[k],0x80000000u,3,0,3,0,0); u32 e=a==(H)-1?GetLastError():0; H c=a_Create(f[k],0x80000000u,3,0,3,0,0); u32 g=c==(H)-1?GetLastError():0; if((a==(H)-1)!=(c==(H)-1)||e!=g){bad++;wsprintfA(b,"miss diff st %d %s: %d %d\n",st,f[k],e,g);L();} if(a!=(H)-1)CloseHandle(a); if(c!=(H)-1)a_Close(c); } }
  a_Delete("C:/fmt/Data/sub/c.txt");a_RmDir("C:/fmt/Data/sub");a_RmDir("C:/fmt/Data/no");a_RmDir("C:/fmt/Data");a_RmDir("C:/fmt");
  long long q,t0,t1,t2; QueryPerformanceFrequency(&q); static const char*m="C:/Program Files (x86)/Steam/steamapps/common/Gothic 3 Forsaken Gods/Data/_compiledImage/level/none.ximg"; QueryPerformanceCounter(&t0); for(k=0;k<500;k++)CreateFileA(m,0x80000000u,3,0,3,0,0); QueryPerformanceCounter(&t1); for(k=0;k<500;k++)a_Create(m,0x80000000u,3,0,3,0,0); QueryPerformanceCounter(&t2);
  wsprintfA(b,"miss test: bad %d of 80, hits %d, old %d ns new %d ns\n",bad,neg_hits,(int)((double)(t1-t0)*2e6/(double)q),(int)((double)(t2-t1)*2e6/(double)q));L(); }
void ALIGN start(void){ out=CreateFileA("C:\\fmtest.txt",0x40000000,3,0,2,0,0);
  g_sb=load("SharedBase.dll");g_en=load("Engine.dll");g_px=load("PhysXCore.dll"); if(!g_sb||!g_en||!g_px)ExitProcess(1);
  u32 o;u8*p=g_sb+0x75f72;VirtualProtect(p,16,0x40,&o);p[0]=0xe9;*(int*)(p+1)=(u8*)myrand-(p+5);
  p=g_en+0x4129b4;VirtualProtect(p,4,4,&o);*(u32*)p=(u32)(g_sb+0x11f40); /* import used by FrustumSphere */
  static const struct{u32 iat;const char*n;} im[]={{0x41251c,"?SetVector@bCVector@@QAEXABV1@@Z"},{0x412738,"?Scale@bCVector@@QAEXM@Z"},{0x412760,"?InvTranslate@bCVector@@QAEXABV1@@Z"},{0x412868,"?GetSquareMagnitude@bCVector@@QBEMXZ"},{0x4128cc,"?Normalize@bCVector@@QAEABV1@XZ"},{0x4129cc,"g_fEpsilon"},{0x412a38,"?Transform@bCVector@@QAEXABVbCMatrix@@@Z"},{0x412a48,"?TransformDirection@bCVector@@QAEXABVbCMatrix@@@Z"},{0x413708,"g_fPI"}};
  for(u32 i=0;i<9;i++){ void*a=GetProcAddress(g_sb,im[i].n); if(!a){wsprintfA(b,"missing %s\n",im[i].n);L();} p=g_en+im[i].iat;VirtualProtect(p,4,4,&o);*(void**)p=a; }
  wsprintfA(b,"pi %08x eps %08x\n",**(u32**)(g_en+0x413708),**(u32**)(g_en+0x4129cc));L();
  arctest(); misstest();
  u8*mb[3]={g_sb,g_en,g_px}; long long f,t0,t1,t2; QueryPerformanceFrequency(&f);
  for(u32 i=0;i<NH;i++){ u8*orig=mb[hooks[i].m]+hooks[i].rva; int bad=0,rb=0,ones=0; float ea=0,eb=0; int sg=1; int NN=i>=51&&i<=53?2000:i>=46?10000:6000; for(int k=0;k<5;k++)if(((u8*)orig)[k]!=(u8)hooks[i].sig[k])sg=0;
    if(i==55)orig=g_en+0x35e590; for(int n=0;n<NN;n++){ setup(i); int r0=call(i,orig,0),r1=call(i,hooks[i].fn,1); if(r0!=r1)rb++; if(r0)ones++;
      int k,d=0; for(k=0;k<128;k++)if(!close(x0[k],x1[k])){if(!d&&!bad){ea=x0[k];eb=x1[k];}d=1;}
      if(i==27||i==42){ if(*(u32*)(obj[0]+0x94)!=*(u32*)(obj[1]+0x94))d=1; for(k=0;k<14;k++)if(cont[k]!=cont[500+k])d=1; ones+=*(u32*)(obj[0]+0x94)?1:0;}
      if(i==28&&r0&&r1)for(k=0x50;k<0x5c;k+=4)if(!close(*(float*)(obj[0]+k),*(float*)(obj[1]+k)))d=1;
      bad+=d; }
    setup(i); QueryPerformanceCounter(&t0);for(int n=0;n<NN;n++)call(i,orig,0);QueryPerformanceCounter(&t1);for(int n=0;n<NN;n++)call(i,hooks[i].fn,1);QueryPerformanceCounter(&t2);
    if(i==55)orig=0; int na=(int)((double)(t1-t0)*(1e9/NN)/(double)f),nb=(int)((double)(t2-t1)*(1e9/NN)/(double)f);
    wsprintfA(b,"%-14s sig %d  value mismatches %5d  result mismatches %4d  (nonzero %5d)  old %5d ns  new %4d ns  first %08x %08x\n",hooks[i].name,sg,bad,rb,ones,na,nb,*(u32*)&ea,*(u32*)&eb);L(); }
  wsprintfA(b,"parallel jobs %d, workers %d\n",ao_par,j_w);L();
  wsprintfA(b,"DONE\n");L();ExitProcess(0); }
