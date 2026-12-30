/* ---- Loading: tree shading on several cores, archive handles, tree/character mesh math ---- */
/* tree shading (eCAmbientOcclusionPreprocessor). Disk: pos, normal, area(+18), result(+1c). */
typedef struct NODE{ float pos[3],nrm[3],area,f; float box[6]; struct NODE*ch[8]; float**disks; int*idx; int n,cap; u32 fl; } NODE;
static inline void ao_one(const float*rd,const float*sp,const float*sn,float area,V3*d,float d2,float*c,int sided){
  float eps=**(float**)(g_en+0x4129cc),pi=**(float**)(g_en+0x413708); if(eps>__builtin_fabsf(d2))return;
  float inv=1.0f/__builtin_sqrtf(d2); d->x*=inv;d->y*=inv;d->z*=inv;
  float k=rd[3]*d->x+rd[4]*d->y+rd[5]*d->z; if(0.0f>k)return; if(k>1.0f)k=1.0f;
  float ar=area*pi,v; if(sided){ float q=__builtin_fabsf(sn[0]*d->x+sn[1]*d->y+sn[2]*d->z); v=k*q*ar/(ar+pi*d2*(float)*(double*)(g_en+0x54aaf0)); }
  else v=ar*k/(ar+pi*d2*(float)*(double*)(g_en+0x54acd8));
  float e; e_ShEval(d,c,&e); float w=1.0f-e; if(w>1.0f)w=1.0f; else if(0.0f>w)w=0.0f; w*=v; e_ShAdd(d,c,&w); }
static void ao_walk(const NODE*t,const float*rd,float*c,const float*m,int sided){ if(!(t->fl&8))return;
  V3 p,n={0,0,0},d; f_XformM4(&p,(const V3*)t->pos,m); d.x=p.x-rd[0];d.y=p.y-rd[1];d.z=p.z-rd[2]; float d2=SQ(d.x)+SQ(d.y)+SQ(d.z);
  if(!(0.0f>=t->area)&&!(t->area*(float)*(double*)(g_en+0x54a9f0)>d2)){ if(sided){f_XformDir(&n,(const V3*)t->nrm,m);f_Normalize(&n);} ao_one(rd,&p.x,&n.x,t->area,&d,d2,c,sided); return; }
  if(t->fl&2){ for(int i=0;i<t->n;i++){ const float*s=*t->disks+8*t->idx[i]; f_XformM4(&p,(const V3*)s,m); if(sided){f_XformDir(&n,(const V3*)(s+3),m);f_Normalize(&n);}
      d.x=p.x-rd[0];d.y=p.y-rd[1];d.z=p.z-rd[2]; ao_one(rd,&p.x,&n.x,s[6],&d,SQ(d.x)+SQ(d.y)+SQ(d.z),c,sided); } return; }
  for(int i=7;i>=0;i--)if(t->ch[i])ao_walk(t->ch[i],rd,c,m,sided); }
TC ALIGN static void ao_sphere(const NODE*t,const float*rd,float*c,const float*m){ ao_walk(t,rd,c,m,0); }
TC ALIGN static void ao_factor(const NODE*t,const float*rd,float*c,const float*m){ ao_walk(t,rd,c,m,1); }

/* Every disk only reads the shared trees and writes its own result, so the disks of one tree can be shared out to threads. */
typedef __attribute__((thiscall)) float DISKFN(void*,float*);
#define JMAX 65536
static float*j_list[JMAX]; static int j_n; static void*j_mesh; static DISKFN*j_fn; static u16 j_cw; static volatile long j_i,j_act,j_lock; static H j_sem,j_done; static int j_w=-1; static long ao_par;
static void j_run(void){ long i; while((i=__sync_fetch_and_add(&j_i,8))<j_n){ int e=i+8<j_n?i+8:j_n; for(;i<e;i++)(void)*(volatile float*)&(float){j_fn(j_mesh,j_list[i])}; } }
static u32 A ALIGN j_thread(void*x){ for(;;){ WaitForSingleObject(j_sem,0xffffffff); __asm__ volatile("fldcw %0"::"m"(j_cw)); j_run(); if(__sync_sub_and_fetch(&j_act,1)==0)SetEvent(j_done); } }
static void j_collect(NODE*t){ if(t->fl&4)return; if(t->fl&2){ for(int i=0;i<t->n;i++){ if(j_n<JMAX)j_list[j_n]=*t->disks+8*t->idx[i]; j_n++; } } else for(int i=7;i>=0;i--)if(t->ch[i])j_collect(t->ch[i]); }
static void ao_serial(NODE*t,void*mesh){ DISKFN*fn=(*(DISKFN***)mesh)[3]; if(t->fl&4)return;
  if(t->fl&2){ for(int i=0;i<t->n;i++)(void)*(volatile float*)&(float){fn(mesh,*t->disks+8*t->idx[i])}; } else for(int i=7;i>=0;i--)if(t->ch[i])ao_serial(t->ch[i],mesh); }
