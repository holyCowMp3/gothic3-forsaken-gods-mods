/* Loader for the generated x87 -> SSE2 translations (xgen.h). */
static const __attribute__((aligned(16))) unsigned long long xconst[]={0x8000000000000000ull,0,0x7fffffffffffffffull,~0ull,
  0x3ff0000000000000ull,0x400a934f0979a371ull,0x3ff71547652b82feull,0x400921fb54442d18ull,0x3fd34413509f79ffull,0x3fe62e42fefa39efull};
/* Copies the translated code of one module into memory and resolves its addresses; returns the code or 0. */
static u8* xload(const XMOD*m,u8*base,u8*cov){
  u8*pe=base+*(u32*)(base+60); if(*(u32*)(pe+8)!=m->stamp||*(u32*)(pe+80)!=m->size)return 0;
  u8*c=VirtualAlloc(0,m->n,0x3000,0x40); if(!c)return 0; memcpy(c,m->code,m->n);
  for(const u32*f=m->fa;*f!=~0u;f++)*(u32*)(c+*f)+=(u32)base;
  for(const u32*f=m->fr;*f!=~0u;f++)*(u32*)(c+*f)+=(u32)base-(u32)(c+*f+4);
  for(const u32*f=m->fc;*f!=~0u;f++)*(u32*)(c+*f)+=(u32)xconst;
  for(const u32*f=m->fv;*f!=~0u;f++)*(u32*)(c+*f)+=(u32)cov;
  FlushInstructionCache(GetCurrentProcess(),c,m->n); return c; }
