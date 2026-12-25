// Proof renderer behind tools/look.mjs. Reads one packed scene, writes raw RGB.
// A visibility buffer with 2x2 supersampling and one shadowed moon. The
// surface is the "Toy diorama" graph of tools/prepare.py carried over line by
// line, so keep the two together when the material changes.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>

struct V { float x=0,y=0,z=0; };
static V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V operator*(V a,float s){return {a.x*s,a.y*s,a.z*s};}
static V operator*(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V unit(V a){float d=std::sqrt(dot(a,a));return d>1e-12f?a*(1/d):V{0,1,0};}
static float clamp01(float x){return x<0?0:x>1?1:x;}
static float smooth(float a,float b,float x){x=clamp01((x-a)/(b-a));return x*x*(3-2*x);}
static V mix(V a,V b,float t){return a+(b-a)*t;}

// Flow is the fur direction, cm the surface coordinates M_Snaz derives from it.
struct Mesh { std::vector<V> pos,nrm,flow; std::vector<float> cm; std::vector<uint8_t> rgba,attr; std::vector<uint32_t> idx; };
// Rectangle in output pixels, mesh range, camera around a target, metres.
struct View { int x,y,w,h,first,count,spin; V at; float azimuth,pitch,scale,distance; };

constexpr int SS=2, Shadow=1536, Under=320, Band=16;
constexpr float Pi=3.14159265f;

template<class F> static void rows(int n,F f)
{
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for(int t=0;t<4;++t) pool.emplace_back([&]{for(int i;(i=next.fetch_add(Band))<n;) f(i,std::min(n,i+Band));});
    for(auto& t:pool) t.join();
}

// Orthographic depth from a direction. Used by the moon and, straight up
// from the snow, by the soft contact under paws and shoes.
struct Depth
{
    V right,up,dir,at; float half=1; int n=0; std::vector<float> z;
    void init(int size,V c,float radius,V toward)
    {
        n=size; at=c; half=radius; dir=toward;
        right=unit(cross(std::fabs(dir.y)>.99f?V{0,0,1}:V{0,1,0},dir)); up=cross(dir,right);
        z.assign(size_t(n)*n,-1e9f);
    }
    V project(V p) const
    {
        p=p-at;
        return {(dot(p,right)/half*.5f+.5f)*n,(dot(p,up)/half*.5f+.5f)*n,dot(p,dir)};
    }
    void add(V a,V b,V c)
    {
        a=project(a); b=project(b); c=project(c);
        const float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
        if(std::fabs(area)<1e-9f) return;
        const int x0=std::max(0,int(std::min({a.x,b.x,c.x})-.5f)),x1=std::min(n-1,int(std::max({a.x,b.x,c.x})+.5f));
        const int y0=std::max(0,int(std::min({a.y,b.y,c.y})-.5f)),y1=std::min(n-1,int(std::max({a.y,b.y,c.y})+.5f));
        for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x)
        {
            const float px=x+.5f,py=y+.5f;
            const float u=((c.x-b.x)*(py-b.y)-(c.y-b.y)*(px-b.x))/area;
            const float v=((a.x-c.x)*(py-c.y)-(a.y-c.y)*(px-c.x))/area,w=1-u-v;
            if(u<-1e-4f || v<-1e-4f || w<-1e-4f) continue;
            float& d=z[size_t(y)*n+x];
            d=std::max(d,u*a.z+v*b.z+w*c.z);
        }
    }
    float lit(V p,float bias,float spread) const
    {
        const V q=project(p); float open=0;
        for(int j=-2;j<=2;++j) for(int i=-2;i<=2;++i)
        {
            const int x=int(q.x+i*spread),y=int(q.y+j*spread);
            open+=x<0||y<0||x>=n||y>=n||z[size_t(y)*n+x]<=q.z+bias;
        }
        return open/25;
    }
};

