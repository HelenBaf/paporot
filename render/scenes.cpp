// Небольшой трассировщик путей: лес, вода, туман, огонь. ./r scene W H spp out
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <functional>
#include <array>
#include <omp.h>
using namespace std;
struct V{float x,y,z;V(float a=0):x(a),y(a),z(a){}V(float a,float b,float c):x(a),y(b),z(c){}};
static inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}static inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V operator*(V a,V b){return{a.x*b.x,a.y*b.y,a.z*b.z};}static inline V operator*(V a,float b){return{a.x*b,a.y*b,a.z*b};}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}static inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static inline float len(V a){return sqrtf(dot(a,a));}static inline V norm(V a){return a*(1/(len(a)+1e-20f));}
static inline V mix(V a,V b,float t){return a*(1-t)+b*t;}static inline float mixf(float a,float b,float t){return a+(b-a)*t;}
static inline float cl(float x,float a=0,float b=1){return x<a?a:x>b?b:x;}static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
struct R{uint32_t s;R(uint32_t a=1):s(a*2654435761u^0x9E3779B9u){if(!s)s=1;for(int i=0;i<4;i++)f();}float f(){s^=s<<13;s^=s>>17;s^=s<<5;return (s>>8)*(1.f/16777216.f);}float r(float a,float b){return a+(b-a)*f();}};
static inline uint32_t hsh(int x,int y,int z){uint32_t h=x*374761393u+y*668265263u+z*2147483647u*3u+z*1274126177u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static inline float hf(int x,int y,int z){return (hsh(x,y,z)&0xffffff)*(1.f/16777216.f);}
static float noise(V p){int x=floorf(p.x),y=floorf(p.y),z=floorf(p.z);float a=p.x-x,b=p.y-y,c=p.z-z;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
 auto L=[&](int j,int k){return mixf(hf(x,y+j,z+k),hf(x+1,y+j,z+k),a);};return mixf(mixf(L(0,0),L(1,0),b),mixf(L(0,1),L(1,1),b),c);}
static float fbm(V p,int o){float s=0,a=.5;for(int i=0;i<o;i++){s+=a*noise(p);p=p*2.03f+V(17.1f,3.7f,9.2f);a*=.5;}return s;}
static float ridge(V p,int o){float s=0,a=.5;for(int i=0;i<o;i++){float n=1-fabsf(2*noise(p)-1);s+=a*n*n;p=p*2.07f+V(7.1f,1.7f,19.2f);a*=.48;}return s;}

/* ---- BVH ---- */
struct Box{V a=V(1e30f),b=V(-1e30f);void g(V p){a={min(a.x,p.x),min(a.y,p.y),min(a.z,p.z)};b={max(b.x,p.x),max(b.y,p.y),max(b.z,p.z)};}void g(const Box&o){g(o.a);g(o.b);}float ar()const{V d=b-a;return d.x<0?0:d.x*d.y+d.y*d.z+d.z*d.x;}};
struct Node{V a;int l;V b;int n;};
static inline float ax(V v,int i){return i==0?v.x:i==1?v.y:v.z;}
struct BVH{vector<Node>N;vector<int>id;
 void build(const vector<Box>&B,int leaf){id.resize(B.size());for(size_t i=0;i<id.size();i++)id[i]=i;N.clear();N.reserve(B.size()*2+2);N.push_back({});rec(B,0,0,B.size(),leaf);}
 void rec(const vector<Box>&B,int k,int s,int e,int leaf){Box b,c;for(int i=s;i<e;i++){b.g(B[id[i]]);c.g((B[id[i]].a+B[id[i]].b)*.5f);}N[k].a=b.a;N[k].b=b.b;
  int n=e-s;if(n<=leaf){N[k].l=s;N[k].n=n;return;}V d=c.b-c.a;int A=d.x>d.y?(d.x>d.z?0:2):(d.y>d.z?1:2);float lo=ax(c.a,A),w=ax(d,A);int m=(s+e)/2;
  if(w>1e-9f){const int K=16;Box bb[K];int cn[K]={0};auto bi=[&](int i){return min(K-1,int((ax((B[i].a+B[i].b)*.5f,A)-lo)/w*K));};for(int i=s;i<e;i++){int q=bi(id[i]);bb[q].g(B[id[i]]);cn[q]++;}
   float ra[K];int rc[K];Box t;int q=0;for(int i=K-1;i>0;i--){t.g(bb[i]);q+=cn[i];ra[i]=t.ar();rc[i]=q;}Box l;int lc=0;float best=1e30f;int bs=-1;for(int i=1;i<K;i++){l.g(bb[i-1]);lc+=cn[i-1];if(!lc||!rc[i])continue;float co=l.ar()*lc+ra[i]*rc[i];if(co<best){best=co;bs=i;}}
   if(bs>0)m=partition(id.begin()+s,id.begin()+e,[&](int i){return bi(i)<bs;})-id.begin();}
  if(m<=s||m>=e)m=(s+e)/2;int L=N.size();N.push_back({});N.push_back({});N[k].l=L;N[k].n=0;rec(B,L,s,m,leaf);rec(B,L+1,m,e,leaf);}};
enum{BARK,NEEDLE,GROUND,ROCK,CLOTH,WOOD,WINDOW,PAGE,WAX,GRASS,FERN,RED,BLUE,GOLD,ROOF,FLAME,CLOTH2,LEAF,DARK,CLOAK,ORB,LAV,SAGE,YEL,WR,WG,WV,WB,AME,QUA,CIT,BRASS,CLR,CLG,CLB,ORBV,ORBA};
struct T{V v,e,f;};
struct Mesh{vector<V>p;vector<uint8_t>m;vector<T>t;vector<uint8_t>tm;BVH b;Box bx;
 void tri(V a,V b,V c,int k){p.push_back(a);p.push_back(b);p.push_back(c);m.push_back(k);}void quad(V a,V b,V c,V d,int k){tri(a,b,c,k);tri(a,c,d,k);}
 void done(){vector<Box>B(m.size());for(size_t i=0;i<m.size();i++){for(int j=0;j<3;j++)B[i].g(p[i*3+j]);bx.g(B[i]);}b.build(B,4);t.resize(m.size());tm.resize(m.size());for(size_t i=0;i<m.size();i++){int k=b.id[i];t[i]={p[k*3],p[k*3+1]-p[k*3],p[k*3+2]-p[k*3]};tm[i]=m[k];}vector<V>().swap(p);}};
struct Inst{int m;V p;float c,s,k,tint;};
struct Hit{float t;V n;int mat;float tint;};
static vector<Mesh>M;static vector<Inst>I;static BVH TB;static vector<Inst>TI;
static inline bool ib(const Node&n,V o,V i,float tm,float&t){float a=(n.a.x-o.x)*i.x,b=(n.b.x-o.x)*i.x,c=(n.a.y-o.y)*i.y,d=(n.b.y-o.y)*i.y,e=(n.a.z-o.z)*i.z,f=(n.b.z-o.z)*i.z;t=max(max(min(a,b),min(c,d)),max(min(e,f),0.f));return min(min(max(a,b),max(c,d)),max(e,f))>=t&&t<tm;}
static inline V inv(V d){auto q=[](float x){return 1/(fabsf(x)<1e-12f?1e-12f:x);};return{q(d.x),q(d.y),q(d.z)};}
template<class F>static void walk(const BVH&b,V o,V d,float&tm,F leaf){V i=inv(d);int st[64],sp=0;float q;if(!ib(b.N[0],o,i,tm,q))return;st[sp++]=0;while(sp){const Node&n=b.N[st[--sp]];if(n.n){if(leaf(n.l,n.n))return;continue;}float a,c;bool A=ib(b.N[n.l],o,i,tm,a),C=ib(b.N[n.l+1],o,i,tm,c);if(A&&C){if(a<c){st[sp++]=n.l+1;st[sp++]=n.l;}else{st[sp++]=n.l;st[sp++]=n.l+1;}}else if(A)st[sp++]=n.l;else if(C)st[sp++]=n.l+1;}}
static bool trace(V o,V d,float tm,Hit&h,bool any){h.t=tm;bool ok=false;walk(TB,o,d,h.t,[&](int f,int n){for(int q=f;q<f+n;q++){const Inst&in=TI[q];V r=o-in.p;float k=1/in.k;V O={(in.c*r.x-in.s*r.z)*k,r.y*k,(in.s*r.x+in.c*r.z)*k},D={(in.c*d.x-in.s*d.z)*k,d.y*k,(in.s*d.x+in.c*d.z)*k};const Mesh&m=M[in.m];
  walk(m.b,O,D,h.t,[&](int f2,int n2){for(int j=f2;j<f2+n2;j++){const T&t=m.t[j];V p=cross(D,t.f);float de=dot(t.e,p);if(fabsf(de)<1e-14f)continue;float id=1/de;V s=O-t.v;float u=dot(s,p)*id;if(u<0||u>1)continue;V q2=cross(s,t.e);float v=dot(D,q2)*id;if(v<0||u+v>1)continue;float tt=dot(t.f,q2)*id;if(tt>1e-3f&&tt<h.t){h.t=tt;h.mat=m.tm[j];h.tint=in.tint;V n=cross(t.e,t.f);h.n={in.c*n.x+in.s*n.z,n.y,-in.s*n.x+in.c*n.z};ok=true;if(any)return true;}}return false;});if(ok&&any)return true;}return false;});if(ok&&!any)h.n=norm(h.n);return ok;}

/* ---- Формы ---- */
static void cyl(Mesh&m,V a,V b,float r0,float r1,int k,int n=10,bool cap=true){V d=norm(b-a),u=norm(cross(d,fabsf(d.y)<.9f?V(0,1,0):V(1,0,0))),w=cross(d,u);for(int i=0;i<n;i++){float p=i*6.28318f/n,q=(i+1)*6.28318f/n;V A=u*cosf(p)+w*sinf(p),B=u*cosf(q)+w*sinf(q);m.quad(a+A*r0,a+B*r0,b+B*r1,b+A*r1,k);if(cap)m.tri(b,b+A*r1,b+B*r1,k);if(cap)m.tri(a,a+B*r0,a+A*r0,k);}}
static void box(Mesh&m,V c,V h,float yaw,int k,float pitch=0){float C=cosf(yaw),S=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);V p[8];for(int i=0;i<8;i++){V q={i&1?h.x:-h.x,i&2?h.y:-h.y,i&4?h.z:-h.z};q={q.x,q.y*cp-q.z*sp,q.y*sp+q.z*cp};p[i]=c+V(C*q.x+S*q.z,q.y,-S*q.x+C*q.z);}int f[6][4]={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}};for(auto&q:f)m.quad(p[q[0]],p[q[1]],p[q[2]],p[q[3]],k);}
static void blob(Mesh&m,V c,V r,int seed,float amp,int k,int nu=56,int nv=28,float sq=1){auto P=[&](int i,int j){float a=i%nu*6.28318f/nu,b=j*3.14159f/nv;V d={sinf(b)*cosf(a),cosf(b),sinf(b)*sinf(a)};auto pw=[&](float x){return copysignf(powf(fabsf(x),sq),x);};V e={pw(d.x),pw(d.y),pw(d.z)};float n=1+amp*(fbm(d*1.6f+V(seed*3.3f),5)-.5f)*2+amp*.35f*(ridge(d*5+V(seed),3)-.4f);return c+e*r*n;};
 for(int i=0;i<nu;i++)for(int j=0;j<nv;j++)m.quad(P(i,j),P(i+1,j),P(i+1,j+1),P(i,j+1),k);}
