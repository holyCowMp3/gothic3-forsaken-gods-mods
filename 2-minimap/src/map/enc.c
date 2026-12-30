// enc IN.rgb N OUT : appends a DXT1 mip chain (N x N down to 4 x 4)
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
typedef unsigned char u8; typedef unsigned short u16;
static u16 q(float*c){int r=lrintf(fminf(fmaxf(c[0],0),255)*31/255),g=lrintf(fminf(fmaxf(c[1],0),255)*63/255),b=lrintf(fminf(fmaxf(c[2],0),255)*31/255);return r<<11|g<<5|b;}
static void dq(u16 v,float*c){c[0]=(v>>11)*255/31.f;c[1]=(v>>5&63)*255/63.f;c[2]=(v&31)*255/31.f;}
int main(int n,char**v){int N=atoi(v[2]);u8*p=malloc(3l*N*N);FILE*f=fopen(v[1],"rb");fread(p,3,(long)N*N,f);fclose(f);f=fopen(v[3],"ab");
 for(int W=N;W>=4;W/=2){u8*o=malloc(W*(long)W/2),*d=o;
  for(int by=0;by<W;by+=4)for(int bx=0;bx<W;bx+=4,d+=8){float P[16][3],m[3]={0},C[6]={0};
   for(int i=0;i<16;i++)for(int k=0;k<3;k++)m[k]+=(P[i][k]=p[3*((by+i/4)*(long)W+bx+i%4)+k])/16;
   for(int i=0;i<16;i++){float a=P[i][0]-m[0],b=P[i][1]-m[1],c=P[i][2]-m[2];C[0]+=a*a;C[1]+=a*b;C[2]+=a*c;C[3]+=b*b;C[4]+=b*c;C[5]+=c*c;}
   float x=1,y=1,z=1;for(int i=0;i<6;i++){float a=C[0]*x+C[1]*y+C[2]*z,b=C[1]*x+C[3]*y+C[4]*z,c=C[2]*x+C[4]*y+C[5]*z,l=sqrtf(a*a+b*b+c*c);if(l<1e-3)break;x=a/l;y=b/l;z=c/l;}
   float l=sqrtf(x*x+y*y+z*z);x/=l;y/=l;z/=l;float lo=1e9,hi=-1e9;for(int i=0;i<16;i++){float t=(P[i][0]-m[0])*x+(P[i][1]-m[1])*y+(P[i][2]-m[2])*z;lo=fminf(lo,t);hi=fmaxf(hi,t);}
   float s=(hi-lo)/16;lo+=s;hi-=s;float a[3]={m[0]+hi*x,m[1]+hi*y,m[2]+hi*z},b[3]={m[0]+lo*x,m[1]+lo*y,m[2]+lo*z};u16 c0=q(a),c1=q(b);if(c0<c1){u16 t=c0;c0=c1;c1=t;}
   unsigned bits=0;if(c0!=c1){float K[4][3];dq(c0,K[0]);dq(c1,K[1]);for(int k=0;k<3;k++){K[2][k]=(2*K[0][k]+K[1][k])/3;K[3][k]=(K[0][k]+2*K[1][k])/3;}
    for(int i=0;i<16;i++){int e=0;float bd=1e9;for(int j=0;j<4;j++){float r=P[i][0]-K[j][0],g=P[i][1]-K[j][1],h=P[i][2]-K[j][2],D=r*r+g*g+h*h;if(D<bd)bd=D,e=j;}bits|=e<<2*i;}}
   *(u16*)d=c0;((u16*)d)[1]=c1;((unsigned*)d)[1]=bits;}
  fwrite(o,1,W*(long)W/2,f);free(o);
  int h=W/2;for(int y=0;y<h;y++)for(int x=0;x<h;x++)for(int k=0;k<3;k++){long a=3*(2*y*(long)W+2*x)+k;p[3*(y*(long)h+x)+k]=(p[a]+p[a+3]+p[a+3*W]+p[a+3*W+3]+2)/4;}}
 fclose(f);}