TC ALIGN static void ao_compute(NODE*t,void*mesh){
  if(__sync_lock_test_and_set(&j_lock,1)){ ao_serial(t,mesh); return; }
  j_n=0; j_collect(t); if(j_n>JMAX||j_n<24){ ao_serial(t,mesh); __sync_lock_release(&j_lock); return; }
  if(j_w<0){ u32 si[9]; GetSystemInfo(si); int n=(int)si[5]-2; if(n>7)n=7; if(n<0)n=0; j_sem=CreateSemaphoreA(0,0,64,0); j_done=CreateEventA(0,0,0,0); j_w=0; for(int i=0;i<n;i++)if(CreateThread(0,0,j_thread,0,0,0))j_w++; }
  j_mesh=mesh; j_fn=(*(DISKFN***)mesh)[3]; __asm__ volatile("fnstcw %0":"=m"(j_cw)); j_i=0; int w=j_n/16; if(w>j_w)w=j_w; ao_par++;
  if(w){ j_act=w; ReleaseSemaphore(j_sem,w,0); } j_run(); if(w)WaitForSingleObject(j_done,0xffffffff);
  __sync_lock_release(&j_lock); }

/* SpeedTree and character meshes: internal functions with register arguments */
TC static void e_M3(const float*a,float*o,const float*b){ float r[9]; for(int i=0;i<3;i++)for(int j=0;j<3;j++)r[3*i+j]=b[3*i]*a[j]+b[3*i+1]*a[3+j]+b[3*i+2]*a[6+j]; for(int i=0;i<9;i++)((volatile float*)o)[i]=r[i]; }
__attribute__((naked)) static void s_M3(void){__asm__("pushl 4(%%esp); pushl %%eax; call %P0; ret $4"::"i"(e_M3));}
TC static float* e_Xf(const float*m,float*o,const float*v){ float x=v[0],y=v[1],z=v[2],a=x*m[0]+y*m[4]+z*m[8]+m[12],b=x*m[1]+y*m[5]+z*m[9]+m[13],c=x*m[2]+y*m[6]+z*m[10]+m[14]; o[0]=a;o[1]=b;o[2]=c; return o; }
__attribute__((naked)) static void s_Xf(void){__asm__("pushl %%edx; pushl 8(%%esp); call %P0; ret $4"::"i"(e_Xf));}
TC static float* e_Bez(const float*p3,float*o,float t,const float*p2,const float*p1,const float*p0){ float r[2]; for(int i=0;i<2;i++){
  float a=p0[i]+(p1[i]-p0[i])*t,b=p1[i]+(p2[i]-p1[i])*t,c=p2[i]+(p3[i]-p2[i])*t; float d=a+(b-a)*t,e=b+(c-b)*t; r[i]=d+(e-d)*t; } o[0]=r[0];o[1]=r[1];o[2]=o[3]=o[4]=0;((int*)o)[5]=2; return o; }
__attribute__((naked)) static void s_Bez(void){__asm__("pushl %%edi; pushl %%esi; pushl %%edx; pushl 20(%%esp); pushl 20(%%esp); call %P0; ret $8"::"i"(e_Bez));}
TC static u32 e_Near(void*x,int idx,const float*p,const u32*arr){ (void)x; const u8*g=*(const u8**)(g_en+0x6cd2f4); const u8*b=*(const u8**)(g+0x10); if(!b)return 0; int n=(*(const u8**)(g+0x14)-b)/0x54; if(!n||(u32)idx>=(u32)n)return 0;
  const float*q=(const float*)(b+idx*0x54+0x48); float r=(q[0]>q[1]?q[0]:q[1])**(const float*)(g+0x1c); const float**v=(const float**)arr[1],**e=(const float**)arr[2]; if(!v)return 1; float px=p[0],py=p[1],pz=p[2];
  for(;v<e;v++){ const float*c=*v; if(c[1]+r>px&&px>c[1]-r&&c[2]+r>py&&py>c[2]-r&&c[3]+r>pz&&pz>c[3]-r)return 0; } return 1; }
