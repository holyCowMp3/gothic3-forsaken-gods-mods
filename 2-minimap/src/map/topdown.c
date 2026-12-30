// top-down orthographic render of scene.bin: topdown X0 Z1 UNITS_PER_PIXEL W H OUT  (x right, z up)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/stat.h>
static float X0,Z1,U,*Z,*N; static unsigned char *C; static int W,H;
static void tri(float*a,float*b,float*c,unsigned char*col){
  float ax=(a[0]-X0)/U,ay=(Z1-a[2])/U,bx=(b[0]-X0)/U,by=(Z1-b[2])/U,cx=(c[0]-X0)/U,cy=(Z1-c[2])/U;
  float x0=fminf(ax,fminf(bx,cx)),x1=fmaxf(ax,fmaxf(bx,cx)),y0=fminf(ay,fminf(by,cy)),y1=fmaxf(ay,fmaxf(by,cy));
  if(x1<0||y1<0||x0>=W||y0>=H||x1-x0>W/2)return;
  float d=(bx-ax)*(cy-ay)-(cx-ax)*(by-ay); if(fabsf(d)<1e-9f)return;
  float e1x=b[0]-a[0],e1y=b[1]-a[1],e1z=b[2]-a[2],e2x=c[0]-a[0],e2y=c[1]-a[1],e2z=c[2]-a[2];
  float nx=e1y*e2z-e1z*e2y,ny=e1z*e2x-e1x*e2z,nz=e1x*e2y-e1y*e2x,l=sqrtf(nx*nx+ny*ny+nz*nz); if(l==0)return; if(ny<0)l=-l; nx/=l;ny/=l;nz/=l;
  int ix0=fmaxf(0,ceilf(x0-.5f)),ix1=fminf(W-1,floorf(x1-.5f)),iy0=fmaxf(0,ceilf(y0-.5f)),iy1=fminf(H-1,floorf(y1-.5f));
  for(int y=iy0;y<=iy1;y++)for(int x=ix0;x<=ix1;x++){float px=x+.5f,py=y+.5f;
    float v=((px-ax)*(cy-ay)-(cx-ax)*(py-ay))/d,w=((bx-ax)*(py-ay)-(px-ax)*(by-ay))/d,u=1-v-w; if(u<-1e-4f||v<-1e-4f||w<-1e-4f)continue;
    float h=u*a[1]+v*b[1]+w*c[1]; long i=(long)y*W+x; if(h>Z[i]){Z[i]=h;memcpy(C+4*i,col,4);N[3*i]=nx;N[3*i+1]=ny;N[3*i+2]=nz;}}
}
int main(int n,char**v){X0=atof(v[1]);Z1=atof(v[2]);U=atof(v[3]);W=atoi(v[4]);H=atoi(v[5]);long P=(long)W*H;
  Z=malloc(4*P);for(long i=0;i<P;i++)Z[i]=-1e9;N=calloc(P,12);C=calloc(P,4);
  int f=open("scene.bin",0);struct stat s;fstat(f,&s);char*p=mmap(0,s.st_size,1,2,f,0),*e=p+s.st_size;
  while(p<e){unsigned L=*(unsigned*)p,K=((unsigned*)p)[1];float*M=(float*)(p+8);p+=8+64l*K;
    while(L--){unsigned char*c=(void*)p;unsigned nv=((unsigned*)p)[1],ni=((unsigned*)p)[2];float*V=(float*)(p+12);unsigned*I=(unsigned*)(V+3*nv);p=(char*)(I+ni);
      float*T=malloc(12*nv);
      for(unsigned k=0;k<K;k++){float*m=M+16*k;for(unsigned i=0;i<nv;i++){float*a=V+3*i;for(int j=0;j<3;j++)T[3*i+j]=a[0]*m[j]+a[1]*m[4+j]+a[2]*m[8+j]+m[12+j];}
        for(unsigned i=0;i<ni;i+=3)tri(T+3*I[i],T+3*I[i+1],T+3*I[i+2],c);}
      free(T);}}
  char b[300];sprintf(b,"%s.z",v[6]);FILE*o=fopen(b,"wb");fwrite(Z,4,P,o);fclose(o);sprintf(b,"%s.c",v[6]);o=fopen(b,"wb");fwrite(C,4,P,o);fclose(o);sprintf(b,"%s.n",v[6]);o=fopen(b,"wb");fwrite(N,12,P,o);fclose(o);}
