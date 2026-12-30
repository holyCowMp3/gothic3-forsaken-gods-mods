/* Fast (SSE) replacements for hot x87 functions of Gothic 3 Forsaken Gods 2.01.
   Rosetta emulates x87 in software, so these small functions dominated the frame. */
typedef unsigned int u32; typedef unsigned short u16; typedef short s16; typedef unsigned char u8;
#define TC __attribute__((thiscall,no_caller_saved_registers))
#define ALIGN __attribute__((force_align_arg_pointer))
#define SQ(x) ((x)*(x))
extern u8 *g_sb, *g_px;                     /* module bases: SharedBase, PhysXCore */
typedef struct {float x,y,z;} V3;

/* ---- SharedBase.dll ---- */
TC static V3* f_GetScaled(const V3*t, V3*o, float s){ float a=t->x*s,b=t->y*s,c=t->z*s; o->x=a;o->y=b;o->z=c; return o; }
TC static void f_Translate(V3*t,const V3*a){ t->x+=a->x;t->y+=a->y;t->z+=a->z; }
TC static void f_InvTranslate(V3*t,const V3*a){ t->x-=a->x;t->y-=a->y;t->z-=a->z; }
TC static void f_Scale(V3*t,const V3*a){ t->x*=a->x;t->y*=a->y;t->z*=a->z; }
TC static V3* f_GetTranslated(const V3*t,V3*o,const V3*a){ o->x=a->x+t->x;o->y=a->y+t->y;o->z=a->z+t->z; return o; }
TC static V3* f_GetInvTranslated(const V3*t,V3*o,const V3*a){ o->x=t->x-a->x;o->y=t->y-a->y;o->z=t->z-a->z; return o; }
TC static void f_SetXAxis(float*t,const float*a){ t[0]=a[0];t[1]=a[1];t[2]=a[2]; }
TC static float f_SqMag(const V3*t){ return SQ(t->x)+SQ(t->y)+SQ(t->z); }
TC static float f_Mag(const V3*t){ return __builtin_sqrtf(SQ(t->x)+SQ(t->y)+SQ(t->z)); }
TC static void f_Merge(float*t,const float*p){
  for(int i=0;i<3;i++){ float v=p[i]; if(v>t[3+i])t[3+i]=v; if(t[i]>v)t[i]=v; } }
TC static u8 f_SphereCull(const float*t,const float*p){
  float x=p[0]-t[1],y=p[1]-t[2],z=p[2]-t[3]; return t[0]*t[0]>(x*x+y*y+z*z); }
TC static u8 f_SphereIsect(const float*t,const float*o){
  float x=o[1]-t[1],y=o[2]-t[2],z=o[3]-t[3],r=o[0]+t[0]; return r*r>(x*x+y*y+z*z); }
TC static u8 f_FrustumCull(const float*t,const float*p){
  for(int i=5;i>=0;i--){ const float*q=t+4*i; if(0.0f>q[0]*p[0]+q[1]*p[1]+q[2]*p[2]+q[3])return 0; } return 1; }
TC static void f_XformM3(V3*t,const V3*v,const float*m){ V3 r;
  r.x=m[0]*v->x+m[3]*v->y+m[6]*v->z; r.y=m[1]*v->x+m[4]*v->y+m[7]*v->z; r.z=m[2]*v->x+m[5]*v->y+m[8]*v->z; *t=r; }
TC static void f_XformM4(V3*t,const V3*v,const float*m){
  if(t==v)return;                            /* the original leaves aliased input unchanged */
  float x=v->x,y=v->y,z=v->z,k=1.0f;
  if(!(m[3]==0.0f&&m[7]==0.0f&&m[11]==0.0f&&m[15]==1.0f)){
    float w=m[3]*x+m[7]*y+m[11]*z+m[15];
    if(*(float*)(g_sb+0xa4d9c)>__builtin_fabsf(w)){ t->x=t->y=t->z=0; return; } k=1.0f/w; }
  float a=m[0]*x+m[4]*y+m[8]*z+m[12],b=m[1]*x+m[5]*y+m[9]*z+m[13],c=m[2]*x+m[6]*y+m[10]*z+m[14];
  t->x=a*k;t->y=b*k;t->z=c*k; }