static Mesh conifer(int seed,int W,int tw,int nd){R r(seed);Mesh m;const float H=20;V q[9];for(int i=0;i<9;i++)q[i]={(r.f()-.5f)*.25f*i/4,i*H/8,(r.f()-.5f)*.25f*i/4};for(int i=0;i<8;i++)cyl(m,q[i],q[i+1],.30f*(1-i/8.2f)+.02f,.30f*(1-(i+1)/8.2f)+.02f,BARK,9,false);
 auto tr=[&](float y){float f=y/H*8;int i=min(7,int(f));return mix(q[i],q[i+1],f-i);};float base=r.r(.08,.2);
 for(int w=0;w<W;w++){float f=(w+r.f())/W;float y=H*(base+(1-base)*powf(f,.92f));float L=(3.6f*powf(1-f,.8f)+.12f)*r.r(.65,1.12);int nb=5+r.f()*3;float a0=r.f()*6.28f;for(int b=0;b<nb;b++){float a=a0+b*6.283f/nb+r.r(-.3,.3);float l=L*r.r(.6,1.1);if(r.f()<.06f)continue;V d={cosf(a),0,sinf(a)},s={-d.z,0,d.x};V o=tr(y);float dr=mixf(.62f,-.15f,f)*r.r(.8,1.2);auto P=[&](float t){return o+d*(l*t)+V(0,-dr*l*(t*1.0f-.55f*t*t*t),0);};
   for(int i=0;i<4;i++)cyl(m,P(i/4.f),P((i+1)/4.f),.035f*(1-i/4.5f),.035f*(1-(i+1)/4.5f),BARK,3,false);
   int n=max(4,int(tw*l/3.6f+3));for(int i=0;i<n;i++){float t=.12f+.9f*(i+r.f())/n;V p=P(min(t,1.f));for(int sd=-1;sd<2;sd+=2){float tl=(.75f*(1.05f-t)+.18f)*r.r(.6,1.1)*min(1.f,.4f+l/3);V dd=norm(d*r.r(.5,.9)+s*(sd*r.r(.6,1))+V(0,r.r(-.45,-.05),0));V up=norm(cross(dd,cross(V(0,1,0),dd))),si=cross(dd,up);
     for(int k=0;k<nd;k++){float u=(k+.5f)/nd;V c=p+dd*(tl*u)+V(0,-.18f*tl*u*u,0);float hw=.085f*r.r(.7,1.2)*(1-u*.45f);float an=r.f()*3.14f;V x=si*cosf(an)+up*(sinf(an)*.8f);V fw=dd*(tl/nd*1.15f);m.tri(c-x*hw+fw*.7f,c-fw*.5f,c+x*hw+fw*.7f,NEEDLE);if(k%2==0)m.tri(c-dd*.02f,c+x*(hw*.5f)+fw,c+x*(hw*-.2f)+fw*1.5f,NEEDLE);}}}}}
 m.done();return m;}
static Mesh fern(int seed){R r(seed);Mesh m;int nf=11;for(int f=0;f<nf;f++){float a=f*6.283f/nf+r.r(-.25,.25),L=r.r(.75,1.1),le=r.r(.9,1.25);V d={cosf(a),0,sinf(a)},s={-d.z,0,d.x};auto P=[&](float t){return d*(L*(t*.85f))+V(0,L*le*(1.15f*t-.95f*t*t),0)+s*(.08f*t*t*(f%3-1));};for(int i=0;i<10;i++)cyl(m,P(i*.1f),P(i*.1f+.1f),.006f*(1.1f-i*.1f),.006f*(1-i*.1f),FERN,3,false);
  for(int i=3;i<34;i++){float t=i/34.f;V p=P(t),tg=norm(P(t+.02f)-p),up=cross(s,tg);float w=.27f*L*powf(sinf(3.1416f*(.12f+.88f*powf(t,.8f))),.9f)+.01f;for(int sd=-1;sd<2;sd+=2){V dd=norm(s*sd+tg*.35f+up*r.r(-.25,.05));V sid=norm(cross(up,dd));int n=9;for(int k=0;k<n;k++){float u=(k+.3f)/n;V c=p+dd*(w*u)+up*(-.12f*w*u*u);float h=w*.17f*(1-u*.85f)+.002f;V fw=dd*(w/n*.95f);m.tri(c,c+sid*h+fw*1.0f,c+fw,FERN);m.tri(c,c+fw,c-sid*h+fw*1.0f,FERN);}}}}m.done();return m;}
static Mesh grass(int seed){R r(seed);Mesh m;for(int i=0;i<70;i++){float a=r.f()*6.28f,q=.22f*sqrtf(r.f());V o={cosf(a)*q,-.03f,sinf(a)*q};float h=r.r(.12,.42),b=r.r(.05,.26),c=r.f()*6.28f;V d={cosf(c),0,sinf(c)},s={-d.z*.006f,0,d.x*.006f};V p=o;for(int k=1;k<=3;k++){float t=k/3.f;V n=o+V(0,h*(t-.25f*t*t),0)+d*(b*t*t);float w0=1-(k-1)/3.f,w1=1-t;m.tri(p-s*w0,p+s*w0,n+s*w1,GRASS);if(k<3)m.tri(p-s*w0,n+s*w1,n-s*w1,GRASS);p=n;}}m.done();return m;}

/* ---- Сцена ---- */
struct Light{V p,c;float r;};
struct Sc{V cam,at;float fov=50,ap=0,foc=10;V sun=norm(V(0,.3,1)),sunc=V(1),zen,hor,glow;float gp=8,sunr=.01,moon=0,stars=0,cloud=.5,exp=1;V fogc;float fog=.002,fogH=30;bool water=false;V fire;float fs=0;int land=0;float clear=9;int trees=5000;float cloudb=.6;float mt=1;}S;
static vector<Light>LT;
static float pathx(float z){return 3.2f*sinf(z*.045f)+1.2f*sinf(z*.11f+1);}
static float land(float x,float z){float n=(fbm(V(x*.02f,0,z*.02f),4)-.47f);float r=sqrtf(x*x+z*z);
 float mt=ss(380,1500,r)*(ridge(V(x*.0011f+3,5,z*.0011f+1),6)*760+60)*S.mt;
 if(S.land==0){float ex=x/190,ez=(z-185)/168;float w=.16f*(fbm(V(x*.013f+4,1,z*.013f),3)-.45f);float d=sqrtf(ex*ex+ez*ez)-1+w;float h=d<0?max(-6.f,d*22):min(d,1.1f)*26*(.5f+ss(0,1.2f,d));return h+n*ss(.02f,.3f,d)*22+mt+(d>0?.25f*(fbm(V(x*.6f,2,z*.6f),3)-.45f):0);}
 if(S.land==2){float p=fabsf(x-pathx(z));return ss(1,16,p)*2.6f+ss(12,90,p)*22+n*ss(2,20,p)*9+.22f*(fbm(V(x*.9f,2,z*.9f),3)-.45f)*ss(.4f,2,p);}
 if(S.land==3){float v=fabsf(x*.9f+18*sinf(z*.008f));float vz=ss(30,75,z);return ss(25,330,v)*120*vz+n*30*ss(10,120,v)*vz+3.f*n+mt+ss(75,8,r+max(0.f,z)*.4f)*46;}
 float g=.18f*(fbm(V(x*.7f,2,z*.7f),4)-.47f)+n*1.4f*ss(3,20,r);return g+ss(22,160,r)*24+mt;}
static V sky(V d,bool disc){float y=max(d.y,0.f);V c=mix(S.hor,S.zen,powf(y,.55f));float g=max(dot(d,S.sun),0.f);c=c+S.glow*(powf(g,S.gp)+.6f*powf(g,S.gp*9));float cov=0;
 if(d.y>.005f){V q={d.x/(d.y+.16f)*1.3f,3.1f,d.z/(d.y+.16f)*1.3f};float f=fbm(q+V(fbm(q*1.7f,3)*1.2f),6);cov=ss(1-S.cloud*.72f,1.0f-S.cloud*.72f+.33f,f+.28f)*ss(.0f,.16f,d.y);V cc=mix(S.hor*1.15f,S.zen,.35f)*S.cloudb+S.glow*(.9f*powf(g,S.gp*.6f))*(1.2f-cov*.6f);c=mix(c,cc,cov*.85f);}
 if(disc&&S.stars>0&&d.y>0){float k=260;float th=atan2f(d.z,d.x)/6.28318f*k*2,ph=acosf(cl(d.y,-1,1))/3.14159f*k;int a=floorf(th),b=floorf(ph);float h=hf(a,b,5);if(h>.965f){float dx=th-a-.5f+(hf(a,b,7)-.5f)*.5f,dy=ph-b-.5f;float r2=(dx*dx*max(.05f,1-d.y*d.y)+dy*dy);c=c+V(.9f,.95f,1.1f)*(S.stars*powf((h-.965f)/.035f,3)*expf(-r2*40)*(1-cov));}}
 if(disc&&S.moon>0){float a=acosf(cl(dot(d,S.sun),-1,1))/S.moon;if(a<1.03f){V u=norm(cross(V(0,1,0),S.sun)),v=cross(S.sun,u);V e={dot(d,u)/S.moon,dot(d,v)/S.moon,0};float n=fbm(e*1.9f+V(4.2f,1.3f,7),5),cr=ridge(e*5+V(9,2,1),4);V mc=V(1.0f,.95f,.84f)*(1.05f-.75f*ss(.42f,.62f,n)*.8f+.22f*(cr-.45f));mc=mc*(.82f+.18f*sqrtf(max(0.f,1-a*a)));c=mix(c,mc*S.gp*0+mc*3.6f*mixf(1,.35f,cov),ss(1.02f,.985f,a));}}
 return c;}
