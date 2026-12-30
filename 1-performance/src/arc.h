/* The game reopens the .pak file for every single resource. Keep each archive open once and give out light handles with their own position. */
typedef struct{H h;long long size;u32 ft[6];char name[260];}PAK; typedef struct{volatile long used;PAK*p;long long pos;}VF;
static PAK paks[64]; static int npak; static VF vf[1024]; static u32 vnext; static volatile long plock; static long arc_opens;
static VF*VX(H h){ u32 o=(u32)h-(u32)vf; return o<sizeof vf?(VF*)h:0; }
static int ispak(const char*s){ u32 n=0; while(s[n])n++; if(n<5||n>=260||s[n-4]!='.'||(s[n-3]|32)!='p')return 0; char a=s[n-2],b=s[n-1]; return ((a|32)=='a'&&(b|32)=='k')||(a>='0'&&a<='9'&&b>='0'&&b<='9'); }
/* Before every archive read the game looks for a loose file of the same name; thousands of such misses, each slow under Wine.
   List a folder below \Data\ once and answer "not there" from the list. A list lives 3 seconds and is dropped on any write. */
#define DN 256
#define DF 512
typedef struct{u32 h,tick,n;int state;char s[280];u32 f[DF];}DIRC; static DIRC dirc[DN]; static int dnext; static volatile long dgen; static long neg_hits;
static u32 hsh(const char*s,u32 n){ u32 h=2166136261u; for(u32 i=0;i<n;i++){u8 c=s[i]; if(c>='A'&&c<='Z')c|=32; if(c=='\\')c='/'; h=(h^c)*16777619u;} return h; }
static int same_dir(const char*a,const char*b,u32 n){ for(u32 i=0;i<n;i++){u8 c=a[i],d=b[i]; if(c>='A'&&c<='Z')c|=32; if(d>='A'&&d<='Z')d|=32; if(c=='\\')c='/'; if(d=='\\')d='/'; if(c!=d)return 0;} return a[n]==0; }
static void ddrop(void){ __sync_fetch_and_add(&dgen,1); }
static u32 missing(const char*s){ /* 0 = ask the system, else the Windows error of a sure miss */
  u32 n=0,cut=0; int data=0; for(;s[n];n++){ u8 c=s[n]; if(n>=270||c>=0x80||c=='~'||c=='*'||c=='?')return 0; if(c=='/'||c=='\\'){ if(cut&&n-cut==5&&(s[cut+1]|32)=='d'&&(s[cut+2]|32)=='a'&&(s[cut+3]|32)=='t'&&(s[cut+4]|32)=='a')data=1; cut=n; } } if(!data||!cut||cut+1>=n)return 0;
  static long seen; u32 h=hsh(s,cut),now=GetTickCount(),r=0; while(__sync_lock_test_and_set(&plock,1))Sleep(0);
  if(seen!=dgen){ seen=dgen; for(int i=0;i<DN;i++)dirc[i].state=0; }
  DIRC*d=0; for(int i=0;i<DN;i++)if(dirc[i].state&&dirc[i].h==h&&same_dir(dirc[i].s,s,cut)){d=dirc+i;break;}
  if(!d||now-d->tick>3000){ if(!d){d=dirc+dnext;dnext=(dnext+1)%DN;} u32 fd[82]; char q[284]; for(u32 i=0;i<cut;i++)d->s[i]=q[i]=s[i]; d->s[cut]=0; q[cut]='/';q[cut+1]='*';q[cut+2]=0; d->h=h;d->tick=now;d->n=0;
    H f=FindFirstFileA(q,fd); if(f==(H)-1){ u32 e=GetLastError(); d->state=e==3?2:3; } else { d->state=1; do{ const char*a=(const char*)fd+44; u32 k=0; while(a[k])k++; if(d->n==DF){d->state=3;break;} d->f[d->n++]=hsh(a,k); }while(FindNextFileA(f,fd)); FindClose(f); } }
  if(d->state==2)r=3; else if(d->state==1){ u32 k=hsh(s+cut+1,n-cut-1); r=2; for(u32 i=0;i<d->n;i++)if(d->f[i]==k){r=0;break;} }
  if(r)neg_hits++; __sync_lock_release(&plock); return r; }