TC static void f_XformDir(V3*t,const V3*v,const float*m){ if(t==v)return; float x=v->x,y=v->y,z=v->z;
  t->x=m[0]*x+m[4]*y+m[8]*z; t->y=m[1]*x+m[5]*y+m[9]*z; t->z=m[2]*x+m[6]*y+m[10]*z; }
TC static void f_MatMul(float*t,const float*a,const float*b){ float r[16];
  for(int i=0;i<4;i++)for(int j=0;j<4;j++) r[4*i+j]=a[j]*b[4*i]+a[4+j]*b[4*i+1]+a[8+j]*b[4*i+2]+a[12+j]*b[4*i+3];
  for(int i=0;i<16;i++)t[i]=r[i]; }
TC static void f_GetRandom3(const float*t,float*o){
  if(t[0]==t[3]&&t[1]==t[4]&&t[2]==t[5]){o[0]=t[0];o[1]=t[1];o[2]=t[2];return;}
  int (__cdecl*rnd)(void)=(void*)(g_sb+0x75f72);
  for(int i=0;i<3;i++){ float lo=t[i],hi=t[3+i]; o[i]=(float)rnd()*(1.0f/32767.0f)*(hi-lo)+lo; } }
/* _CIsqrt: argument and result in st(0) */
__attribute__((naked)) static void f_CIsqrt(void){ __asm__(
  "subl $24,%esp; movups %xmm0,8(%esp); fstpl (%esp); sqrtsd (%esp),%xmm0; movsd %xmm0,(%esp); fldl (%esp); movups 8(%esp),%xmm0; addl $24,%esp; ret"); }

/* ---- Engine.dll ---- */
TC static void f_ColorScale(void*const*t,float x,float*o){  /* o[1..4]=rgba; keys {t,r,g,b,a} */
  int n=(int)t[1]; const float*k=t[0];
  if(!n){o[1]=o[2]=o[3]=o[4]=1.0f;return;}
  int p=0,i=0; while(i<n){ float a=k[5*i]; if(a==x){p=i;break;} if(a>x)break; p=i++; }
  if(i==n)i=p; const float*A=k+5*p,*B=k+5*i; float d=B[0]-A[0];
  if(i==p||d==0.0f){ for(int c=1;c<5;c++)o[c]=A[c]; return; }
  float f=(x-A[0])/d; for(int c=1;c<5;c++)o[c]=A[c]+(B[c]-A[c])*f; }
TC static void f_VectorScale(void*const*t,float x,float*o){ /* keys {t,x,y,z} */
  int n=(int)t[1]; const float*k=t[0];
  int p=0,i=0; while(i<n){ float a=k[4*i]; if(a==x){p=i;break;} if(a>x)break; p=i++; }
  if(i==n)i=p; const float*A=k+4*p,*B=k+4*i; float d=B[0]-A[0];
  if(i==p||d==0.0f){ o[0]=A[1];o[1]=A[2];o[2]=A[3]; return; }
  float f=(x-A[0])/d; o[0]=A[1]+(B[1]-A[1])*f;o[1]=A[2]+(B[2]-A[2])*f;o[2]=A[3]+(B[3]-A[3])*f; }