static V rip(float x,float z,float t){float a=.055f/(1+t*.012f);auto f=[&](float x,float z){return fbm(V(x*.55f,0,z*1.5f),4)+.35f*fbm(V(x*3,2,z*6),3);};float e=.05f,b=f(x,z);float calm=.25f+ss(.4f,.62f,fbm(V(x*.03f,1,z*.05f),3));return norm(V(-(f(x+e,z)-b)/e*a*calm*.5f,1,-(f(x,z+e)-b)/e*a*calm*.5f));}
struct Mat{V a;float tr=0;V e;};
static Mat shade(int m,V p,V&n,float tint){Mat r;float k=fbm(p*1.3f,3);switch(m){
 case NEEDLE:r.a=mix(V(.035f,.075f,.035f),V(.10f,.15f,.055f),tint)*(.7f+.6f*k);r.tr=.35f;break;
 case BARK:{float b=fbm(V(p.x*9,p.y*1.6f,p.z*9),4);r.a=mix(V(.07f,.05f,.038f),V(.24f,.19f,.15f),ss(.3f,.65f,b));if(k>.55f)r.a=mix(r.a,V(.09f,.13f,.04f),.5f);n=norm(n+V(b-.47f,0,.47f-b)*1.3f);break;}
 case FERN:r.a=mix(V(.07f,.16f,.03f),V(.20f,.27f,.06f),tint);r.tr=.5f;break;
 case GRASS:r.a=mix(V(.09f,.14f,.035f),V(.25f,.23f,.09f),tint);r.tr=.4f;break;
 case GROUND:{float h=land(p.x,p.z),e=.12f;n=norm(V(h-land(p.x+e,p.z),e,h-land(p.x,p.z+e)));float s=n.y;float l=len(p-S.cam);float d=fbm(p*6,4);V soil=mix(V(.07f,.05f,.03f),V(.19f,.14f,.085f),d*1.2f),mo=mix(V(.05f,.085f,.022f),V(.13f,.16f,.045f),k*1.1f);r.a=mix(soil,mo,ss(.38f,.58f,fbm(p*.5f+V(8),4)));
  if(S.land==2){float q=fabsf(p.x-pathx(p.z)+.5f*(d-.5f));r.a=mix(V(.22f,.165f,.105f)*(.6f+.8f*d),r.a,ss(.7f,1.7f,q));}
  if(l>300){V rk=V(.17f,.17f,.18f)*(.5f+d);r.a=mix(r.a*.6f,rk,ss(.86f,.7f,s));r.a=mix(r.a,V(.75f,.78f,.82f),ss(230,340,p.y+(d-.5f)*90)*ss(.55f,.75f,s));}if(S.water)r.a=r.a*(.35f+.65f*ss(0,.5f,p.y));if(l<60){float q=.02f;float g=fbm(p*14,3);n=norm(n+V(g-fbm((p+V(q,0,0))*14,3),0,g-fbm((p+V(0,0,q))*14,3))*2.2f);}break;}
 case ROCK:{float d=fbm(p*5,5),q=.015f;r.a=mix(V(.11f,.11f,.105f),V(.36f,.35f,.32f),d);float g=fbm(p*11,4);n=norm(n+V(g-fbm((p+V(q,0,0))*11,4),g-fbm((p+V(0,q,0))*11,4),g-fbm((p+V(0,0,q))*11,4))*3.f);float mo=ss(.25f,.8f,n.y+.7f*(k-.45f));r.a=mix(r.a,V(.09f,.13f,.035f),mo*.85f);float li=ss(.6f,.68f,fbm(p*4+V(20),3));r.a=mix(r.a,V(.5f,.5f,.4f),li*.5f);break;}
 case CLOTH:r.a=mix(V(.42f,.22f,.40f),V(.62f,.50f,.46f),ss(.0f,.5f,sinf(atan2f(p.x-S.fire.x,p.z-S.fire.z)*8)))*(.8f+.4f*fbm(p*7,3));r.tr=.55f;break;
 case CLOTH2:{float s=sinf(p.x*7.5f);r.a=(s>0?V(.55f,.07f,.07f):V(.72f,.66f,.52f))*(.8f+.4f*fbm(p*8,3));r.tr=.45f;break;}
 case WOOD:{float b=fbm(V(p.x*2.2f,p.y*14,p.z*2.2f),4);r.a=mix(V(.09f,.055f,.032f),V(.30f,.20f,.12f),b)*(.7f+.6f*k);break;}
 case WINDOW:r.e=V(9,4.4f,1.3f)*(.55f+.9f*fbm(p*3,3));r.a=V(.1f);break;
 case PAGE:{float s=.75f+.25f*noise(V(p.x*3,p.y*420,p.z*3));r.a=V(.72f,.62f,.45f)*s;r.tr=.1f;break;}
 case WAX:r.a=V(.86f,.76f,.58f);r.tr=.4f;break;
 case RED:r.a=V(.28f,.035f,.03f)*(.6f+.8f*fbm(p*30,4));break;case BLUE:r.a=V(.04f,.07f,.13f)*(.6f+.8f*fbm(p*30,4));break;case GOLD:r.a=V(.75f,.5f,.16f);break;case DARK:r.a=V(.03f,.025f,.02f);break;
 case ROOF:{float b=fbm(V(p.x*8,p.y*3,p.z*8),4);r.a=mix(V(.09f,.075f,.05f),V(.24f,.20f,.13f),b);if(k>.42f)r.a=mix(r.a,V(.10f,.15f,.035f),ss(.42f,.6f,k)*.8f);n=norm(n+V(b-.47f,.1f,.47f-b)*1.2f);break;}
 case LEAF:r.a=mix(V(.22f,.18f,.34f),V(.25f,.28f,.12f),tint);r.tr=.3f;break;
 case LAV:r.a=V(.34f,.22f,.62f)*(.7f+.6f*k);r.tr=.3f;break;case SAGE:r.a=V(.30f,.42f,.27f)*(.7f+.6f*k);r.tr=.3f;break;case YEL:r.a=V(.80f,.55f,.07f);r.tr=.3f;break;
 case WR:r.a=V(.62f,.045f,.05f);r.tr=.3f;break;case WG:r.a=V(.10f,.42f,.17f);r.tr=.3f;break;case WV:r.a=V(.36f,.14f,.60f);r.tr=.3f;break;case WB:r.a=V(.09f,.22f,.58f);r.tr=.3f;break;
 case CLR:r.a=V(.26f,.035f,.05f)*(.6f+.8f*fbm(p*12,3));r.tr=.05f;break;case CLG:r.a=V(.05f,.17f,.09f)*(.6f+.8f*fbm(p*12,3));r.tr=.05f;break;case CLB:r.a=V(.05f,.09f,.24f)*(.6f+.8f*fbm(p*12,3));r.tr=.05f;break;case ORBV:r.e=V(17,7,24);break;case ORBA:r.e=V(24,13,3);break;
 case AME:r.a=V(.52f,.24f,.80f)*(.75f+.5f*fbm(p*40,3));r.tr=.6f;break;case QUA:r.a=V(.82f,.88f,.93f);r.tr=.6f;break;case CIT:r.a=V(.92f,.55f,.12f);r.tr=.6f;break;
 case BRASS:r.a=V(.62f,.40f,.14f)*(.7f+.6f*fbm(p*25,3));break;
 case CLOAK:r.a=V(.075f,.045f,.10f)*(.6f+.8f*fbm(p*12,3));r.tr=.05f;break;
 case ORB:r.e=V(5,20,24);break;
 case FLAME:r.e=V(34,17,4.5f);break;}return r;}
static float tau(float y,float dy,float t){float a=S.fog*expf(-max(y,-8.f)/S.fogH);float k=dy/S.fogH;return fabsf(k)<1e-5f?a*t:a*(1-expf(-cl(k*t,-20,60)))/k;}
static V fireE(V o,V d,float tm){V c=S.fire+V(0,.95f*S.fs,0);float R0=1.35f*S.fs;V q=o-c;float b=dot(q,d),cc=dot(q,q)-R0*R0,D=b*b-cc;if(D<0)return V(0);D=sqrtf(D);float a=max(0.f,-b-D),e=min(tm,-b+D);if(e<=a)return V(0);V s;const int N=44;float dt=(e-a)/N;for(int i=0;i<N;i++){V p=(o+d*(a+(i+.5f)*dt)-S.fire)*(1/S.fs);if(p.y<0||p.y>2.3f)continue;float y=p.y;V w=p+V(fbm(V(p.x*2.2f,p.y*1.5f-3,p.z*2.2f),4)-.47f,0,fbm(V(p.x*2.2f+9,p.y*1.5f,p.z*2.2f),4)-.47f)*(1.15f*y);float r=sqrtf(w.x*w.x+w.z*w.z);float ra=.46f*powf(cl(1-y/2.1f),.8f)*(.55f+.6f*ss(0,.35f,y));float n=fbm(V(w.x*5,y*2.4f,w.z*5),4);float de=ss(1,.35f,r/(ra+1e-3f)+(.5f-n)*1.9f);if(de<=0)continue;V col=mix(V(1,.13f,.01f),V(1,.55f,.15f),de*de*(1.1f-.35f*y));s=s+col*(de*de*dt/S.fs*8.5f*(1-.35f*y/2));}return s;}
static V cosd(V n,R&r){float a=6.28318f*r.f(),z=2*r.f()-1,s=sqrtf(1-z*z);return norm(n+V(s*cosf(a),z,s*sinf(a))*.999f);}
static V sund(R&r){V u=norm(cross(V(0,1,0),S.sun)),v=cross(S.sun,u);float a=6.28318f*r.f(),q=S.sunr*sqrtf(r.f());return norm(S.sun+u*(q*cosf(a))+v*(q*sinf(a)));}
static bool vis(V o,V d,float t){Hit h;return !trace(o,d,t,h,true);}
static inline int pickl(V p,R&r,float&w){float W[64],s=0;int n=min<int>(64,LT.size());for(int i=0;i<n;i++){V q=LT[i].p-p;W[i]=(LT[i].c.x+LT[i].c.z)/(dot(q,q)+.15f);s+=W[i];}float u=r.f()*s;int i=0;while(i<n-1&&u>W[i]){u-=W[i];i++;}w=s/max(W[i],1e-12f);return i;}
static inline int pickr(V o,V d,float te,R&r,float&w){float W[64],s=0;int n=min<int>(64,LT.size());for(int i=0;i<n;i++){V q=LT[i].p-o;float t=cl(dot(q,d),0,te);V e=q-d*t;W[i]=(LT[i].c.x+LT[i].c.z)/(sqrtf(dot(e,e))+.1f);s+=W[i];}float u=r.f()*s;int i=0;while(i<n-1&&u>W[i]){u-=W[i];i++;}w=s/max(W[i],1e-12f);return i;}
static V Li(V o,V d,R&r,float*dep){V L,th(1);bool spec=true;int db=0;for(int b=0;b<6;b++){Hit h;bool ok=trace(o,d,1e5f,h,false);float t=ok?h.t:1e5f;bool wat=false;if(S.water&&d.y<0){float w=-o.y/d.y;if(w>1e-3f&&w<t){t=w;wat=true;}}if(b==0&&dep)*dep=t;
  float te=min(t,3500.f);if(S.fs>0&&spec)L=L+th*fireE(o,d,te);
  float ta=tau(o.y,d.y,te),Tr=expf(-ta);
  if(spec&&ta>1e-4f){float tt=-logf(1-r.f()*(1-Tr));float s=te*tt/max(ta,1e-6f);for(int i=0;i<4;i++){float a=S.fog*expf(-max(o.y+d.y*s,-8.f)/S.fogH);s=cl(s-(tau(o.y,d.y,s)-tt)/max(a,1e-7f),0,te);}V p=o+d*s;float c=dot(d,S.sun),g=.72f,ph=.0796f*(1-g*g)/powf(1+g*g-2*g*c,1.5f)*.75f+.02f;V in=S.fogc;V sd=sund(r);if(vis(p,sd,S.land==0||S.land==3?160.f:90.f))in=in+S.sunc*ph;L=L+th*in*(1-Tr);
   if(LT.size()){float lw;const Light&l=LT[pickr(o,d,te,r,lw)];float D=dot(l.p-o,d);float hh=max(len(l.p-(o+d*D)),.03f);float A=atanf(-D/hh),B=atanf((te-D)/hh);float q=hh*tanf(mixf(A,B,r.f()));float s2=D+q;V p2=o+d*s2;V w=l.p-p2;float r2=max(dot(w,w),.02f),rr=sqrtf(r2);float a=S.fog*expf(-max(p2.y,-8.f)/S.fogH);float pdf=hh/((B-A)*(hh*hh+q*q));if(vis(p2,w*(1/rr),rr-l.r-.03f)){V c=l.c*(a*expf(-tau(o.y,d.y,s2))*.0796f/r2/pdf*lw);float mx=max(c.x,max(c.y,c.z));if(mx>4)c=c*(4/mx);L=L+th*c;}}}
  else if(!spec)L=L+th*S.fogc*(1-Tr);
  th=th*Tr;
  if(!ok&&!wat){L=L+th*sky(d,spec);break;}
  V p=o+d*t;
  if(wat){V n=rip(p.x,p.z,t);float c=max(.02f,-dot(d,n));float F=.02f+.98f*powf(1-c,5);L=L+th*S.fogc*(.12f*(1-F));th=th*F;d=d+n*(2*c);if(d.y<.002f)d.y=.002f;d=norm(d);o=p+V(0,.003f,0);continue;}
  V n=h.n;if(dot(n,d)>0)n=n*-1;V gn=n;Mat m=shade(h.mat,p,n,h.tint);if(dot(n,d)>0)n=gn;if(spec)L=L+th*m.e;if(m.e.x>0)break;
  float ep=1e-3f+t*2e-5f;if(db>=1&&(!LT.size()||r.f()<.5f)){L=L+th*m.a*(mix(S.hor,S.zen,.5f)*.45f+S.sunc*.035f)*(LT.size()?2.f:1.f);break;}if(db>=1)th=th*2;V sd=sund(r);float c=dot(sd,n);float w=c>0?1-m.tr*.5f:m.tr*.5f;if(w>0&&(c>0||m.tr>0)){V q=p+gn*(dot(sd,gn)>0?ep:-ep);if(vis(q,sd,1e5f))L=L+th*m.a*S.sunc*(fabsf(c)*w*.3183f);}
  if(LT.size()){float lw;const Light&l=LT[pickl(p,r,lw)];V j={r.f()-.5f,r.f()-.5f,r.f()-.5f};V w3=l.p+j*(1.6f*l.r)-p;float r2=max(dot(w3,w3),.01f),rr=sqrtf(r2);w3=w3*(1/rr);float c2=dot(w3,n);float w2=c2>0?1-m.tr*.5f:m.tr*.5f;if(w2>0){V q=p+gn*(dot(w3,gn)>0?ep:-ep);if(rr<l.r*2||vis(q,w3,rr-l.r*1.5f)){V cc=m.a*l.c*(fabsf(c2)*w2*.3183f/r2*lw);float mx=max(cc.x,max(cc.y,cc.z));if(db>0&&mx>3)cc=cc*(3/mx);L=L+th*cc;}}}
  th=th*m.a;bool back=r.f()<m.tr*.5f;V nd=cosd(back?n*-1:n,r);if(++db>=2){L=L+th*mix(S.hor,S.zen,.5f)*.4f;break;}o=p+gn*(dot(nd,gn)>0?ep:-ep);d=nd;spec=false;}
 return L;}