// Broad tone, felt grain and fur strands, like T_SnazNoise.
struct Noise
{
    static constexpr int N=256;
    std::vector<float> plane[3];
    Noise()
    {
        uint32_t seed=1225;
        auto random=[&]{seed=seed*1664525u+1013904223u; return (seed>>8)/16777216.f;};
        const int across[3][3]={{5,11,23},{64,128,0},{7,14,24}},down[3][3]={{5,11,23},{64,128,0},{40,80,128}};
        const float weight[3][3]={{.55f,.3f,.15f},{.45f,.55f,0},{.45f,.35f,.2f}};
        for(int c=0;c<3;++c)
        {
            plane[c].assign(N*N,0);
            for(int l=0;l<3;++l) if(across[c][l])
            {
                const int w=across[c][l],h=down[c][l];
                std::vector<float> grid(size_t(w)*h);
                for(float& g:grid) g=random();
                for(int y=0;y<N;++y) for(int x=0;x<N;++x)
                {
                    const float u=x*float(w)/N,v=y*float(h)/N+(c==2?h*.018f*std::sin(x*2*3.14159265f/N*2):0)+h;
                    const int i=int(u),j=int(v); float fx=u-i,fy=v-j;
                    fx=fx*fx*(3-2*fx); fy=fy*fy*(3-2*fy);
                    auto at=[&](int p,int q){return grid[size_t(q%h)*w+p%w];};
                    plane[c][y*N+x]+=weight[c][l]*((at(i,j)*(1-fx)+at(i+1,j)*fx)*(1-fy)+(at(i,j+1)*(1-fx)+at(i+1,j+1)*fx)*fy);
                }
            }
            float mean=0,spread=0;
            for(float p:plane[c]) mean+=p/(N*N);
            for(float p:plane[c]) spread+=(p-mean)*(p-mean)/(N*N);
            for(float& p:plane[c]) p=clamp01(.5f+.188f*(p-mean)/std::sqrt(spread));
        }
    }
    V sample(float u,float v) const
    {
        u=(u-std::floor(u))*N; v=(v-std::floor(v))*N;
        const int i=int(u),j=int(v); const float fx=u-i,fy=v-j; float r[3];
        for(int c=0;c<3;++c)
        {
            auto at=[&](int p,int q){return plane[c][(q&(N-1))*N+(p&(N-1))];};
            r[c]=(at(i,j)*(1-fx)+at(i+1,j)*fx)*(1-fy)+(at(i,j+1)*(1-fx)+at(i+1,j+1)*fx)*fy;
        }
        return {r[0],r[1],r[2]};
    }
};
static const Noise noise;
static float fract(float x){return x-std::floor(x);}

struct Lights { V key,rim,lamp; };
struct Surface { V paint,flow; float u,v,open,shadow,pixel; const uint8_t* attr; };