static inline float clamp01(float p){ return p<0?0:p>1?1:p; }
TC static void f_ColorFactor(const u8*t,float a,float b,float*o){
#define F(o) (*(const float*)(t+(o)))
  float in[4]={1,1,1,1},out[4]={1,1,1,1};
  if(t[0x1ec]&&F(0x1f0)>a){ float p=0; if(F(0x1f0)>0)p=1-clamp01(a/F(0x1f0));
    for(int c=0;c<3;c++)in[c]=1-(1-F(0x1fc+4*c))*p; in[3]=1-F(0x208)*p; }
  if(t[0x1ed]&&!(a<F(0x1f4))){ float q=0; if(b>F(0x1f4))q=clamp01((a-F(0x1f4))/(b-F(0x1f4)));
    for(int c=0;c<3;c++)out[c]=1-(1-F(0x210+4*c))*q; out[3]=1-F(0x21c)*q; }
  for(int c=0;c<4;c++)o[1+c]=in[c]*out[c];
#undef F
}
TC static int f_FrustumBox(const u8*t,const float*b){ int inter=0;
  for(int i=5;i>=0;i--){ const float*q=(const float*)(t+0x60+16*i); const u8*n=t+0xc0+3*i,*m=t+0xd2+3*i;
    if(0.0f>q[0]*b[n[0]]+q[1]*b[n[1]]+q[2]*b[n[2]]+q[3])return 0xf;
    if(!inter&&0.0f>q[0]*b[m[0]]+q[1]*b[m[1]]+q[2]*b[m[2]]+q[3])inter=1; } return inter; }

/* ---- PhysXCore.dll (ray casts) ---- */
TC static V3* p_Sub(const V3*t,V3*o,const V3*a){ float x=t->x-a->x,y=t->y-a->y,z=t->z-a->z; o->x=x;o->y=y;o->z=z; return o; }
TC static V3* p_Add(const V3*t,V3*o,const V3*a){ float x=t->x+a->x,y=t->y+a->y,z=t->z+a->z; o->x=x;o->y=y;o->z=z; return o; }
TC static V3* p_Mul(const V3*t,V3*o,float s){ float x=t->x*s,y=t->y*s,z=t->z*s; o->x=x;o->y=y;o->z=z; return o; }
TC static V3* p_Cross(const V3*t,V3*o,const V3*a){ float x=t->y*a->z-t->z*a->y,y=t->z*a->x-t->x*a->z,z=t->x*a->y-t->y*a->x; o->x=x;o->y=y;o->z=z; return o; }
#define P(o) (*(float*)(t+(o)))
static inline int segbox(const u8*t,float cx,float cy,float cz,float ex,float ey,float ez){
  float x=P(0x40)-cx,y=P(0x44)-cy,z=P(0x48)-cz;
  if(ex+P(0x28)<__builtin_fabsf(x)||ey+P(0x2c)<__builtin_fabsf(y)||ez+P(0x30)<__builtin_fabsf(z))return 0;
  if(ey*P(0x30)+ez*P(0x2c)<__builtin_fabsf(z*P(0x38)-y*P(0x3c)))return 0;
  if(ex*P(0x30)+ez*P(0x28)<__builtin_fabsf(x*P(0x3c)-z*P(0x34)))return 0;
  if(ex*P(0x2c)+ey*P(0x28)<__builtin_fabsf(y*P(0x34)-x*P(0x38)))return 0;
  return 1; }
typedef struct{u32 max,cur;u32*data;}CT;
static inline void ctadd(CT*c,u32 v){ if(c->cur==c->max)((void(__attribute__((thiscall))*)(CT*,u32))(g_px+0x129800))(c,1); c->data[c->cur++]=v; }
static void q_rec(u8*t,const u8*n){ for(;;){ const s16*c=(const s16*)n; const u16*e=(const u16*)(n+6);
    ++*(u32*)(t+0x60);
    if(!segbox(t,c[0]*P(0x6c),c[1]*P(0x70),c[2]*P(0x74),e[0]*P(0x78),e[1]*P(0x7c),e[2]*P(0x80)))return;
    u32 a=*(u32*)(n+0xc); if(a&1)ctadd((CT*)(t+0x90),a>>1); else q_rec(t,(const u8*)a);
    if((*(u32*)(t+4)&5)==5)return;
    a=*(u32*)(n+0x10); if(a&1){ctadd((CT*)(t+0x90),a>>1);return;} n=(const u8*)a; } }