static float gy(float x,float z){return land(x,z);}
static void candle(Mesh&m,V p,float r,float h,float pw){cyl(m,p,p+V(0,h,0),r,r*.97f,WAX,20);blob(m,p+V(0,h+r*1.0f,0),V(r*.27f,r*.95f,r*.27f),1,.05f,FLAME,12,10);LT.push_back({p+V(0,h+r*1.3f,0),V(1,.50f,.17f)*pw,r*1.2f});}
static void hut(Mesh&m,V o,float yaw,float s,bool herbs,R&r){float C=cosf(yaw),Sn=sinf(yaw);auto P=[&](float x,float y,float z){return o+V(C*x+Sn*z,y,-Sn*x+C*z)*s;};
 for(int i=0;i<11;i++){float y=.15f+i*.26f;float j=r.r(-.05,.05);cyl(m,P(-2.75f+j,y,2),P(-.62f,y,2),.14f*s,.135f*s,WOOD,10);if(i<9){if(i<4||i>6)cyl(m,P(.62f,y,2),P(2.75f+j,y,2),.14f*s,.135f*s,WOOD,10);else{cyl(m,P(.62f,y,2),P(1.05f,y,2),.14f*s,.14f*s,WOOD,10);cyl(m,P(2.1f,y,2),P(2.75f+j,y,2),.14f*s,.14f*s,WOOD,10);}}else cyl(m,P(-2.75f,y,2),P(2.75f,y,2),.14f*s,.14f*s,WOOD,10);cyl(m,P(-2.75f,y,-2),P(2.75f,y,-2),.14f*s,.14f*s,WOOD,10);for(int k=-1;k<2;k+=2){if(k<0&&i>3&&i<7){cyl(m,P(k*2.5f,y+.13f,2.25f),P(k*2.5f,y+.13f,.6f),.14f*s,.14f*s,WOOD,10);cyl(m,P(k*2.5f,y+.13f,-.6f),P(k*2.5f,y+.13f,-2.25f),.14f*s,.14f*s,WOOD,10);}else cyl(m,P(k*2.5f,y+.13f,2.25f),P(k*2.5f,y+.13f,-2.25f),.14f*s,.14f*s,WOOD,10);}}
 m.quad(P(1.0f,1.05f,1.95f),P(2.15f,1.05f,1.95f),P(2.15f,2.0f,1.95f),P(1.0f,2.0f,1.95f),WINDOW);m.quad(P(-2.46f,1.1f,-.65f),P(-2.46f,1.1f,.65f),P(-2.46f,2.05f,.65f),P(-2.46f,2.05f,-.65f),WINDOW);
 box(m,P(1.57f,1.52f,2.05f),V(.03f,.5f,.03f)*s,yaw,DARK);box(m,P(1.57f,1.52f,2.05f),V(.56f,.03f,.03f)*s,yaw,DARK);box(m,P(-2.55f,1.55f,0),V(.03f,.5f,.03f)*s,yaw,DARK);box(m,P(0,1.05f,1.96f),V(.62f,1.05f,.05f)*s,yaw,WOOD);box(m,P(.42f,1.0f,2.03f),V(.03f,.08f,.03f)*s,yaw,GOLD);
 for(int k=-1;k<2;k+=2)for(int a=0;a<18;a++)for(int b=0;b<34;b++){float u=a/18.f,x=-3.25f+b*.195f+(a%2)*.09f;float y0=4.55f-u*2.35f,z0=k*u*2.95f,y1=y0-.29f,z1=z0+k*.33f;float w=.092f,l=r.r(-.05,.05),q=.05f+r.f()*.03f;m.quad(P(x-w,y0+q*.2f,z0),P(x+w,y0+q*.2f,z0),P(x+w,y1+q+l,z1),P(x-w,y1+q+l,z1),ROOF);m.quad(P(x-w,y1+q+l,z1),P(x+w,y1+q+l,z1),P(x+w,y1+l,z1),P(x-w,y1+l,z1),ROOF);}
 for(int k=-1;k<2;k+=2){m.tri(P(k*2.5f,2.9f,-2.2f),P(k*2.5f,2.9f,2.2f),P(k*2.5f,4.5f,0),WOOD);}m.quad(P(-3.2f,4.4f,0),P(3.2f,4.4f,0),P(3.2f,2.15f,2.9f),P(-3.2f,2.15f,2.9f),DARK);m.quad(P(-3.2f,4.4f,0),P(3.2f,4.4f,0),P(3.2f,2.15f,-2.9f),P(-3.2f,2.15f,-2.9f),DARK);
 for(int i=0;i<13;i++)for(int k=0;k<4;k++){float a=k*1.5708f+(i%2)*.785f;blob(m,P(1.5f+cosf(a)*.2f,3.5f+i*.145f,-.9f+sinf(a)*.2f),V(.23f,.105f,.23f)*s,i*4+k,.16f,ROCK,18,10,.7f);}
 LT.push_back({P(1.57f,1.5f,2.5f),V(1,.5f,.17f)*(5*s*s),.18f*s});LT.push_back({P(-2.95f,1.55f,0),V(1,.5f,.17f)*(4*s*s),.15f*s});
 if(herbs){for(int i=0;i<9;i++){V q=P(-2.6f+i*.62f,2.28f,2.72f);cyl(m,q,q-V(0,.16f,0),.008f,.008f,WOOD,4);for(int k=0;k<60;k++){float a=r.f()*6.28f,b=r.r(.02,.13);V e=q+V(cosf(a)*b,-.62f+r.r(-.12,.1),sinf(a)*b),g=q-V(0,.16f,0);V sd=V(-sinf(a),0,cosf(a))*.007f;m.tri(g-sd,g+sd,e,LEAF);m.tri(e-sd*2.5f,e+sd*2.5f,e+V(0,-.10f,0),LEAF);}}}}
static void lantern(Mesh&m,V p,float s,float pw){blob(m,p,V(.13f,.16f,.13f)*s,3,.02f,WINDOW,18,12);cyl(m,p+V(0,.15f*s,0),p+V(0,.2f*s,0),.07f*s,.05f*s,DARK,10);LT.push_back({p,V(1,.52f,.19f)*pw,.15f*s});}

static void lathe(Mesh&m,V o,vector<array<float,2>>p,int k,int n=48){for(size_t j=0;j+1<p.size();j++)for(int i=0;i<n;i++){auto Q=[&](int i,int j){float a=i*6.28318f/n;return o+V(cosf(a)*p[j][0],p[j][1],sinf(a)*p[j][0]);};m.quad(Q(i,j),Q(i+1,j),Q(i+1,j+1),Q(i,j+1),k);}}
/* пучок: a — срез стеблей, d — куда смотрят цветы */
static void bundle(Mesh&m,V a,V d,float L,int fl,int st,R&r,int n=46,float sp=.11f){d=norm(d);V u=norm(cross(d,fabsf(d.y)<.9f?V(0,1,0):V(1,0,0))),w=cross(d,u);for(int i=0;i<n;i++){float an=r.f()*6.28f,q=sqrtf(r.f());V e=u*(cosf(an)*q)+w*(sinf(an)*q);V b=a+e*.022f,k=a+d*(L*.36f)+e*.014f,t=a+d*(L*r.r(.86,1.04))+e*sp*.55f;cyl(m,b,k,.0022f,.0022f,st,4,false);cyl(m,k,t,.0022f,.0014f,st,4,false);
  for(int j=0;j<15;j++){float f=.52f+.48f*j/15.f;V c=k+(t-k)*f;float a2=r.f()*6.28f;V s=u*cosf(a2)+w*sinf(a2);float h=(fl==SAGE?.026f:.011f)*(1.15f-.4f*f);V fw=norm(d+s*.9f);V x=norm(cross(fw,s));m.tri(c-x*h*.35f,c+x*h*.35f,c+fw*h*1.7f,fl);m.tri(c+fw*h*.4f-x*h*.5f,c+fw*h*1.9f,c+fw*h*.4f+x*h*.5f,fl);}}
 for(int i=0;i<5;i++)cyl(m,a+d*(L*.34f+i*.006f),a+d*(L*.34f+i*.006f+.0055f),.019f,.019f,WR,18);}