// Everything here is in Unreal axes: X away from the audience, Z up. Keep this
// in step with TOY in tools/prepare.py. Only marks that need a place in the city
// are left out: box edges, window falloff, glints and the darker street level.
static V shade(V n,V view,const Surface& s,const Lights& l,float fill=1.3f)
{
    const float power=s.attr[0]/255.f*4,fuzz=s.attr[2]/255.f; const int id=s.attr[3];
    float rough=s.attr[1]>1?s.attr[1]/255.f:.8f,spec=.16f,tu=0,tv=0;
    const float lamp=std::max(power-.16f,0.f),open=s.open;
    V t=s.flow-n*dot(n,s.flow);
    if(dot(t,t)<.05f) t=std::fabs(n.z)<.9f?cross({0,0,1},n):V{1,0,0};
    t=unit(t); const V b=cross(n,t);
    V base=s.paint*s.paint;
    const float gold=clamp01((std::min(base.x,base.y)-base.z)*3.5f);
    const float foot=1.5f*s.pixel/std::max(.25f,dot(n,view)),fine=clamp01(1.9f-foot);
    const V near=noise.sample(s.u/64,s.v/64);
    base=base*(.95f+.10f*near.x);
    const float g=near.y-.5f,strand=near.z-.5f;
    base=base*(1+g*(.05f+.2f*fuzz)*fine);
    tu+=g*.3f*fuzz*fine; tv+=(near.x-.5f)*.3f*fuzz*fine;
    float shine=0,metal=0;
    if(id==1) { base=base*(1+strand*.75f*fine); tu-=.1f*fine; tv+=strand*1.2f*fine; rough=.86f; }
    else if(id==2)
    {
        const float su=s.u/1.5f,sv=s.v/2,side=fract(sv)-.5f,x=fract(su-std::fabs(side)*1.1f)-.5f;
        const float leg=std::fabs(x)*2,gap=smooth(0,.16f,std::fabs(side))*smooth(.5f,.36f,std::fabs(side));
        base=base*(1+(.55f+.57f*gap*smooth(1,.35f,leg)-1)*fine);
        tu+=x*.9f*fine; tv+=(side<0?-1:1)*(std::fabs(side)-.25f)*1.8f*fine; rough=.9f;
    }
    else if(id==3) { base=base*(1+((std::fabs(fract((s.u+s.v)/.9f)-.5f)*2-.5f)*.34f+g*.5f)*fine); rough=.88f; }
    else if(id==4) { tu+=g*.32f*fine; tv+=strand*.2f*fine; rough=.4f+.16f*near.x; spec=.45f; }
    else if(id==5) { metal=1; rough=.3f; spec=.6f; }
    else if(id==6) { shine=1; rough=.16f; spec=.5f; }
    n=unit(n+t*tu+b*tv);
    base=base*mix({.56f,.38f,.50f},{1,1,1},open);
    const float facing=clamp01(dot(n,view));
    const float snow=lamp>0?0:clamp01((std::min({s.paint.x,s.paint.y,s.paint.z})-.77f)*9)*clamp01(n.z*3-1.6f)*
        clamp01((s.paint.z-s.paint.x+.01f)*40);
    const float warm=clamp01((base.x-base.z)*1.8f)*(1-metal),lit=dot(n,l.key);
    V ambient=mix({.235f,.125f,.145f},{.085f,.150f,.320f},smooth(0,1,n.z*.5f+.5f));
    const float violet=dot(n,l.rim)*.5f+.5f;
    ambient=(ambient+V{.17f,.105f,.26f}*(violet*violet))*V{1+.24f*warm,1+.05f*warm,1-.08f*warm}*fill;
    const float wrap=clamp01((lit+.5f)/1.5f)-clamp01(lit);
    ambient=ambient+mix({.13f,.15f,.30f},{.62f,.20f,.13f},std::max(warm,fuzz*.5f))*wrap+V{.01f,.035f,.10f}*snow;
    V light=base*ambient*(.42f+.58f*open);
    light=light+(base*1.2f+V{.025f,.025f,.025f})*(ambient*1.7f+V{.35f,.38f,.5f}*clamp01(lit))*(std::pow(1-facing,2.6f)*fuzz*open);
    if(metal+shine>.5f)
    {
        const V r=n*(2*dot(n,view))-view,across=unit(cross(view,{0,0,1})),window=unit(view+V{0,0,.75f}+across*.4f);
        const float hit=clamp01(dot(r,window));
        const V sky=mix({.30f,.12f,.16f},{.42f,.50f,.85f},clamp01(r.z*.5f+.5f))+V{1.5f,1.3f,1.1f}*std::pow(hit,9.f);
        light=light+base*sky*(metal*1.3f)+(V{1.5f,1.45f,1.4f}*smooth(.955f,.985f,hit)+V{.10f,.12f,.2f}*std::pow(1-facing,3.f))*shine;
        base=base*(1-.4f*metal);
    }
    const float bulb=.22f*facing;
    light=light+mix(base,{std::sqrt(base.x),std::sqrt(base.y),std::sqrt(base.z)},bulb)*mix({1,1,1},{1.08f,.66f,.29f},gold)*(lamp*(.55f+.55f*facing));
    // What the renderer adds: the shadowed moon and one street lamp nearby.
    const float r2=rough*rough*rough*rough;
    for(int i=0;i<2;++i)
    {
        const V d=i?l.lamp:l.key,h=unit(d+view),color=i?V{2.1f,1.28f,.58f}:V{.90f,1.17f,1.75f};
        const float nl=clamp01(dot(n,d))*(i?1:s.shadow),nh=clamp01(dot(n,h)),q=nh*nh*(r2-1)+1;
        const float shiny=std::min(12.f,r2/(Pi*q*q))*.25f*.08f*spec*(1+4*std::pow(1-clamp01(dot(h,view)),5.f));
        light=light+(base*(1/Pi)+V{shiny,shiny,shiny})*color*nl;
    }
    return light;
}