TC ALIGN static void p_SegQuantTree(u8*t,const u8*n){ q_rec(t,n); }
TC static int p_RayTri(u8*t,const V3*a,const V3*b,const V3*c){
  const V3*o=(V3*)(t+0x10),*d=(V3*)(t+0x1c); ++*(u32*)(t+0x64);
  V3 e1={b->x-a->x,b->y-a->y,b->z-a->z},e2={c->x-a->x,c->y-a->y,c->z-a->z};
  V3 p={d->y*e2.z-d->z*e2.y,d->z*e2.x-d->x*e2.z,d->x*e2.y-d->y*e2.x};
  float det=e1.x*p.x+e1.y*p.y+e1.z*p.z,eps=*(float*)(g_px+0x164460);
  if(t[0x8d]){ if(det<eps)return 0; } else if(det>*(float*)(g_px+0x16abe0)&&det<eps)return 0;
  V3 s={o->x-a->x,o->y-a->y,o->z-a->z}; float u=s.x*p.x+s.y*p.y+s.z*p.z;
#define NEG(o) (*(int*)(t+(o))<0)
  V3 q={s.y*e1.z-s.z*e1.y,s.z*e1.x-s.x*e1.z,s.x*e1.y-s.y*e1.x};
  if(t[0x8d]){ float g=P(0x88); P(0x54)=u; if(u<-g||u>det+g)return 0;
    float v=q.x*d->x+q.y*d->y+q.z*d->z; P(0x58)=v; if(v<-g||u+v>det+g)return 0;
    float h=e2.x*q.x+e2.y*q.y+e2.z*q.z; P(0x50)=h; if(NEG(0x50))return 0;
    float k=1.0f/det; P(0x50)=h*k;P(0x54)=u*k;P(0x58)=v*k; return 1; }
  float k=1.0f/det; u*=k; P(0x54)=u; if(NEG(0x54)||*(u32*)(t+0x54)>0x3f800000)return 0;
  float v=(q.x*d->x+q.y*d->y+q.z*d->z)*k; P(0x58)=v; if(NEG(0x58)||u+v>1.0f)return 0;
  P(0x50)=(e2.x*q.x+e2.y*q.y+e2.z*q.z)*k; return !NEG(0x50); }

/* ---- second batch ---- */
TC static float f_Dot(const V3*t,const V3*a){ return a->x*t->x+a->y*t->y+a->z*t->z; }
TC static void f_MergeBox(float*t,const float*p){ for(int i=0;i<3;i++){ float v=p[i],w=p[3+i]; if(t[i]>v)t[i]=v; if(w>t[3+i])t[3+i]=w; } }
TC static void f_GetVertex(const float*t,int i,float*o){ static const u8 k[8][3]={{3,4,5},{3,1,5},{0,1,5},{0,4,5},{3,4,2},{3,1,2},{0,1,2},{0,4,2}};
  if((u32)i>7)return; float a=t[k[i][0]],b=t[k[i][1]],c=t[k[i][2]]; o[0]=a;o[1]=b;o[2]=c; }
TC static u8 f_BoxValid(const float*t){ double a=*(double*)(g_sb+0xaa600),b=*(double*)(g_sb+0xaa610);
  return !(t[3]==a||t[4]==a||t[5]==a||t[0]==b||t[1]==b||t[2]==b); }
