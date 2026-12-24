// Noninteractive, off-screen review camera. Uses Linux Mesa EGL, OpenGL 2.1
// compatibility profile and the same geometry format as the print renderer.
#define SNAZ_RIDE
#include "preview.cpp"
#include <map>
#include <tuple>
#include <array>
#include <iostream>

extern "C" {
using Handle=void*;
Handle eglGetPlatformDisplay(unsigned,void*,const intptr_t*);
int eglInitialize(Handle,int*,int*);
int eglBindAPI(unsigned);
int eglChooseConfig(Handle,const int*,Handle*,int,int*);
Handle eglCreateContext(Handle,Handle,Handle,const int*);
Handle eglCreatePbufferSurface(Handle,Handle,const int*);
int eglMakeCurrent(Handle,Handle,Handle,Handle);
void glViewport(int,int,int,int);
void glClearColor(float,float,float,float);
void glClear(unsigned);
void glEnable(unsigned);
void glDisable(unsigned);
void glEnableClientState(unsigned);
void glVertexPointer(int,unsigned,int,const void*);
void glColorPointer(int,unsigned,int,const void*);
void glDrawArrays(unsigned,int,int);
void glMatrixMode(unsigned);
void glLoadIdentity();
void glLoadMatrixf(const float*);
void glFrustum(double,double,double,double,double,double);
void glReadPixels(int,int,int,int,unsigned,unsigned,void*);
void glFogf(unsigned,float);
void glFogfv(unsigned,const float*);
void glFogi(unsigned,int);
}
void setup(int w,int h){
    auto display=eglGetPlatformDisplay(0x31DD,nullptr,nullptr);
    if(!eglInitialize(display,nullptr,nullptr)||!eglBindAPI(0x30A2))throw runtime_error("EGL display");
    const int attr[]={0x3033,1,0x3040,8,0x3024,8,0x3023,8,0x3022,8,0x3025,24,0x3038};
    void* config=nullptr; int matches=0;
    if(!eglChooseConfig(display,attr,&config,1,&matches)||!matches)throw runtime_error("EGL config");
    auto ctx=eglCreateContext(display,config,nullptr,nullptr);
    const int dims[]={0x3057,w,0x3056,h,0x3038};
    auto surf=eglCreatePbufferSurface(display,config,dims);
    if(!eglMakeCurrent(display,surf,surf,ctx))throw runtime_error("EGL context");
    glViewport(0,0,w,h);
    glClearColor(.135,.136,.28,1);
    glMatrixMode(0x1701);glLoadIdentity();
    double sx=.035*tan(42*Pi/180),sy=sx*h/w;
    // Positive vertical projection writes top scanlines first to rawvideo.
    glFrustum(-sx,sx,sy,-sy,.035,600);
    glMatrixMode(0x1700);
    glEnable(0x0B71);
    glEnableClientState(0x8074);glEnableClientState(0x8076);
    float fog[]={.16f,.17f,.34f,1};
    glEnable(0x0B60);glFogi(0x0B65,0x0800);glFogfv(0x0B66,fog);glFogf(0x0B62,.007f);
}
struct Vertex{V p,c;};
struct Frame {V eye,f,r,u;float distance,speed;};
struct Batch{
    vector<Vertex> vs;Bounds bb;
    V mid,rad;
    void point(V p,V c){bb.add(p);vs.push_back({p,c});}
    bool outside(V n,V d){return dot(n,d)+dot(absolute(n),rad)<0;}
    void draw(Frame t){
        V d=mid-t.eye;
        if(outside(t.f,d)||outside(t.f*.91f+t.r,d)||outside(t.f*.91f-t.r,d)||
           outside(t.f*.517f+t.u,d)||outside(t.f*.517f-t.u,d))return;
        glVertexPointer(3,0x1406,sizeof(Vertex),&vs[0].p);
        glColorPointer(3,0x1406,sizeof(Vertex),&vs[0].c);
        glDrawArrays(7,0,int(vs.size()));
    }
};
using Batches=map<tuple<int,int,int>,Batch>;
void bake(const Scene& scene,Batches& batches){
    const V moon=unit({-.55f,.79f,-.41f}),sun=unit({.22f,.47f,1});
    for(auto& box:scene.boxes){
        auto& batch=batches[{int(floor(box.center.x/8)),int(floor(box.center.y/12)),int(floor(box.center.z/8))}];
        auto paint=[&](V p,V n){
            V shade={.29f,.26f,.44f};
            if(box.lit)shade={4.4f,4.4f,4.4f};
            else{
                shade=shade*(.69f+.22f*n.y+.15f*n.z-.12f*n.x);
                const V start=p+n*.012f;
                if(dot(n,moon)>0 && scene.trace({start,moon},35,true).id<0)shade=shade+V{.21,.29,.56}*dot(n,moon);
                if(dot(n,sun)>0 && scene.trace({start,sun},8,true).id<0)shade=shade+V{.46,.33,.26}*dot(n,sun);
                if(scene.trace({start,n},.4,true).id>=0)shade=shade*.68f;
                for(auto& light:scene.lights){
                    const V d=light.position-p;
                    float r2=dot(d,d),q=1-r2/(light.radius*light.radius);
                    if(q>0 && dot(n,d)>0)shade=shade+light.color*(q*q*3*dot(n,unit(d))/(1+.29f*r2));
                }
            }
            V c=box.color*shade;
            auto tone=[](float q){return sat(sqrtf(q)*1.18f);};
            return V{tone(c.x),tone(c.y),tone(c.z)};
        };
        auto A=box.axis;
        if(box.shape==1 && box.half.x>.45f) {
            auto point=[&](int i,int j){
                float a=Pi*i/12,b=Pi*(j/12.f-.5f);
                const float x=cos(a)*cos(b),y=sin(b),z=sin(a)*cos(b);
                V n=unit(A[0]*(x/box.half.x)+A[1]*(y/box.half.y)+A[2]*(z/box.half.z));
                V p=box.center+A[0]*(x*box.half.x)+A[1]*(y*box.half.y)+A[2]*(z*box.half.z);
                batch.point(p,paint(p,n));
            };
            for(int j=0;j<12;j++)for(int i=0;i<24;i++){
                point(i,j);point(i+1,j);point(i+1,j+1);point(i,j+1);
            }
        }else if(box.shape==2 && box.center.x>155) {
            auto radial=[&](int k){float t=k*Pi/4;return A[1]*sin(t)+A[2]*cos(t);};
            V dx=A[0]*box.half.x;
            for(int j=0;j<8;j++){
                V a=radial(j),b=radial(j+1),p=box.center+a*box.half.y,q=box.center+b*box.half.y;
                V s=paint(p,a),t=paint(q,b);
                batch.point(p+dx,s);batch.point(p-dx,s);batch.point(q-dx,t);batch.point(q+dx,t);
            }
        }else for(int k=0;k<3;k++)for(int s:{-1,1}){
            int i=(k+1)%3,j=(k+2)%3;
            V n=A[k]*float(s);
            V face=box.center+n*box.half[k],dx=A[i]*box.half[i],dy=A[j]*box.half[j];
            V c=paint(face,n);
            for(V q:{face-dx-dy,face+dx-dy,face+dx+dy,face-dx+dy})batch.point(q,c);
        }
    }
    for(auto& el:batches){auto& b=el.second;b.mid=(b.bb.lo+b.bb.hi)*.5f;b.rad=(b.bb.hi-b.bb.lo)*.5f;}
}
int main(int argc,char** argv){
    if(argc<2)return 2;
    ifstream input(argv[1]);
    int w,h,parts,lights,n;
    input>>w>>h>>parts>>lights>>n;
    if(!input || w<16||h<16||w>4096||h>4096||parts<1||parts>100000||lights<0||lights>2000||n<1||n>30000)return 2;
    Scene scene;
    scene.boxes.resize(parts);scene.lights.resize(lights);
    for(auto& b:scene.boxes)b.read(input);
    for(auto& l:scene.lights){int c;input>>l.position>>l.radius>>c;l.color=linear(c);}
    vector<Frame> frames(n);
    for(auto& f:frames)input>>f.eye>>f.f>>f.r>>f.u>>f.distance>>f.speed;
    if(!input)return 3;
    scene.build(0,parts);
    Batches batches;
    bake(scene,batches);
    setup(w,h);
    vector<unsigned char> rgb(w*h*3);
    int start=argc>2?atoi(argv[2]):0, stop=argc>3?atoi(argv[3]):n;
    int sw=w/4,sh=h/4;
    Image glow(sw*sh),temp=glow;
    for(int i=start;i<min(n,stop);i++){
        Frame t=frames.at(i);
        const V f=t.f*(-1),r=t.r,u=t.u;
        const float view[]={r.x,u.x,f.x,0,r.y,u.y,f.y,0,r.z,u.z,f.z,0,-dot(r,t.eye),-dot(u,t.eye),-dot(f,t.eye),1};
        glClear(0x4100);
        glLoadMatrixf(view);
        for(auto& el:batches)if(el.second.mid.y<48)el.second.draw(t);
        glDisable(0x0B60);
        for(auto& el:batches)if(el.second.mid.y>=48)el.second.draw(t);
        glEnable(0x0B60);
        glReadPixels(0,0,w,h,0x1907,0x1401,rgb.data());
        fill(glow.begin(),glow.end(),V{});
        for(int y=0;y<4*sh;y++)for(int x=0;x<4*sw;x++){
            auto p=&rgb[3*(x+y*w)];
            if(p[0]+p[1]+p[2]>570){
                V c=V{float(p[0]),float(p[1]),float(p[2])}*(1.f/16);
                auto& v=glow[x/4+sw*(y/4)];v=v+c;
            }
        }
        for(int j=0;j<2;j++){blur(glow,temp,sw,sh,3,false);blur(temp,glow,sw,sh,3,true);}
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            float u=2.f*x/w-1,v=2.f*y/h-1;
            const float fall=1-.16f*(u*u+v*v);
            auto p=&rgb[3*(x+y*w)];
            V g=glow[min(sw-1,x/4)+sw*min(sh-1,y/4)];
            for(int k=0;k<3;k++)p[k]=uint8_t(min(255.f,(p[k]+.58f*g[k])*fall));
        }
        if(i%240==0)cerr<<i<<" / "<<n<<" frames\n";
        fwrite(rgb.data(),1,rgb.size(),stdout);
    }
}