static void crystal(Mesh&m,V o,float s,int n,int k,R&r){for(int i=0;i<n;i++){float a=i*2.4f,b=i?r.r(.25,.75):.05f,l=s*(i?r.r(.45,.8):1);V d=norm(V(cosf(a)*b,1,sinf(a)*b)),p=o+V(cosf(a),0,sinf(a))*(i?s*.16f:0);float w=l*r.r(.12,.16);cyl(m,p,p+d*l*.78f,w,w*1.06f,k,6);cyl(m,p+d*l*.78f,p+d*l,w*1.06f,w*.05f,k,6);}}
static void candleC(Mesh&m,V p,float r,float h,float pw,int k){candle(m,p,r,h,pw);cyl(m,p,p+V(0,h*.985f,0),r*1.015f,r*.985f,k,24,false);lathe(m,p,{{{r*1.6f,0}},{{r*1.7f,.006f}},{{r*1.7f,.012f}},{{r*1.05f,.012f}}},BRASS,30);}
static void mage(Mesh&m,V o,float yaw,float s,float pw,int CK=CLOAK,int OB=ORB,bool st=true,bool face=false){float C=cosf(yaw),Q=sinf(yaw);auto P=[&](float x,float y,float z){return o+V(C*x+Q*z,y,-Q*x+C*z)*s;};
 float ys[]={-.05f,.12f,.35f,.65f,.95f,1.2f,1.36f,1.45f,1.52f},rs[]={.47f,.43f,.375f,.315f,.275f,.255f,.225f,.15f,.09f};const int N=120,K=40;
 auto S1=[&](int i,int j){float t=j*8.f/K;int k=min(7,int(t));float f=t-k,y=mixf(ys[k],ys[k+1],f),r=mixf(rs[k],rs[k+1],ss(0,1,f)*.5f+f*.5f),a=i*6.28318f/N;float fo=cl(1.25f-y*.85f);r*=1+.11f*fo*sinf(a*9+1.3f*sinf(y*2.2f))+.05f*fo*sinf(a*17+y*3);return P(r*1.08f*cosf(a),y+(j==0?.03f*sinf(a*9):0),r*.82f*sinf(a)-.10f*fo*fo*(sinf(a)<0?-sinf(a):0));};
 for(int i=0;i<N;i++)for(int j=0;j<K;j++)m.quad(S1(i,j),S1(i+1,j),S1(i+1,j+1),S1(i,j+1),CK);
 auto H=[&](int i,int j){float a=i*6.28318f/48,b=j*3.14159f/24;float y=cosf(b),r=sinf(b);float pt=y>0?1+.38f*y*y*y:1;float z=r*sinf(a);if(z>.55f)z=.55f-(z-.55f)*1.6f;return P(.155f*r*cosf(a)*(1+.25f*max(0.f,-y)),1.63f+.19f*y*pt,.175f*z-.07f*max(0.f,y)*y);};
 for(int i=0;i<48;i++)for(int j=0;j<24;j++)m.quad(H(i,j),H(i+1,j),H(i+1,j+1),H(i,j+1),CK);
 cyl(m,P(.20f,1.36f,.02f),P(.37f,1.12f,.20f),.095f*s,.10f*s,CK,18);cyl(m,P(.37f,1.12f,.20f),P(.44f,1.20f,.42f),.10f*s,.125f*s,CK,18);cyl(m,P(-.20f,1.36f,.02f),P(-.31f,.98f,.12f),.095f*s,.11f*s,CK,18);blob(m,P(.455f,1.22f,.46f),V(.04f,.05f,.04f)*s,2,.1f,WAX,12,8);
 if(face)blob(m,P(0,1.605f,.088f),V(.088f,.125f,.034f)*s,1,.02f,DARK,24,16);if(!st)return;
 for(int i=0;i<8;i++){auto G=[&](int i){float y=i*.245f;return P(.46f+.012f*sinf(i*2.1f),y,.47f+.012f*cosf(i*1.7f));};cyl(m,G(i),G(i+1),.021f*s,.021f*s,WOOD,9);}
 for(int k=0;k<4;k++){float a=k*1.57f;cyl(m,P(.46f,1.95f,.47f),P(.46f+.07f*cosf(a),2.05f,.47f+.07f*sinf(a)),.016f*s,.012f*s,WOOD,7);cyl(m,P(.46f+.07f*cosf(a),2.05f,.47f+.07f*sinf(a)),P(.46f+.03f*cosf(a),2.19f,.47f+.03f*sinf(a)),.012f*s,.004f*s,WOOD,7);}
 blob(m,P(.46f,2.08f,.47f),V(.052f)*s,1,.02f,OB,20,14);LT.push_back({P(.46f,2.08f,.47f),(OB==ORBV?V(.72f,.34f,1.f):OB==ORBA?V(1.f,.58f,.18f):V(.22f,.85f,1.f))*pw,.08f*s});}