TC static void f_ScaleF(V3*t,float s){ t->x*=s;t->y*=s;t->z*=s; }
TC static V3* f_Normalize(V3*t){ float l=__builtin_sqrtf(SQ(t->x)+SQ(t->y)+SQ(t->z)); if(l>0){l=1.0f/l;t->x*=l;t->y*=l;t->z*=l;} return t; }
TC static u8 f_BoxSphere(const float*t,const float*a){ float r=a[0]; for(int i=2;i>=0;i--){ float c=a[1+i]; if(t[i]>c+r||c-r>t[3+i])return 0; } return 1; }
TC static u8 f_BoxContains(const float*t,const float*p){ for(int i=0;i<3;i++)if(t[i]>p[i]||p[i]>t[3+i])return 0; return 1; }
TC static u8 f_FrustumCullBox(const float*t,const float*b){
  float cx=(b[0]+b[3])*.5f,cy=(b[1]+b[4])*.5f,cz=(b[2]+b[5])*.5f,hx=(b[3]-b[0])*.5f,hy=(b[4]-b[1])*.5f,hz=(b[5]-b[2])*.5f;
  for(int i=5;i>=0;i--){ const float*q=t+4*i;
    if(0.0f>q[0]*cx+q[1]*cy+q[2]*cz+q[3]+__builtin_fabsf(q[0]*hx)+__builtin_fabsf(q[1]*hy)+__builtin_fabsf(q[2]*hz))return 0; } return 1; }
TC static int f_FrustumSphere(const u8*t,const float*s){ float r=s[0]; for(int i=0;i<6;i++){ const float*q=(const float*)(t+0x60+16*i);
    float d=q[0]*s[1]+q[1]*s[2]+q[2]*s[3]+q[3]; if(-r>d)return 0xf; if(r>__builtin_fabsf(d))return 1; } return 0; }
TC static float p_Mid(const u8*t,int i,int ax){ const float*b=(const float*)(*(u32*)(t+0x44)+24*i); return (b[ax+3]+b[ax])**(float*)(g_px+0x164470); }
TC static V3* p_M4V(const float*v,V3*o,const float*m){ float x=v[0],y=v[1],z=v[2];
  float a=m[0]*x+m[4]*y+m[8]*z+m[12],b=m[1]*x+m[5]*y+m[9]*z+m[13],c=m[2]*x+m[6]*y+m[10]*z+m[14]; o->x=a;o->y=b;o->z=c; return o; }
TC static V3* p_M3V(const float*m,V3*o,const float*v){ float x=v[0],y=v[1],z=v[2];
  float a=m[0]*x+m[1]*y+m[2]*z,b=m[3]*x+m[4]*y+m[5]*z,c=m[6]*x+m[7]*y+m[8]*z; o->x=a;o->y=b;o->z=c; return o; }
static void a_rec(u8*t,const u8*n,CT*k){ for(;;){ const float*b=(const float*)n; ++*(u32*)(t+0x60);
    if(!segbox(t,(b[3]+b[0])*.5f,(b[4]+b[1])*.5f,(b[5]+b[2])*.5f,(b[3]-b[0])*.5f,(b[4]-b[1])*.5f,(b[5]-b[2])*.5f))return;
    u32 c=*(u32*)(n+0x18)&~1u; if(!c){ const u32*p=*(const u32**)(n+0x1c); u32 m=*(u32*)(n+0x20); if(!p||!m)return;
      if(k->cur+m>k->max)((void(__attribute__((thiscall))*)(CT*,u32))(g_px+0x129800))(k,m);
      for(u32 i=0;i<m;i++)k->data[k->cur+i]=p[i]; k->cur+=m; return; }
    a_rec(t,(const u8*)c,k); n=(const u8*)(c+0x24); } }
TC ALIGN static void p_SegTree(u8*t,const u8*n,CT*k){ a_rec(t,n,k); }

/* ---- Engine.dll: tree ambient occlusion, recomputed on every load. Called with ecx=dir, eax=coefficients ---- */
TC static void e_ShEval(const V3*v,const float*c,float*o){ float x=v->x,y=v->y,z=v->z;
  *o=c[0]+c[1]*x+c[2]*y+c[3]*z+c[4]*x*z+c[5]*y*z+c[6]*x*y+c[7]*(3*z*z-1)+c[8]*(x*x-y*y); }
