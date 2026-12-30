/* FastMath: installed as PhysXLoader.dll (forwards to PhysXLoader_orig.dll) so it is active before the world and its trees load.
   Patches code in memory only. */
#include "fast.h"
#include "arc.h"
#include "xgen.h"
#include "x.h"
u8 *g_sb,*g_px; u8*g_en; static H lg; static char b[256];
static void L(void){u32 n=0,k;while(b[n])n++;WriteFile(lg,b,n,&k,0);}
static int same(const u8*a,const char*s,int n){for(int i=0;i<n;i++)if(a[i]!=(u8)s[i])return 0;return 1;}
static void put(u8*p,const u8*s,int n){u32 o,k;VirtualProtect(p,16,0x40,&o);for(int i=n-1;i>=0;i--)((volatile u8*)p)[i]=s[i];VirtualProtect(p,16,o,&k);FlushInstructionCache(GetCurrentProcess(),p,16);}
static void rel(u8*p,u8 op,void*to){u8 c[5];c[0]=op;*(int*)(c+1)=(u8*)to-(p+5);put(p,c,5);}
static void apply(int m,u8*base){ int ok=0,bad=0; for(u32 i=0;i<NH;i++)if(hooks[i].m==m){u8*p=base+hooks[i].rva;
   if(same(p,hooks[i].sig,5)){rel(p,0xe9,hooks[i].fn);ok++;}else{bad++;wsprintfA(b,"skip %s: unexpected code\r\n",hooks[i].name);L();}}
  wsprintfA(b,"module %d: %d functions replaced, %d skipped\r\n",m,ok,bad);L(); }
/* Machine-translated functions (tools in translate/): the whole x87 function is replaced by its SSE2 copy. */
static int xapply(const XMOD*m){ u8*base=GetModuleHandleA(m->name); int ok=0,kept=0; if(!base)return 0; u8*c=xload(m,base,0); if(!c){wsprintfA(b,"%s: other version, not translated\r\n",m->name);L();return 1;}
  for(u32 i=0;i<m->nf;i++){u8*p=base+m->ft[i][0]; if(*p==0xe9)kept++; else{rel(p,0xe9,c+m->ft[i][1]);ok++;}} wsprintfA(b,"%s: %d functions translated, %d already replaced\r\n",m->name,ok,kept);L(); return 1; }
/* Merge the fixed-size catch-up ticks of one particle system into one step of equal total time. */
static void*g_ftol;
__attribute__((naked)) static void tickmerge(void){__asm__("call *_g_ftol; cmpl $1,%eax; jle 1f; cvtsi2ss %eax,%xmm0; mulss 16(%esp),%xmm0; movss %xmm0,16(%esp); movl $1,%eax; 1: ret");}
static u32 xdone;
static void xall(void){ for(u32 i=0;i<NXM;i++)if(!(xdone>>i&1)){ if(xmods[i].name[0]=='P'&&!g_px){ H h=GetModuleHandleA("PhysXCore.dll"); if(!h)continue; g_px=h; apply(2,h); } if(xapply(&xmods[i]))xdone|=1u<<i; } }
static u32 A late(void*x){ (void)x; for(int n=0;n<3000&&xdone!=(1u<<NXM)-1;n++){ xall(); Sleep(100);} return 0; }
static void archives(void){ u8*f=(u8*)GetModuleHandleA("FileSystem.dll"); H k=GetModuleHandleA("kernel32.dll"); if(!f){wsprintfA(b,"archives: FileSystem.dll not loaded, skipped\r\n");L();return;}
  for(u32 i=0;i<NARC;i++)if(*(void**)(f+arch[i].iat)!=GetProcAddress(k,arch[i].name)){wsprintfA(b,"archives: unexpected import %s, skipped\r\n",arch[i].name);L();return;}
  for(u32 i=0;i<NARC;i++){u32 o,n;void**q=(void**)(f+arch[i].iat);VirtualProtect(q,4,4,&o);*(void*volatile*)q=arch[i].fn;VirtualProtect(q,4,o,&n);} wsprintfA(b,"archives: handles kept open\r\n");L(); }
int A DllMain(H h,u32 why,void*r){ (void)r; if(why!=1)return 1; DisableThreadLibraryCalls(h);
  g_ftol=0; lg=CreateFileA("FastMath.log",0x40000000,3,0,2,0,0);
  g_sb=GetModuleHandleA("SharedBase.dll"); g_en=GetModuleHandleA("Engine.dll"); if(!g_sb||!g_en)return 1;
  u8*p=g_sb+0x2d851; if(same(p,"\x75\x37",2)){put(p,(const u8*)"\xeb\x37",2);wsprintfA(b,"clock: affinity calls removed\r\n");L();}
  g_skinend=g_en+0x35ec3c; g_found=g_en+0x33dd03; g_nofound=g_en+0x33dd67;
  apply(0,g_sb); apply(1,g_en); archives();
  p=g_en+0x16d73c; if(p[0]==0xe8&&p+5+*(int*)(p+1)==g_en+0x3c1d20){g_ftol=g_en+0x3c1d20;rel(p,0xe8,tickmerge);wsprintfA(b,"particles: catch-up ticks merged\r\n");L();}
  xall(); CreateThread(0,0,late,0,0,0); return 1; }
