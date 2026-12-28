#include <math.h>
// SVF mit beweglicher Frequenz; art 0 LP 1 BP 2 HP
void svf(float*x,const float*fc,int n,float q,int art,float sr){float a=0,b=0;for(int i=0;i<n;i++){float g=tanf(3.14159265f*fminf(fc[i],sr*.45f)/sr),k=1/q,a1=1/(1+g*(g+k)),a2=g*a1,a3=g*a2,v3=x[i]-b,v1=a1*a+a2*v3,v2=b+a2*a+a3*v3;a=2*v1-a;b=2*v2-b;x[i]=art==0?v2:art==1?k*v1:x[i]-k*v1-v2;}}
void kamm(float*x,int n,int d,float fb,float damp){static float z[65536];float l=0;for(int i=0;i<d;i++)z[i]=0;for(int i=0,p=0;i<n;i++){l+=damp*(z[p]-l);float y=x[i]+fb*l;z[p]=y;x[i]=y;if(++p>=d)p=0;}}
void komp(float*l,float*r,int n,float thr,float ratio,float at,float re,float sr){float e=0,ka=expf(-1/(at*sr)),kr=expf(-1/(re*sr));for(int i=0;i<n;i++){float p=fmaxf(fabsf(l[i]),fabsf(r[i]));e=p>e?ka*e+(1-ka)*p:kr*e+(1-kr)*p;float g=e>thr?powf(e/thr,1/ratio-1):1;l[i]*=g;r[i]*=g;}}