extern u8*g_en;
#define K(o) ((float)*(double*)(g_en+(o)))
TC static void e_ShAdd(const V3*v,float*c,const float*w){ float x=v->x,y=v->y,z=v->z,s=*w,t=K(0x54ab10)*s,u=K(0x54ab08)*s;
  c[0]+=K(0x54ab18)*s; c[1]+=x*t;c[2]+=y*t;c[3]+=z*t; c[4]+=x*z*u;c[5]+=y*z*u;c[6]+=x*y*u;
  c[7]+=(3*z*z-1)*K(0x54ab00)*s; c[8]+=(x*x-y*y)*K(0x54aaf8)*s; }
__attribute__((naked)) static void s_ShEval(void){__asm__("pushl 4(%%esp); pushl %%eax; call %P0; ret $4"::"i"(e_ShEval));}
__attribute__((naked)) static void s_ShAdd(void){__asm__("pushl 4(%%esp); pushl %%eax; call %P0; ret $4"::"i"(e_ShAdd));}

#include "win.h"
#include "load.h"

/* RVA table. m: 0 SharedBase, 1 Engine, 2 PhysXCore; sig = first bytes of the original */
typedef struct{u8 m;u32 rva;void*fn;const char*sig;const char*name;}HOOK;
static const HOOK hooks[]={
 {0,0x12a00,f_GetScaled,"\xd9\x01\x8b\x44\x24","GetScaled"},{0,0x1c320,f_Translate,"\x8b\x44\x24\x04\xd9","Translate"},
 {0,0x11370,f_InvTranslate,"\x8b\x44\x24\x04\xd9","InvTranslate"},{0,0x11210,f_Scale,"\x8b\x44\x24\x04\xd9","Scale"},
 {0,0x14510,f_GetTranslated,"\x8b\x54\x24\x08\xd9","GetTranslated"},{0,0x129d0,f_GetInvTranslated,"\x8b\x54\x24\x08\xd9","GetInvTranslated"},
 {0,0x1c5f0,f_SetXAxis,"\x8b\x44\x24\x04\xd9","SetXAxis"},{0,0x11c60,f_SqMag,"\x51\xd9\x41\x04\xd9","SqMag"},
 {0,0x11a90,f_Mag,"\x55\x8b\xec\x83\xe4","Mag"},{0,0x1ca00,f_Merge,"\x8b\x54\x24\x04\xd9","Merge"},
 {0,0x45570,f_SphereCull,"\x83\xec\x0c\x8b\x44","SphereCull"},{0,0x1e9d0,f_SphereIsect,"\x83\xec\x0c\x8b\x44","SphereIsect"},
 {0,0x38470,f_FrustumCull,"\x83\xec\x08\x8b\x44","FrustumCull"},{0,0x35380,f_XformM3,"\x8b\x44\x24\x04\x83","XformM3"},
 {0,0x35130,f_XformM4,"\x55\x8b\xec\x83\xe4","XformM4"},{0,0x352f0,f_XformDir,"\x8b\x54\x24\x04\x8b","XformDir"},
 {0,0x17ac0,f_MatMul,"\x53\x8b\x5c\x24\x0c","MatMul"},{0,0x348d0,f_GetRandom3,"\x83\xec\x0c\x56\x8b","GetRandom3"},
 {0,0x9ce50,f_CIsqrt,"\x83\xec\x0c\xdd\x14","CIsqrt"},
 {1,0x17ab60,f_ColorScale,"\x51\x57\x8b\x79\x04","ColorScale"},{1,0x17ba90,f_VectorScale,"\x51\xd9\x44\x24\x08","VectorScale"},
 {1,0x167910,f_ColorFactor,"\x83\xec\x28\x80\xb9","ColorFactor"},{1,0x1cee40,f_FrustumBox,"\x83\xec\x10\xd9\xee","FrustumBox"},
 {2,0x13d50,p_Sub,"\xd9\x41\x08\x8b\x44","pSub"},{2,0xda320,p_Add,"\x8b\x44\x24\x08\xd9","pAdd"},
 {2,0x2a160,p_Mul,"\xd9\x44\x24\x08\x8b","pMul"},{2,0xda350,p_Cross,"\x8b\x44\x24\x08\xd9","pCross"},
 {2,0x139e10,p_SegQuantTree,"\x83\xec\x1c\x53\x8b","pSegQuantTree"},{2,0x138f10,p_RayTri,"\x83\xec\x34\x53\x8b","pRayTri"},
 {0,0x11f40,f_Dot,"\x8b\x44\x24\x04\xd9","Dot"},{0,0x1cac0,f_MergeBox,"\x8b\x54\x24\x04\xd9","MergeBox"},
 {0,0x1e100,f_GetVertex,"\x8b\x44\x24\x04\x83","GetVertex"},{0,0x1d680,f_BoxValid,"\xd9\x41\x0c\xdd\x05","BoxValid"},
 {0,0x111f0,f_ScaleF,"\xd9\x01\xd9\x44\x24","ScaleF"},{0,0x10ea0,f_Normalize,"\x55\x8b\xec\x83\xe4","Normalize"},
 {0,0x360c0,f_BoxSphere,"\x8b\x44\x24\x04\xf3","BoxSphere"},{0,0x1d730,f_BoxContains,"\x8b\x54\x24\x04\xd9","BoxContains"},
 {0,0x38830,f_FrustumCullBox,"\x55\x8b\xec\x83\xe4","FrustumCullBox"},{1,0x1cedb0,f_FrustumSphere,"\x55\x8b\xec\x83\xe4","FrustumSphere"},
 {2,0x13c080,p_Mid,"\x8b\x44\x24\x04\x8b","pMid"},{2,0x2a1c0,p_M4V,"\x8b\x44\x24\x08\xd9","pM4V"},
 {2,0x13d80,p_M3V,"\x8b\x44\x24\x08\xd9","pM3V"},{2,0x139670,p_SegTree,"\x83\xec\x18\x55\x8b","pSegTree"},
 {1,0x113b60,s_ShEval,"\x83\xec\x0c\xd9\x41","ShEval"},{1,0x1136f0,s_ShAdd,"\x8b\x54\x24\x04\xd9","ShAdd"},{1,0x3c28b0,f_CIsqrt,"\x83\xec\x0c\xdd\x14","CIsqrtEng"},
 {1,0x30f7f0,s_M3,"\x83\xec\x18\x8b\x54","M3"},{1,0x339580,s_Xf,"\x83\xec\x08\x8b\x44","Xf"},{1,0x32bb60,s_Bez,"\x83\xec\x20\x8b\x44","Bez"},{1,0x3128d0,s_Near,"\x83\xec\x0c\x55\x8b","Near"},{1,0x30f660,s_Norm,"\x83\xec\x14\xd9\x46","Norm"},{1,0x10fb60,ao_sphere,"\x83\xec\x60\x53\x55","ao_sphere"},{1,0x10f940,ao_factor,"\x83\xec\x60\x53\x55","ao_factor"},{1,0x10f400,ao_compute,"\x55\x57\x8b\xf9\x8b","ao_compute"},{1,0x3685e0,f_memmove,"\x55\x8b\xec\x57\x56","memmove"},{1,0x35e682,s_Skin,"\x8b\x42\x04\x83\x78","Skin"},{1,0x33dcea,s_Find,"\x8d\x5c\xad\x00\x03","Find"},
 {0,0x71720,f_memmove,"\x55\x8b\xec\x57\x56","memmoveSB"},
};
#define NH (sizeof hooks/sizeof*hooks)