__attribute__((naked)) static void s_Near(void){__asm__("pushl 8(%%esp); pushl 8(%%esp); pushl %%eax; call %P0; ret $8"::"i"(e_Near));}
TC static void e_Norm(void*x,float*v){ (void)x; float s=1.0f/__builtin_sqrtf(SQ(v[0])+SQ(v[1])+SQ(v[2])); v[0]*=s;v[1]*=s;v[2]*=s; }
__attribute__((naked)) static void s_Norm(void){__asm__("pushl %%esi; call %P0; ret"::"i"(e_Norm));}
typedef float v4u __attribute__((vector_size(16),aligned(1),may_alias)); typedef u32 u32u __attribute__((aligned(1),may_alias));
static void* __cdecl f_memmove(u8*d,const u8*s,u32 n){
  if(n<16){ if(n>=4){ u32 a=*(u32u*)s,z=*(u32u*)(s+n-4),b=0,c=0; if(n>8){b=*(u32u*)(s+4);c=*(u32u*)(s+n-8);} *(u32u*)d=a; if(n>8){*(u32u*)(d+4)=b;*(u32u*)(d+n-8)=c;} *(u32u*)(d+n-4)=z; return d; }
    if(n){ u8 a=s[0],b=s[n>>1],c=s[n-1]; d[0]=a;d[n>>1]=b;d[n-1]=c; } return d; }
  if((u32)(d-s)>=n){ v4u z=*(v4u*)(s+n-16); u32 i=0; for(;i+16<n;i+=16)*(v4u*)(d+i)=*(v4u*)(s+i); *(v4u*)(d+n-16)=z; }
  else { v4u a=*(v4u*)s; u32 i=n; for(;i>16;i-=16)*(v4u*)(d+i-16)=*(v4u*)(s+i-16); *(v4u*)d=a; }
  return d; }
/* character skinning at load: replaces the vertex loops, original code still prepares the bone matrices */
TC static void e_Skin(const u8*t,const u8*skin){ const u8*g=*(const u8**)(t+4); float*p=*(float**)(g+0x10),*n=*(float**)(g+0x14),*tn=*(float**)(g+0x18); const u32*ix=*(const u32**)(g+0x1c); u32 cnt=*(u32*)(g+0x28); if(!cnt)return;
  const u32*tab=*(const u32**)(skin+0xc); const u8*wt=*(const u8**)(skin+0x18),*bones=*(const u8**)(t+0x14);
  for(u32 i=0;i<cnt;i++,p+=3,n+=3){ u32 k=ix[i],c=tab[2*k+1]; const u8*w=wt+12*tab[2*k]+4; float P[3]={0,0,0},N[3]={0,0,0},T[3]={0,0,0};
    for(;c;c--,w+=12){ float a=*(float*)w; const float*m=(const float*)(bones+68**(int*)(w+4)+4);
      for(int j=0;j<3;j++){ P[j]+=a*(p[0]*m[j]+p[1]*m[4+j]+p[2]*m[8+j]+m[12+j]); N[j]+=a*(n[0]*m[j]+n[1]*m[4+j]+n[2]*m[8+j]); if(tn)T[j]+=a*(tn[0]*m[j]+tn[1]*m[4+j]+tn[2]*m[8+j]+m[12+j]); } }
    for(int j=0;j<3;j++){p[j]=P[j];n[j]=N[j];} if(tn){ float h=tn[4*i+3]; /* the original really reads the sign of element 2i; kept */ for(int j=0;j<3;j++)tn[j]=T[j]; tn[3]=h; tn+=4; } } }
__attribute__((used)) static void*volatile g_skinend,*volatile g_found,*volatile g_nofound;
__attribute__((naked)) static void s_Skin(void){__asm__("pushl %%ecx; movl 0x38(%%esp),%%ecx; call %P0; jmp *_g_skinend"::"i"(e_Skin));}
TC static int e_Find(const u8*o,int i,int n,u32 v){ const u32*e=(const u32*)(*(const u8**)(o+8)+20*i+0x10);
  for(;i+4<=n;i+=4,e+=20)if((e[0]==v)|(e[5]==v)|(e[10]==v)|(e[15]==v))break; for(;i<n;i++,e+=5)if(*e==v)return i; return -1; }
__attribute__((naked)) static void s_Find(void){__asm__("pushl %%ecx; pushl %%ecx; pushl %%edx; pushl %%ebp; movl %%esi,%%ecx; call %P0; popl %%ecx; cmpl $-1,%%eax; je 1f; movl %%eax,%%ebp; leal (%%ebp,%%ebp,4),%%ebx; shll $2,%%ebx; xorl %%eax,%%eax; jmp *_g_found; 1: xorl %%eax,%%eax; jmp *_g_nofound"::"i"(e_Find));}