// Unreal's filmic curve with the slope and toe that SnazLook.cpp asks for.
static float curve(float x)
{
    constexpr float Slope=.84f,Toe=.5f,Shoulder=.26f,White=.04f,Low=1-Toe,High=1+White-Shoulder,Grey=-.744727f;
    static const float bt=.18f/Low-1, toe=Grey-.5f*std::log((1+bt)/(1-bt))*(Low/Slope);
    static const float straight=(1-Toe)/Slope-toe, shoulder=Shoulder/Slope-straight;
    const float v=std::log10(std::max(1e-6f,x)),line=Slope*(v+straight);
    const float a=v<toe?2*Low/(1+std::exp(-2*Slope/Low*(v-toe))):line;
    const float b=v>shoulder?1+White-2*High/(1+std::exp(2*Slope/High*(v-shoulder))):line;
    float t=clamp01((v-toe)/(shoulder-toe));
    if(shoulder<toe) t=1-t;
    return a+(b-a)*t*t*(3-2*t);
}
static V film(V c)
{
    // Fixed exposure at EV100 0, and the small desaturation of the ACES path.
    auto grey=[](V v){return v.x*.2722f+v.y*.6741f+v.z*.0537f;};
    c=c*.83f+V{.006f,.003f,.018f};
    float g=grey(c); c=mix({g,g,g},c,.96f);
    c={curve(c.x),curve(c.y),curve(c.z)};
    g=grey(c); c=mix({g,g,g},c,.93f);
    return {clamp01(c.x),clamp01(c.y),clamp01(c.z)};
}

// Unreal keeps X into the scene, Y right and Z up. Authoring faces +Z.
static V unreal(V a){return {-a.z,a.x,a.y};}
static V author(V a){return {a.y,a.z,-a.x};}