int main(int c,char**v){int sc=atoi(v[1]),W=atoi(v[2]),H=atoi(v[3]),spp=atoi(v[4]);bool tb=sc==12,mk=sc==15,ma=sc==13,ga=sc==14;if(tb||mk)sc=5;if(ma)sc=8;if(ga)sc=11;R r(sc==1?7:sc+7);Mesh P;
 auto night=[&]{S.zen=V(.018f,.045f,.105f);S.hor=V(.10f,.19f,.29f);S.glow=V(.22f,.30f,.38f);S.gp=10;S.sunc=V(.95f,1.2f,1.55f)*1.5f;S.fogc=V(.055f,.105f,.155f);S.stars=1.6f;S.cloud=.45f;S.exp=1.5f;};
 auto dawn=[&]{S.zen=V(.22f,.34f,.55f);S.hor=V(.95f,.72f,.55f);S.glow=V(1.6f,.85f,.38f);S.gp=7;S.sunc=V(6.5f,3.9f,1.9f);S.fogc=V(.55f,.46f,.42f);S.cloud=.55f;S.exp=.8f;S.cloudb=.8f;S.sunr=.02f;};
 bool gr=true;float pier=0;
 switch(sc){
 case 0:case 1:night();S.land=0;S.water=true;S.sun=norm(V(sc?.03f:.17f,sc?.40f:.278f,1));S.moon=.052f;S.cam=V(0,0,2);S.at=V(sc?2:0,sc?10.f:10.8f,120);S.fov=sc?66:46;S.fog=.00028f;S.cloud=.36f;S.zen=V(.012f,.04f,.12f);S.hor=V(.075f,.18f,.32f);S.fogH=9;S.mt=.42f;S.trees=11000;S.clear=11;break;
 case 2:dawn();S.land=2;S.sun=norm(V(-.42f,.50f,1));S.cam=V(pathx(0),1.65f,0);S.at=V(pathx(26)-.5f,3.6f,26);S.fov=56;S.fog=.0085f;S.fogH=16;S.fogc=V(.20f,.25f,.17f);S.sunc=V(15,10.5f,5.6f);S.trees=4300;S.exp=1.7f;break;
 case 3:night();S.land=3;S.sun=norm(V(-.1f,.27f,1));S.moon=.085f;S.cam=V(0,0,0);S.at=V(0,62,130);S.fov=46;S.fog=.0085f;S.fogH=13;S.mt=.5f;S.trees=16000;S.clear=20;S.cloud=.6f;break;
 case 4:night();S.sun=norm(V(.6f,.55f,.5f));S.cam=V(-1.6f,1.5f,-1);S.at=V(.4f,2.7f,12);S.fov=50;S.fire=V(.6f,0,12.5f);S.fog=.012f;S.fogH=8;S.trees=5200;S.exp=1.35f;break;
 case 5:night();S.sun=norm(V(-.5f,.5f,.6f));S.cam=V(-.42f,1.13f,.55f);S.at=V(.02f,.93f,1.8f);S.fov=50;S.ap=.012f;S.foc=1.2f;S.fog=.01f;S.exp=1.15f;S.clear=5;S.trees=5200;break;
 case 6:dawn();S.land=0;S.water=true;S.sun=norm(V(-.22f,.10f,1));S.cam=V(1.2f,0,14);S.at=V(-2,6.5f,120);S.fov=50;S.fog=.0026f;S.fogH=6;S.mt=.26f;S.trees=11000;S.clear=14;S.glow=V(1.5f,.62f,.22f);S.hor=V(.80f,.50f,.40f);S.zen=V(.13f,.24f,.48f);S.cloud=.8f;S.fog=.0016f;S.exp=.72f;pier=1;break;
 case 7:night();S.sun=norm(V(.5f,.6f,.5f));S.cam=V(0,1.35f,1.6f);S.at=V(0,1.35f,8);S.fov=50;S.fire=V(0,.18f,6.6f);S.fs=1;S.fog=.012f;S.fogH=7;S.trees=5200;S.exp=.8f;break;
 case 8:night();S.sun=norm(V(-.7f,.6f,.1f));S.cam=V(-2.4f,1.5f,.2f);S.at=V(.6f,2.35f,11);S.fov=50;S.fog=.013f;S.fogH=7;S.trees=5200;S.exp=1.4f;break;
 case 9:night();S.sun=norm(V(.5f,.6f,.5f));S.cam=V(-1.5f,1.65f,.5f);S.at=V(.5f,1.9f,11);S.fov=54;S.fog=.012f;S.fogH=6;S.trees=5200;S.exp=1.2f;break;
 case 10:night();S.land=3;S.sun=norm(V(.6f,.42f,.5f));S.cam=V(0,0,0);S.at=V(-2,20,150);S.fov=40;S.fog=.006f;S.fogH=9;S.mt=.5f;S.trees=14000;S.clear=20;S.exp=3.6f;break;
 case 11:night();S.sun=norm(V(.5f,.5f,.6f));S.cam=V(-.8f,1.5f,-4);S.at=V(.3f,2.3f,10);S.fov=52;S.fog=.013f;S.fogH=5;S.trees=5200;S.clear=17;S.exp=1.5f;break;}
 if(mk){S.cam=V(-.04f,1.24f,.50f);S.at=V(0,1.02f,1.85f);S.fov=50;S.foc=1.32f;S.ap=.013f;S.exp=1.3f;}
 if(ma){S.cam=V(-1.6f,1.45f,1.6f);S.at=V(-.35f,1.75f,8);S.fov=46;S.exp=1.7f;}
 if(ga){S.cam=V(-.4f,2.05f,1.6f);S.at=V(.1f,1.55f,8);S.fov=54;S.fire=V(.1f,.12f,7.6f);S.fs=.62f;S.exp=1.35f;}
 if(tb){S.cam=V(-.05f,1.20f,.55f);S.at=V(0,1.005f,1.85f);S.fov=48;S.foc=1.30f;S.ap=.009f;S.exp=1.25f;}
 S.cam.y+=gy(S.cam.x,S.cam.z)+(sc==0?2.0f:sc==1?1.7f:sc==3?1.7f:sc==10?15.f:sc==6?2.1f:0);
 if(sc==3||sc==10||sc<2||sc==6)S.at.y+=0;
 vector<V>houses;
 if(sc==4){Mesh&m=P;V o=S.fire;o.y=gy(o.x,o.z);S.fire=o;const int N=192;auto Q=[&](int i,float t){float a=i*6.28318f/N;float ff=1+.055f*sinf(a*16)*(.3f+t)+.03f*sinf(a*5+1);float q=3.0f*powf(t,1.12f)*ff+.06f;return o+V(sinf(a)*q,4.9f*(1-t)-.05f,cosf(a)*q);};for(int i=0;i<N;i++){float a=(i+.5f)/N*360;float da=fabsf(a-184);for(int j=0;j<24;j++){float t=j/24.f;if(da<17*(t-.38f)/.62f)continue;m.quad(Q(i,t),Q(i+1,t),Q(i+1,t+1/24.f),Q(i,t+1/24.f),CLOTH);}}
  for(int i=0;i<8;i++){float a=i*.785f;cyl(m,o+V(sinf(a)*2.85f,0,cosf(a)*2.85f),o+V(-sinf(a)*.42f,5.45f,-cosf(a)*.42f),.05f,.03f,WOOD,8);}
  LT.push_back({o+V(0,1.5f,0),V(1,.52f,.2f)*34,.3f});LT.push_back({o+V(0,.7f,-1),V(1,.5f,.18f)*10,.15f});cyl(m,o+V(0,0,0),o+V(0,.62f,0),.62f,.62f,WOOD,24);for(int i=0;i<5;i++)box(m,o+V(-.35f+i*.17f,.65f,-.28f),V(.055f,.004f,.09f),.2f*i,PAGE);candle(m,o+V(.3f,.62f,.1f),.05f,.25f,.5f);
  for(int i=0;i<7;i++){float x=-1.7f+pathx(0)*0+(i%2?1.15f:-1.05f)+i*.2f,z=2.6f+i*1.05f;V q=V(x+.8f,gy(x+.8f,z),z);candle(m,q,.055f,.12f+.05f*(i%3),.35f);}}
 if(tb){Mesh&m=P;float y=.80f;for(int i=0;i<5;i++)box(m,V(0,y-.02f,1.42f+i*.172f),V(1.5f,.02f,.0845f),0,WOOD);box(m,V(0,y-.08f,1.35f),V(1.5f,.045f,.012f),0,WOOD);
  for(int i=0;i<13;i++)cyl(m,V(-3,.1f+i*.205f,3.0f),V(3,.1f+i*.205f,3.0f),.108f,.108f,WOOD,14);cyl(m,V(-2,1.55f,2.45f),V(2,1.55f,2.45f),.028f,.028f,BARK,12);
  int fl[]={LAV,SAGE,YEL,WR,SAGE,LAV,YEL,SAGE};for(int i=0;i<8;i++){float x=-.98f+i*.28f;V a=V(x,1.53f,2.45f);bundle(m,a,V(r.r(-.06,.06),-1,-.03f),r.r(.34,.42),fl[i],i%2?FERN:SAGE,r,42,.12f);}
  candleC(m,V(-.60f,y,2.02f),.034f,.20f,.5f,WR);candleC(m,V(-.42f,y,2.10f),.030f,.29f,.5f,WG);candleC(m,V(-.24f,y,2.05f),.032f,.16f,.45f,WAX);candleC(m,V(.30f,y,2.10f),.030f,.26f,.5f,WV);candleC(m,V(.48f,y,2.02f),.034f,.17f,.5f,WB);candleC(m,V(.66f,y,2.08f),.030f,.23f,.45f,WAX);
  lathe(m,V(0,y,1.80f),{{{.0f,.002f}},{{.075f,.0f}},{{.078f,.014f}},{{.052f,.03f}},{{.07f,.055f}},{{.098f,.15f}},{{.108f,.158f}},{{.098f,.160f}},{{.082f,.10f}},{{.0f,.075f}}},BRASS);cyl(m,V(.02f,y+.085f,1.80f),V(.135f,y+.245f,1.76f),.022f,.012f,BRASS,20);blob(m,V(.14f,y+.252f,1.758f),V(.02f),3,.02f,BRASS,20,12);
  for(int i=0;i<90;i++){float a=r.f()*6.28f,q=.08f*sqrtf(r.f());V c=V(cosf(a)*q,y+.125f+r.f()*.025f,1.80f+sinf(a)*q);V d=V(r.r(-1,1),r.r(.1,.8),r.r(-1,1))*.016f,e=V(r.r(-1,1),.2f,r.r(-1,1))*.007f;m.tri(c-e,c+e,c+d,i%3?SAGE:YEL);}
  bundle(m,V(-.13f,y+.028f,1.47f),V(-1,.05f,.42f),.36f,LAV,FERN,r,64,.13f);bundle(m,V(-.58f,y+.028f,1.66f),V(.75f,.05f,.40f),.30f,SAGE,FERN,r,40,.13f);bundle(m,V(.50f,y+.025f,1.50f),V(.55f,.06f,.62f),.30f,YEL,FERN,r,46,.13f);
  crystal(m,V(.27f,y-.005f,1.68f),.17f,9,AME,r);crystal(m,V(.43f,y-.004f,1.60f),.105f,6,QUA,r);crystal(m,V(.15f,y-.004f,1.53f),.065f,5,CIT,r);crystal(m,V(-.22f,y-.004f,1.86f),.10f,6,QUA,r);blob(m,V(.30f,y+.016f,1.50f),V(.028f,.018f,.022f),4,.1f,WG,24,14);blob(m,V(.02f,y+.014f,1.50f),V(.024f,.016f,.02f),6,.1f,WB,24,14);blob(m,V(.375f,y+.014f,1.475f),V(.022f,.015f,.018f),8,.1f,WR,24,14);}
 if(mk){Mesh&m=P;float y=.80f;for(int i=0;i<5;i++)box(m,V(0,y-.02f,1.42f+i*.172f),V(1.7f,.02f,.0845f),0,WOOD);box(m,V(0,y-.08f,1.35f),V(1.7f,.045f,.012f),0,WOOD);
  for(int i=0;i<128;i++)for(int j=0;j<6;j++){auto Q=[&](int i,int j){float x=-1.9f+i*3.8f/128,t=j/6.f;float sc2=.045f*fabsf(sinf(x*7.5f));return V(x,1.67f-t*(.235f+sc2),2.35f-.05f*t+.02f*sinf(x*23+t*2));};m.quad(Q(i,j),Q(i+1,j),Q(i+1,j+1),Q(i,j+1),CLOTH2);}
  cyl(m,V(-1.05f,0,2.36f),V(-1.05f,1.9f,2.36f),.035f,.035f,WOOD,12);cyl(m,V(1.05f,0,2.36f),V(1.05f,1.9f,2.36f),.035f,.035f,WOOD,12);
  for(int i=0;i<5;i++){V p=V(-.84f+i*.42f,1.40f-.03f*(i%2),2.22f);lantern(m,p,.36f,.42f);cyl(m,p+V(0,.06f,0),p+V(0,.4f,0),.003f,.003f,DARK,4);}
  for(int k=0;k<5;k++)for(int i=0;i<12;i++){float x=-6+i*1.1f;lantern(m,V(x+k*.4f,2.6f-.5f*sinf(3.14159f*i/11)+k*.25f,6.f+k*2.6f),.42f,.5f);LT.pop_back();}
  auto bot=[&](float x,float z,float h,float w,int k){lathe(m,V(x,y,z),{{{0,0}},{{w,0}},{{w*1.04f,.01f}},{{w,h*.58f}},{{w*.55f,h*.74f}},{{w*.3f,h*.8f}},{{w*.3f,h*.95f}},{{w*.4f,h*.96f}},{{w*.4f,h}},{{0,h}}},k,28);cyl(m,V(x,y+h,z),V(x,y+h*1.1f,z),w*.27f,w*.32f,YEL,14);box(m,V(x,y+h*.3f,z-w*1.0f),V(w*.6f,h*.13f,.002f),0,PAGE);};
  bot(-.74f,2.06f,.23f,.052f,WB);bot(-.60f,2.12f,.29f,.045f,WR);bot(-.47f,2.05f,.20f,.055f,WG);bot(-.34f,2.13f,.26f,.044f,WV);bot(-.21f,2.06f,.18f,.05f,CIT);
  candleC(m,V(0,y,2.08f),.036f,.22f,.42f,WR);candle(m,V(.13f,y,2.12f),.032f,.29f,.42f);candleC(m,V(.27f,y,2.07f),.036f,.17f,.42f,WV);
  int cw[]={WG,YEL,WB,WR,WV};for(int i=0;i<5;i++){float x=.44f+i*.088f;cyl(m,V(x,y,2.09f),V(x,y+.17f+.035f*(i%3),2.09f),.030f,.030f,cw[i],22);cyl(m,V(x,y+.16f+.035f*(i%3),2.09f),V(x,y+.2f+.035f*(i%3),2.09f),.002f,.002f,DARK,4);}
  box(m,V(.06f,y+.035f,1.78f),V(.20f,.035f,.12f),0,WOOD);box(m,V(.06f,y+.0705f,1.78f),V(.185f,.001f,.105f),0,RED);crystal(m,V(-.05f,y+.068f,1.80f),.14f,8,AME,r);crystal(m,V(.075f,y+.068f,1.77f),.11f,7,QUA,r);crystal(m,V(.18f,y+.068f,1.80f),.095f,6,CIT,r);
  bundle(m,V(-.30f,y+.028f,1.70f),V(-1,.05f,.35f),.34f,LAV,FERN,r,56,.13f);bundle(m,V(-.33f,y+.03f,1.83f),V(-1,.05f,.25f),.34f,SAGE,FERN,r,40,.13f);
  for(int i=0;i<7;i++){float a=-.62f+i*.2f;V c=V(.55f+sinf(a)*.15f,y+.006f+i*.003f,1.60f+cosf(a)*.15f);box(m,c,V(.045f,.0014f,.075f),a,GOLD);box(m,c+V(0,.0012f,0),V(.040f,.0011f,.070f),a,i%2?WV:CLB);blob(m,c+V(0,.0024f,0),V(.017f,.0012f,.017f),i,.0f,GOLD,16,8);}
  for(int i=0;i<9;i++){float a=i*2.4f,q=.03f*sqrtf(i+.3f);blob(m,V(-.02f+cosf(a)*q*1.3f,y+.013f,1.53f+sinf(a)*q),V(.021f,.012f,.017f),i,.12f,PAGE,20,12);}
  for(int i=0;i<3;i++){V c=V(-.52f+i*.115f,y+.045f,1.52f+.02f*(i%2));blob(m,c,V(.048f,.05f,.045f),i+4,.10f,i==1?CLR:i?CLG:CLB,30,18);cyl(m,c+V(0,.036f,0),c+V(0,.052f,0),.018f,.016f,GOLD,16);blob(m,c+V(0,.066f,0),V(.032f,.02f,.03f),i,.35f,i==1?CLR:i?CLG:CLB,24,12);}
  box(m,V(.77f,y+.03f,1.83f),V(.10f,.03f,.14f),.2f,RED);box(m,V(.775f,y+.087f,1.83f),V(.092f,.026f,.13f),-.1f,CLB);box(m,V(.77f,y+.115f,1.83f),V(.03f,.002f,.03f),.7f,GOLD);}
 if(sc==5&&!tb&&!mk){V o=V(.05f,0,1.9f);o.y=0;Mesh&m=P;float y=.78f;cyl(m,V(o.x,gy(o.x,o.z)-.2f,o.z),V(o.x,y,o.z),.78f,.66f,BARK,64);cyl(m,V(o.x,y-.01f,o.z),V(o.x,y+.004f,o.z),.63f,.63f,WOOD,64);y+=.005f;
  auto book=[&](float x,float yy,float z,float w,float h,float d,float a,int k){box(m,V(x,yy+h/2,z),V(w-.008f,h/2-.006f,d-.008f),a,PAGE);box(m,V(x,yy+.003f,z),V(w,.004f,d),a,k);box(m,V(x,yy+h-.003f,z),V(w,.004f,d),a,k);float C=cosf(a),Q=sinf(a);box(m,V(x-C*w,yy+h/2,z+Q*w),V(.006f,h/2,d),a,k);for(int i=-1;i<2;i++)box(m,V(x-C*(w+.002f),yy+h/2,z+Q*(w+.002f))+V(Q,0,C)*(i*d*.6f),V(.007f,h/2+.001f,.006f),a,GOLD);return yy+h;};
  float b=y;b=book(.2f,b,1.95f,.15f,.062f,.205f,1.9f,RED);b=book(.21f,b,1.94f,.14f,.045f,.19f,1.62f,BLUE);b=book(.19f,b,1.95f,.125f,.055f,.175f,2.05f,DARK);b=book(.2f,b,1.95f,.11f,.035f,.155f,1.75f,RED);candle(m,V(.2f,b,1.95f),.03f,.085f,.55f);
  for(int s=-1;s<2;s+=2)for(int l=0;l<9;l++)for(int i=0;i<14;i++){auto Q=[&](int i,float z){float t=i/14.f;float X=s*t*.165f;float Y=y+.012f+(.028f+l*.0016f)*sinf(min(1.f,t*2.4f+.12f)*1.57f)*(1-.35f*t);float a=-.28f;return V(-.2f+cosf(a)*X+sinf(a)*z,Y,1.62f-sinf(a)*X+cosf(a)*z);};m.quad(Q(i,-.115f),Q(i+1,-.115f),Q(i+1,.115f),Q(i,.115f),PAGE);}
  box(m,V(-.2f,y+.006f,1.62f),V(.175f,.004f,.122f),-.28f,RED);candle(m,V(-.36f,y,1.97f),.036f,.16f,.6f);candle(m,V(-.24f,y,2.12f),.03f,.09f,.45f);candle(m,V(.47f,y,1.78f),.034f,.055f,.45f);blob(m,V(.12f,y+.018f,1.52f),V(.035f,.022f,.028f),4,.2f,ROCK,24,14);
  for(int i=0;i<26;i++){float a=i*2.4f,q=11+i%5*2.f;V p={sinf(a)*q*.6f,1+1.8f*(i*37%10)/10.f,10+q*.6f+cosf(a)*3};lantern(m,p,.35f,.6f);LT.pop_back();}}
 if(pier>0){Mesh&m=P;for(int i=0;i<64;i++){float z=17+i*.21f;box(m,V(-1.1f+r.r(-.03,.03),.55f+r.r(-.012,.012),z),V(.95f,.028f,.092f),r.r(-.015,.015),WOOD);}for(int i=0;i<6;i++)for(int k=-1;k<2;k+=2){float z=18.5f+i*2.35f;cyl(m,V(-1.1f+k*.98f,-4,z),V(-1.1f+k*.98f,i%2?.98f:.62f,z),.085f,.08f,WOOD,14);}box(m,V(-1.9f,.45f,23.5f),V(.06f,.07f,6.8f),0,WOOD);box(m,V(-.3f,.45f,23.5f),V(.06f,.07f,6.8f),0,WOOD);}
 if(sc==7){Mesh&m=P;V o=S.fire;o.y=gy(o.x,o.z);S.fire=o+V(0,.12f,0);for(int i=0;i<13;i++){float a=i*.4833f+r.r(-.08,.08);blob(m,o+V(sinf(a)*.95f,.08f,cosf(a)*.95f),V(r.r(.17,.27),r.r(.13,.21),r.r(.16,.23)),i,.24f,ROCK);}for(int i=0;i<9;i++){float a=i*.698f;cyl(m,o+V(sinf(a)*.68f,.05f,cosf(a)*.68f),o+V(-sinf(a)*.05f,.62f,-cosf(a)*.05f),.065f,.05f,BARK,10);}
  LT.push_back({o+V(0,.75f,0),V(1,.42f,.11f)*36,.42f});LT.push_back({o+V(.1f,1.25f,-.1f),V(1,.42f,.11f)*16,.35f});for(int i=0;i<4;i++){float a=(i<2?-1:1)*(1.25f+(i%2)*.75f);V q=o+V(sinf(a)*2.7f,.24f,cosf(a)*2.7f);V d={cosf(a),0,-sinf(a)};q.y=gy(q.x,q.z)+.24f;cyl(m,q-d*.95f,q+d*.95f,.27f,.25f,BARK,28);}}
 if(sc==8){V o=V(1.5f,0,11.5f);o.y=gy(o.x,o.z)-.1f;if(ma)o=V(1.9f,gy(1.9f,13)-.1f,13);houses.push_back(o);hut(P,o,3.14159f-.42f,1,true,r);lantern(P,o+V(-.35f,1.95f,-2.75f),.9f,3.4f);for(int i=0;i<6;i++){float z=4.5f+i*.85f,x=-.9f+i*.22f+(i%2?.75f:-.75f);candle(P,V(x,gy(x,z),z),.05f,.16f,.4f);}}
 if(sc==9){Mesh&m=P;for(int i=0;i<6;i++){float sd=i%2?1:-1;float z=5.2f+(i/2)*4.2f,x=sd*(2.7f+.1f*(i/2));V o={x,gy(x,z),z};box(m,o+V(0,.86f,0),V(.55f,.04f,1.45f),0,WOOD);box(m,o+V(-sd*.52f,.43f,0),V(.03f,.43f,1.42f),0,WOOD);for(int a=-1;a<2;a+=2)for(int b=-1;b<2;b+=2)cyl(m,o+V(a*.6f,0,b*1.5f),o+V(a*.6f,a*sd<0?2.25f:2.75f,b*1.5f),.045f,.04f,WOOD,8);
   for(int k=0;k<24;k++)for(int j=0;j<10;j++){auto Q=[&](float u,float w){float t=w;return o+V(sd*(t*1.65f-.98f),2.12f+t*.72f-.16f*sinf(3.14159f*t)+.035f*sinf(u*37)*(1-t),-1.7f+3.4f*u);};m.quad(Q(k/24.f,j/10.f),Q((k+1)/24.f,j/10.f),Q((k+1)/24.f,(j+1)/10.f),Q(k/24.f,(j+1)/10.f),i/2%2?CLOTH2:CLOTH2);}
   for(int k=0;k<19;k++){float zz=-1.3f+k*.144f,xx=r.r(-.32,.32);V q=o+V(xx,.9f,zz);int t=hsh(i,k,3)%5;if(t==0)cyl(m,q,q+V(0,r.r(.1,.26),0),.04f,.04f,WAX,14);else if(t==1){int c=k%3==0?RED:k%3==1?BLUE:FERN;float h=r.r(.1,.17);cyl(m,q,q+V(0,h,0),.05f,.05f,c,16);cyl(m,q+V(0,h,0),q+V(0,h+.04f,0),.05f,.018f,c,16);cyl(m,q+V(0,h+.04f,0),q+V(0,h+.09f,0),.018f,.018f,c,12);cyl(m,q+V(0,h+.09f,0),q+V(0,h+.12f,0),.02f,.02f,WAX,12);}else if(t==2)box(m,q+V(0,.05f,0),V(.075f,.035f,.10f),r.f()*3,k%2?RED:DARK);else if(t==3){for(int j=0;j<7;j++){float a=r.f()*6.28f,l=r.r(.09,.24),b=r.r(.0,.45);V e=q+V(cosf(a)*l*b,l,sinf(a)*l*b),f=q+(e-q)*.75f;cyl(m,q,f,.022f,.024f,j%2?LEAF:PAGE,6);cyl(m,f,e,.024f,.001f,j%2?LEAF:PAGE,6);}}else for(int j=0;j<50;j++){float a=r.f()*6.28f,b=r.f()*.1f;V e=q+V(cosf(a)*b,r.r(.15,.3),sinf(a)*b);m.tri(q+V(-.005f,0,0),q+V(.005f,0,0),e,FERN);m.tri(e,e+V(.02f,.03f,0),e+V(-.02f,.04f,0),LEAF);}}
   lantern(m,o+V(-sd*.55f,1.78f,-.7f),1,3.2f);lantern(m,o+V(-sd*.45f,1.72f,.9f),.85f,2.4f);}
  for(int k=0;k<4;k++){float z=6+k*3.6f;for(int i=0;i<9;i++){float t=i/8.f,x=-3+6*t,y=3.55f-.75f*sinf(3.14159f*t);lantern(m,V(x,y,z),.42f,.5f);if(i%4)LT.pop_back();if(i)cyl(m,V(x-.75f,3.55f-.75f*sinf(3.14159f*(t-.125f))+.08f,z),V(x,y+.08f,z),.006f,.006f,DARK,3);}}}
 if(sc==10){for(int i=0;i<46&&houses.size()<20;i++){float z=r.r(78,205),x=-(18*sinf(z*.008f))/.9f+r.r(-34,34);bool ok=true;for(V h:houses)if(len(h-V(x,h.y,z))<13)ok=false;if(!ok)continue;V o={x,gy(x,z)-.3f,z};houses.push_back(o);hut(P,o,3.14159f+r.r(-.7,.7),r.r(1.15,1.6),false,r);}}
 if(sc==11){for(int i=0;i<11;i++){float a=i*.5712f+.2f;V o={sinf(a)*6.6f,0,10+cosf(a)*6.2f};if(o.z<6&&fabsf(o.x)<3)continue;o.y=gy(o.x,o.z);float h=r.r(1.5,2.5);blob(P,o+V(0,h*.82f,0),V(r.r(.5,.8),h,r.r(.32,.5)),i+3,.16f,ROCK,90,60,.55f);}V o={2.4f,gy(2.4f,9),9};blob(P,o+V(0,.25f,0),V(1.5f,.42f,.7f),21,.14f,ROCK,80,40,.6f);}
 if(sc<2){float x=sc?.55f:3.2f,z=15;mage(P,V(x,gy(x,z),z),.15f,sc?1.05f:1.05f,3.2f);}
 if(ma){mage(P,V(-1.95f,gy(-1.95f,6.7f),6.7f),2.85f,.97f,1.5f,CLG,ORB,true,true);mage(P,V(-.62f,gy(-.62f,6.2f),6.2f),3.05f,1.05f,1.6f,CLOAK,ORBV,true,true);mage(P,V(.75f,gy(.75f,6.8f),6.8f),3.3f,.96f,1.5f,CLR,ORBA,true,true);LT.push_back({V(-1.2f,2.6f,3.2f),V(.75f,.62f,.55f)*3.2f,.3f});}
 if(ga){V o=S.fire;o.y=gy(o.x,o.z);S.fire=o+V(0,.06f,0);int ck[]={CLOAK,CLR,CLG,CLB,CLR,CLOAK,CLG};float an[]={0,.95f,-.95f,1.75f,-1.75f,2.42f,-2.42f};for(int i=0;i<7;i++){float a=an[i];float x=o.x+sinf(a)*2.05f,z=o.z+cosf(a)*2.05f;mage(P,V(x,gy(x,z),z),a+3.14159f,.93f+.03f*(i%4),.35f,ck[i],i%2?ORBV:ORB,i==0||i==3||i==4,true);}for(int i=0;i<9;i++){float a=i*.698f;blob(P,o+V(sinf(a)*.6f,.05f,cosf(a)*.6f),V(.15f,.11f,.13f),i,.24f,ROCK,30,16);cyl(P,o+V(sinf(a)*.42f,.04f,cosf(a)*.42f),o+V(-sinf(a)*.04f,.4f,-cosf(a)*.04f),.042f,.034f,BARK,10);}LT.push_back({o+V(0,.55f,0),V(1,.42f,.11f)*19,.3f});LT.push_back({V(.4f,2.1f,11.5f),V(.30f,.75f,1.f)*24,.45f});}
 if(sc==11&&!ga){mage(P,V(-1.0f,gy(-1.f,4.6f),4.6f),.25f,1,2.4f);LT.push_back({V(.5f,2.1f,10),V(.30f,.75f,1.f)*46,.45f});}
 if(sc==7){mage(P,V(-1.0f,gy(-1.f,9),9),2.75f,1.02f,1.1f);mage(P,V(1.2f,gy(1.2f,9),9),3.4f,.98f,1.1f);}
 /* земля */
 {Mesh g;const int N=760;const float RR=sc==2||sc==4||sc==5||sc==7||sc==8||sc==9||sc==11?1500:3600;vector<V>q((N+1)*(N+1));auto w=[&](int i){float u=2.f*i/N-1;return copysignf(powf(fabsf(u),2.6f)*RR,u);};
 #pragma omp parallel for
  for(int j=0;j<=N;j++)for(int i=0;i<=N;i++){float x=w(i)+S.cam.x,z=w(j)+S.cam.z+20;q[j*(N+1)+i]=V(x,land(x,z),z);}for(int j=0;j<N;j++)for(int i=0;i<N;i++){int a=j*(N+1)+i;g.quad(q[a],q[a+N+1],q[a+N+2],q[a+1],GROUND);}g.done();M.push_back(move(g));I.push_back({0,V(0),1,0,1,0});}
 if(P.m.size()){P.done();M.push_back(move(P));I.push_back({1,V(0),1,0,1,.5f});}
 int t0=M.size();for(int i=0;i<4;i++)M.push_back(conifer(11+i,46,15,6));int t1=M.size();for(int i=0;i<3;i++)M.push_back(conifer(31+i,26,6,2));int f0=M.size();M.push_back(fern(3));M.push_back(fern(4));int g0=M.size();M.push_back(grass(1));M.push_back(grass(2));M.push_back(grass(3));int r0=M.size();for(int i=0;i<3;i++){Mesh m;blob(m,V(0),V(1,.7f,.85f),i+50,.3f,ROCK);m.done();M.push_back(move(m));}
 V fw=norm(S.at-S.cam);float yaw=atan2f(fw.x,fw.z);auto put=[&](int m,float x,float z,float k,float ti,float sink=0){float a=r.f()*6.28f;I.push_back({m,V(x,gy(x,z)-sink,z),cosf(a),sinf(a),k,ti});};
 float th=tanf(S.fov*.00873f)*max(1.f,(float)W/H);
 for(int i=0,n=0;i<S.trees*14&&n<S.trees;i++){bool wide=S.land==0||S.land==3;float md=wide?900:150;float d=md*powf(r.f(),wide?.62f:.6f);float a=yaw+(r.f()<.8f?r.r(-1,1)*(atanf(th)+.25f):r.r(-3.14,3.14));float x=S.cam.x+sinf(a)*d,z=S.cam.z+cosf(a)*d;float y=gy(x,z);if(S.water&&y<.7f)continue;if(y>250+60*r.f())continue;
  if(S.land==2){if(fabsf(x-pathx(z))<2.7f+r.f()*2)continue;}else if(S.land==1||S.land==0&&0){}
  if(S.land!=2&&!wide){float q=sqrtf(x*x+(z-9)*(z-9));if(q<S.clear+3*r.f())continue;}
  if(wide){float da=fabsf(atan2f(x-S.cam.x,z-S.cam.z)-yaw);if(d<S.clear)continue;if(d<70&&da<(sc==1?.36f:.46f)*(d<35?.70f:.82f)&&S.land==0)continue;if(S.land==3&&d<95&&da<.35f)continue;}
  bool ok=true;for(V h:houses)if(len(V(h.x-x,0,h.z-z))<(sc==10?10:7)||(sc==10&&fabsf(h.x-x)<8&&z<h.z&&z>h.z-34))ok=false;if(!ok)continue;if(sc==5&&d<5)continue;
  if(fbm(V(x*.03f,7,z*.03f),3)<(wide?.36f:.3f))continue;float s=(sc==10&&d<260?.72f:1.f)*r.r(.55,1.25)*(r.f()<.14f?.45f:1);put(d>75?t1+i%3:t0+i%4,x,z,s,r.f(),.15f);n++;}
 if(sc<2){float q[8][4]={{-9.5f,13,1.05f,1},{-13,19,1.25f,2},{-15,11,.9f,0},{10.5f,15,1.1f,3},{14.5f,21,1.3f,0},{17,14,1,1},{-6.8f,17.5f,.42f,2},{7.6f,17.8f,.36f,1}};for(auto&t:q){float x=t[0]*(sc?.52f:1);put(t0+int(t[3]),x,t[1],t[2],.3f,.3f);}}
 if(gr){int ng=S.land==3?2500:7000,nf=sc==10?0:S.land==3?120:sc==5?200:620;for(int i=0;i<ng;i++){float d=.7f+(sc==11?26:19)*powf(r.f(),.65f),a=yaw+r.r(-1,1)*(atanf(th)+.2f);float x=S.cam.x+sinf(a)*d,z=S.cam.z+cosf(a)*d;if(S.water&&gy(x,z)<.12f)continue;if(S.land==2&&fabsf(x-pathx(z))<.9f+r.f())continue;if(S.fs>0&&len(V(x-S.fire.x,0,z-S.fire.z))<(ga?2.5f:1.5f))continue;if((sc==7&&len(V(x-S.fire.x,0,z-S.fire.z))<3.4f&&r.f()<.85f)||sc==4&&len(V(x-S.fire.x,0,z-S.fire.z))<3.1f)continue;if(sc==9&&fabsf(x)<1.6f&&r.f()<.93f)continue;if(sc==5&&z<4)continue;if(fbm(V(x*.4f,3,z*.4f),3)<.36f)continue;put(g0+i%3,x,z,r.r(.7,1.5),r.f());}
  for(int i=0,n=0;i<nf*8&&n<nf;i++){float d=(S.land==0?1.7f:2.2f)+22*powf(r.f(),.7f),a=yaw+r.r(-1,1)*(atanf(th)+.2f);float x=S.cam.x+sinf(a)*d,z=S.cam.z+cosf(a)*d;if(S.water&&gy(x,z)<.3f)continue;if(S.land==2&&fabsf(x-pathx(z))<1.5f)continue;float q=sqrtf(x*x+(z-9)*(z-9));if(S.land==1&&q<(sc==7?6.4f:sc==9?6.5f:4.6f)&&!(sc==8&&d<5&&fabsf(x+1)>1.7f))continue;if(sc==11&&q<8.5f&&d>4)continue;if(sc==5&&d<4)continue;if(d<3.2f&&fabsf(atan2f(x-S.cam.x,z-S.cam.z)-yaw)<.22f)continue;if(sc==9&&fabsf(x)<4)continue;if((sc==7||ga||ma)&&z<11&&fabsf(x)<3.6f)continue;if((sc==4||sc==8)&&z<9&&fabsf(x+.3f)<2.1f)continue;if(sc==6&&fabsf(x+1.1f)<1.5f)continue;put(f0+i%2,x,z,r.r(.55,1.15),r.f(),.03f);n++;}
  for(int i=0;i<70;i++){float d=3+30*r.f(),a=yaw+r.r(-1,1)*(atanf(th)+.2f);float x=S.cam.x+sinf(a)*d,z=S.cam.z+cosf(a)*d;if(S.land==2&&fabsf(x-pathx(z))<1.4f)continue;if(S.land==1&&(x*x+(z-9)*(z-9))<25)continue;if((sc==7||sc==4||ma||ga)&&z<12&&fabsf(x)<3.4f)continue;if(sc==5&&d<6)continue;put(r0+i%3,x,z,r.f()<.2f?r.r(.4,.9):r.r(.08,.3),.5f,.04f);}}
 {vector<Box>B(I.size());for(size_t i=0;i<I.size();i++){const Box&b=M[I[i].m].bx;for(int k=0;k<8;k++){V q=V(k&1?b.b.x:b.a.x,k&2?b.b.y:b.a.y,k&4?b.b.z:b.a.z)*I[i].k;B[i].g(I[i].p+V(I[i].c*q.x+I[i].s*q.z,q.y,-I[i].s*q.x+I[i].c*q.z));}}TB.build(B,1);for(int i:TB.id)TI.push_back(I[i]);}
 V ri=norm(cross(V(0,1,0),fw)),up=cross(fw,ri);float ty=tanf(S.fov*.00873f)*(W>H?(float)H/W*1.0f*(16.f/9)/(1.7778f)*1.7778f/1.0f:1);if(W>H)ty=tanf(S.fov*.00873f);float asp=(float)W/H;if(W>H){ty=tanf(S.fov*.00873f)/1.35f;}
 vector<float>out(W*H*4);
 #pragma omp parallel for schedule(dynamic,2)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){R g(y*W+x+77);V s;float de=0;for(int k=0;k<spp;k++){float u=(2*(x+g.f())/W-1)*ty*asp,w=(1-2*(y+g.f())/H)*ty;V d=norm(fw+ri*u+up*w),o=S.cam;if(S.ap>0){V f=o+d*(S.foc/dot(d,fw));float a=6.283f*g.f(),q=S.ap*sqrtf(g.f());o=o+ri*(q*cosf(a))+up*(q*sinf(a));d=norm(f-o);}float t=0;V L=Li(o,d,g,&t);float mx=max(L.x,max(L.y,L.z));if(!(mx<1e6f))continue;if(mx>9)L=L*(9/mx);s=s+L;de+=1/(1+t);}float q=S.exp/spp;float*p=&out[(y*W+x)*4];p[0]=s.x*q;p[1]=s.y*q;p[2]=s.z*q;p[3]=de/spp;}
 FILE*f=fopen(v[5],"wb");fwrite(out.data(),4,out.size(),f);fclose(f);fprintf(stderr,"scene %d ok, %zu instances, %zu lights\n",sc,I.size(),LT.size());}