static int A a_Delete(const char*s){ int r=DeleteFileA(s); u32 e=GetLastError(); ddrop(); SetLastError(e); return r; }
static int A a_MkDir(const char*s,void*x){ int r=CreateDirectoryA(s,x); u32 e=GetLastError(); ddrop(); SetLastError(e); return r; }
static int A a_RmDir(const char*s){ int r=RemoveDirectoryA(s); u32 e=GetLastError(); ddrop(); SetLastError(e); return r; }
static int A a_Move(const char*s,const char*d,u32 f){ int r=MoveFileExA(s,d,f); u32 e=GetLastError(); ddrop(); SetLastError(e); return r; }
static int A a_Copy(const char*s,const char*d,int f){ int r=CopyFileA(s,d,f); u32 e=GetLastError(); ddrop(); SetLastError(e); return r; }
static H A a_Create(const char*s,u32 acc,u32 sh,void*sa,u32 disp,u32 fl,H tp){
  if(acc!=0x80000000u||disp!=3||!s){ H h=CreateFileA(s,acc,sh,sa,disp,fl,tp); u32 e=GetLastError(); ddrop(); SetLastError(e); return h; }
  u32 ms=missing(s); if(ms){SetLastError(ms);return (H)-1;}
  if(!ispak(s))return CreateFileA(s,acc,sh,sa,disp,fl,tp);
  PAK*p=0; while(__sync_lock_test_and_set(&plock,1))Sleep(0);
  for(int i=0;i<npak&&!p;i++){ const char*a=paks[i].name,*b=s; while(*a&&*a==*b){a++;b++;} if(*a==*b)p=paks+i; }
  if(!p&&npak<64){ H h=CreateFileA(s,acc,sh,sa,disp,fl,tp); if(h==(H)-1){__sync_lock_release(&plock);SetLastError(2);return h;}
    PAK*q=paks+npak; q->h=h; if(GetFileSizeEx(h,&q->size)&&GetFileTime(h,q->ft,q->ft+2,q->ft+4)){ int i=0; for(;s[i];i++)q->name[i]=s[i]; q->name[i]=0; npak++; p=q; } else { __sync_lock_release(&plock); return h; } }
  __sync_lock_release(&plock);
  if(p)for(int i=0;i<1024;i++){ VF*v=vf+(__sync_fetch_and_add(&vnext,1)&1023); if(!__sync_lock_test_and_set(&v->used,1)){v->p=p;v->pos=0;arc_opens++;SetLastError(0);return v;} }
  return CreateFileA(s,acc,sh,sa,disp,fl,tp); }
static int A a_Close(H h){ VF*v=VX(h); if(!v)return CloseHandle(h); __sync_lock_release(&v->used); return 1; }
static int A a_Info(H h,void*o){ VF*v=VX(h); return GetFileInformationByHandle(v?v->p->h:h,o); }
static int A a_Size(H h,long long*o){ VF*v=VX(h); if(!v)return GetFileSizeEx(h,o); *o=v->p->size; return 1; }
static int A a_Time(H h,u32*a,u32*b,u32*c){ VF*v=VX(h); if(!v)return GetFileTime(h,a,b,c); u32*t=v->p->ft; if(a){a[0]=t[0];a[1]=t[1];} if(b){b[0]=t[2];b[1]=t[3];} if(c){c[0]=t[4];c[1]=t[5];} return 1; }
static int A a_Seek(H h,long long d,long long*np,u32 how){ VF*v=VX(h); if(!v)return SetFilePointerEx(h,d,np,how); long long b=how==0?0:how==1?v->pos:v->p->size; b+=d; if(how>2||b<0){SetLastError(131);return 0;} v->pos=b; if(np)*np=b; return 1; }
static int A a_Read(H h,void*buf,u32 n,u32*got,void*ov){ VF*v=VX(h); if(!v)return ReadFile(h,buf,n,got,ov); u32 g=0; if(got)*got=0; if(!n||v->pos>=v->p->size)return 1;
  u32 o[5]={0,0,(u32)v->pos,(u32)(v->pos>>32),0}; int r=ReadFile(v->p->h,buf,n,&g,o); if(!r)return 0; v->pos+=g; if(got)*got=g; return 1; }
static const struct{u32 iat;void*fn;const char*name;} arch[]={{0x36048,a_Read,"ReadFile"},{0x36050,a_Seek,"SetFilePointerEx"},{0x3603c,a_Size,"GetFileSizeEx"},{0x36040,a_Time,"GetFileTime"},{0x36038,a_Info,"GetFileInformationByHandle"},{0x36034,a_Close,"CloseHandle"},{0x36018,a_Delete,"DeleteFileA"},{0x36004,a_MkDir,"CreateDirectoryA"},{0x36008,a_RmDir,"RemoveDirectoryA"},{0x36014,a_Move,"MoveFileExA"},{0x36010,a_Copy,"CopyFileA"},{0x36030,a_Create,"CreateFileA"}};
#define NARC (sizeof arch/sizeof*arch)