static void render(const std::vector<Mesh>& meshes,const View& view,std::vector<uint8_t>& out,int width)
{
    const int W=view.w*SS,H=view.h*SS;
    const float ca=std::cos(view.azimuth),sa=std::sin(view.azimuth),cp=std::cos(view.pitch),sp=std::sin(view.pitch);
    const V back{sa*cp,sp,ca*cp},right{ca,0,-sa},up=cross(back,right);
    const float scale=view.scale*SS, D=view.distance;
    const V eye=view.at+back*(D>0?D:60);
    Lights l;
    {
        // Turntable views turn the character under the lights. The game view
        // keeps the moon at (-51,36) in the world.
        const float turn=view.spin?view.azimuth:0,c=std::cos(turn),s=std::sin(turn);
        auto spin=[&](V d){return unit(V{d.x*c+d.y*s,d.y*c-d.x*s,d.z});};
        l.key=spin({-.509f,-.370f,.777f}); l.rim=spin({.799f,.443f,.407f}); l.lamp=spin({-.62f,.70f,.34f});
    }
    const V moonward=author(l.key);
    struct Tri { int mesh; uint32_t i[3]; };
    std::vector<Tri> tris; std::vector<V> screen;
    V lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
    for(int m=view.first;m<view.first+view.count;++m) for(const V& p:meshes[m].pos)
    {
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    const V mid=(lo+hi)*.5f; const float radius=std::max(.05f,std::sqrt(dot(hi-lo,hi-lo))*.5f);
    Depth moon,floor;
    moon.init(Shadow,mid,radius*1.03f,moonward);
    floor.init(Under,{mid.x,0,mid.z},radius*1.3f,{0,-1,0});
    auto project=[&](V p)->V
    {
        const V q=p-view.at; const float z=dot(q,back),k=D>0?D/(D-z):1;
        return {W*.5f+dot(q,right)*scale*k,H*.5f-dot(q,up)*scale*k,D>0?1/(D-z):z};
    };
    for(int m=view.first;m<view.first+view.count;++m)
    {
        const Mesh& M=meshes[m];
        for(size_t i=0;i+2<M.idx.size();i+=3)
        {
            const uint32_t* t=&M.idx[i];
            const V a=M.pos[t[0]],b=M.pos[t[1]],c=M.pos[t[2]];
            moon.add(a,b,c); floor.add(a,b,c);
            const V p=project(a),q=project(b),r=project(c);
            // One-sided like the game. Inside-out triangles vanish here too.
            if((q.x-p.x)*(r.y-p.y)-(q.y-p.y)*(r.x-p.x)>=0) continue;
            tris.push_back({m,{t[0],t[1],t[2]}});
            screen.push_back(p); screen.push_back(q); screen.push_back(r);
        }
    }
    std::vector<float> depth(size_t(W)*H,-1e9f); std::vector<int> hit(size_t(W)*H,-1);
    std::vector<std::vector<uint32_t>> bands(H/Band+1);
    for(size_t t=0;t<tris.size();++t)
    {
        const auto [low,high]=std::minmax({screen[t*3].y,screen[t*3+1].y,screen[t*3+2].y});
        if(high<0 || low>=H) continue;
        for(int k=std::max(0,int(low))/Band;k<=std::min(H-1,int(high))/Band;++k) bands[k].push_back(uint32_t(t));
    }
    rows(H,[&](int from,int to)
    {
        for(const uint32_t t:bands[from/Band])
        {
            const V a=screen[t*3],b=screen[t*3+1],c=screen[t*3+2];
            const int y0=std::max(from,int(std::floor(std::min({a.y,b.y,c.y})))),y1=std::min(to-1,int(std::max({a.y,b.y,c.y})));
            if(y0>y1) continue;
            const int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x})))),x1=std::min(W-1,int(std::max({a.x,b.x,c.x})));
            const float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if(area==0) continue;
            for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x)
            {
                const float px=x+.5f,py=y+.5f;
                const float u=((c.x-b.x)*(py-b.y)-(c.y-b.y)*(px-b.x))/area;
                const float v=((a.x-c.x)*(py-c.y)-(a.y-c.y)*(px-c.x))/area,w=1-u-v;
                if(u<-1e-5f || v<-1e-5f || w<-1e-5f) continue;
                const float z=u*a.z+v*b.z+w*c.z; const size_t k=size_t(y)*W+x;
                if(z>depth[k]) { depth[k]=z; hit[k]=int(t); }
            }
        }
    });
    std::vector<V> color(size_t(view.w)*view.h);
    static const uint8_t snowAttr[4]={10,204,0,0};
    const float pixel=100/view.scale;
    rows(view.h,[&](int from,int to)
    {
        for(int y=from;y<to;++y) for(int x=0;x<view.w;++x)
        {
            V sum; int seen[SS*SS]; V known[SS*SS];
            for(int s=0;s<SS*SS;++s)
            {
                const int px=x*SS+s%SS,py=y*SS+s/SS; const size_t k=size_t(py)*W+px;
                // Samples of one triangle, or of open snow, share their shading.
                seen[s]=hit[k];
                const int same=int(std::find(seen,seen+s,hit[k])-seen);
                if(same<s) { known[s]=known[same]; sum=sum+known[s]; continue; }
                const float sx=(px+.5f-W*.5f)/scale,sy=(H*.5f-py-.5f)/scale;
                const V plane=view.at+right*sx+up*sy;
                const V o=D>0?eye:plane+back*60, d=D>0?unit(plane-eye):back*-1;
                V c;
                if(hit[k]>=0)
                {
                    const Tri& t=tris[hit[k]]; const Mesh& M=meshes[t.mesh];
                    const V a=M.pos[t.i[0]],e1=M.pos[t.i[1]]-a,e2=M.pos[t.i[2]]-a;
                    const V q=cross(d,e2); const float det=dot(e1,q),inv=std::fabs(det)>1e-20f?1/det:0;
                    const V r=o-a,g=cross(r,e1);
                    float u=clamp01(dot(r,q)*inv),v=clamp01(dot(d,g)*inv);
                    if(u+v>1) { const float n=u+v; u/=n; v/=n; }
                    const float w=1-u-v; const V p=a+e1*u+e2*v;
                    const V n=unit(M.nrm[t.i[0]]*w+M.nrm[t.i[1]]*u+M.nrm[t.i[2]]*v);
                    float rgba[4]; uint8_t attr[4];
                    for(int j=0;j<4;++j)
                    {
                        rgba[j]=M.rgba[t.i[0]*4+j]*w+M.rgba[t.i[1]*4+j]*u+M.rgba[t.i[2]*4+j]*v;
                        attr[j]=uint8_t(M.attr[t.i[0]*4+j]*w+M.attr[t.i[1]*4+j]*u+M.attr[t.i[2]*4+j]*v+.5f);
                    }
                    attr[3]=M.attr[t.i[0]*4+3];
                    const float shadow=moon.lit(p+n*(radius*.006f),radius*.004f,1.1f);
                    const V flow=M.flow[t.i[0]]*w+M.flow[t.i[1]]*u+M.flow[t.i[2]]*v;
                    auto cm=[&](int j){return M.cm[t.i[0]*2+j]*w+M.cm[t.i[1]*2+j]*u+M.cm[t.i[2]*2+j]*v;};
                    c=shade(unreal(n),unreal(d*-1),{{rgba[0]/255,rgba[1]/255,rgba[2]/255},unreal(flow),cm(0),cm(1),rgba[3]/255,shadow,pixel,attr},l);
                }
                else if(view.spin>1)
                {
                    // Flat black or white behind a die-cut sticker. The two
                    // together give tools/stickers.mjs an exact matte.
                    const float key=view.spin>2; known[s]={key,key,key}; sum=sum+known[s];
                    continue;
                }
                else
                {
                    const float v=float(py)/H;
                    const V drop=mix({.15f,.13f,.27f},{.36f,.33f,.55f},v);
                    c=drop;
                    const float t=d.y<-1e-4f?-o.y/d.y:-1;
                    if(t>0)
                    {
                        const V p=o+d*t;
                        const float shadow=moon.lit(p,radius*.004f,3.f);
                        const V q=floor.project(p); float close=0,weight=0;
                        for(int ring=1;ring<=4;++ring) for(int i=0;i<10;++i)
                        {
                            const float r=.022f*ring*ring*std::min(1.f,radius),a=(i+ring*.37f)*Pi/5;
                            const int gx=int(q.x+std::cos(a)*r/floor.half*.5f*Under),gy=int(q.y+std::sin(a)*r/floor.half*.5f*Under);
                            weight+=1;
                            if(gx<0||gy<0||gx>=Under||gy>=Under) continue;
                            const float h=-floor.z[size_t(gy)*Under+gx];
                            if(h<1e8f) close+=std::exp(-std::max(0.f,h)/(.07f+r));
                        }
                        const float ao=1-.82f*close/weight;
                        const V snow=shade({0,0,1},unreal(d*-1),{{.80f,.85f,.94f},{1,0,0},p.x*100,p.z*100,ao,shadow,pixel,snowAttr},l,1);
                        const float far=std::sqrt((p.x-mid.x)*(p.x-mid.x)+(p.z-mid.z)*(p.z-mid.z));
                        c=mix(snow,drop,view.spin?smooth(radius*1.1f,radius*3.4f,far):0);
                    }
                }
                known[s]=film(c);
                sum=sum+known[s];
            }
            uint8_t* o=&out[(size_t(view.y+y)*width+view.x+x)*3];
            const float rgb[3]={sum.x,sum.y,sum.z};
            for(int j=0;j<3;++j)
            {
                const float v=rgb[j]/(SS*SS);
                o[j]=uint8_t(255*(v<=.0031308f?v*12.92f:1.055f*std::pow(v,1/2.4f)-.055f)+.5f);
            }
        }
    });
}

int main(int argc,char** argv)
{
    if(argc!=3) return 2;
    std::vector<uint8_t> file;
    FILE* f=std::fopen(argv[1],"rb"); if(!f) return 3;
    for(uint8_t buffer[1<<16];size_t n=std::fread(buffer,1,sizeof buffer,f);) file.insert(file.end(),buffer,buffer+n);
    std::fclose(f);
    size_t at=0;
    auto take=[&](void* to,size_t n){if(at+n>file.size()) std::exit(4); std::memcpy(to,file.data()+at,n); at+=n;};
    int head[4]; take(head,sizeof head);
    const int W=head[0],H=head[1];
    std::vector<Mesh> meshes(head[2]);
    for(auto& m:meshes)
    {
        uint32_t n[2]; take(n,sizeof n);
        m.pos.resize(n[0]); m.nrm.resize(n[0]); m.flow.resize(n[0]); m.cm.resize(n[0]*2); m.rgba.resize(n[0]*4); m.attr.resize(n[0]*4); m.idx.resize(n[1]);
        take(m.pos.data(),n[0]*12); take(m.nrm.data(),n[0]*12); take(m.flow.data(),n[0]*12); take(m.cm.data(),n[0]*8);
        take(m.rgba.data(),n[0]*4); take(m.attr.data(),n[0]*4); take(m.idx.data(),n[1]*4);
        for(uint32_t i:m.idx) if(i>=n[0]) { std::fprintf(stderr,"Index %u outside %u vertices\n",i,n[0]); return 5; }
    }
    std::vector<uint8_t> out(size_t(W)*H*3,30);
    for(int i=0;i<head[3];++i)
    {
        int r[7]; float c[7]; take(r,sizeof r); take(c,sizeof c);
        const View v{r[0],r[1],r[2],r[3],r[4],r[5],r[6],{c[0],c[1],c[2]},c[3],c[4],c[5],c[6]};
        if(v.x<0||v.y<0||v.x+v.w>W||v.y+v.h>H||v.first<0||v.first+v.count>int(meshes.size())) return 6;
        render(meshes,v,out,W);
    }
    f=std::fopen(argv[2],"wb"); if(!f) return 7;
    const bool ok=std::fwrite(out.data(),1,out.size(),f)==out.size();
    return std::fclose(f)==0 && ok ? 0 : 8;
}
