// Small offline box renderer for checking the city on machines without UE.
// Input and PNG encoding live in preview.mjs. Positions and units stay in JS
// coordinates, including the Y-up joint rotations and the metre-sized grid.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <numeric>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

namespace {
using namespace std;
constexpr float Pi=3.14159265f;
float sat(float x){return clamp(x,0.f,1.f);}
struct V {
    float x=0,y=0,z=0;
    float operator[](int i) const {return i==0?x:i==1?y:z;}
    V operator+(V p)const{return {x+p.x,y+p.y,z+p.z};}
    V operator-(V p)const{return {x-p.x,y-p.y,z-p.z};}
    V operator*(V p)const{return {x*p.x,y*p.y,z*p.z};}
    V operator*(float p)const{return {x*p,y*p,z*p};}
};
istream& operator>>(istream& i,V& v){return i>>v.x>>v.y>>v.z;}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V unit(V a){return a*(1.f/sqrtf(dot(a,a)));}
V absolute(V a){return {abs(a.x),abs(a.y),abs(a.z)};}
V minimum(V a,V b){return {min(a.x,b.x),min(a.y,b.y),min(a.z,b.z)};}
V maximum(V a,V b){return {max(a.x,b.x),max(a.y,b.y),max(a.z,b.z)};}
V linear(int rgb){
    V c=V{float(rgb>>16),float((rgb>>8)&255),float(rgb&255)}*(1.f/255);
    return c*c;
}
struct Random {
    uint32_t seed;
    uint32_t sample=0,dimension=0;
    float next(){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        // Randomly shifted low discrepancy dimensions for subpixel and lens rays.
        static constexpr uint32_t slope[]={3242174889U,2447445415U,1888240953U,1400125711U,
            1115080921U,3768424327U,2341197833U,1584831791U,3019953877U,3223015691U};
        uint32_t value=seed+sample*slope[dimension++%10];
        return (value>>8)*0x1p-24f;
    }
    V sphere(){
        float z=2*next()-1, r=sqrtf(1-z*z), angle=2*Pi*next();
        return {r*cosf(angle),r*sinf(angle),z};
    }
};
struct Ray {
    V org,dir,inv;
    static float reciprocal(float x){return abs(x)>1e-15f?1/x:1e20f;}
    Ray(V o,V d):org(o),dir(d),inv{reciprocal(d.x),reciprocal(d.y),reciprocal(d.z)}{}
};
struct Bounds {
    V lo{1e6,1e6,1e6},hi{-1e6,-1e6,-1e6};
    void add(V v){lo=minimum(lo,v);hi=maximum(hi,v);}
    bool hit(const Ray& ray,float t) const {
        auto a=(lo-ray.org)*ray.inv, b=(hi-ray.org)*ray.inv;
        auto e=minimum(a,b), f=maximum(a,b);
        return max(max(0.f,e.x),max(e.y,e.z))<min(min(t,f.x),min(f.y,f.z));
    }
};
struct Hit {
    float t;
    int id=-1;
    V normal;
};
struct Box {
    V center,half,color;
    V axis[3];
    bool lit=false,rotated=false;
    int shape=0;
    Bounds bounds;
    void read(istream& in){
        int tint;
        float ry,rz;
        in>>center>>half>>ry>>rz>>tint>>lit>>shape;
        half=half*.5f;
        color=linear(tint);
        rotated=ry!=0||rz!=0;
        const float c=cosf(ry),s=sinf(ry),u=cosf(rz),v=sinf(rz);
        axis[0]={u*c,v,-u*s};
        axis[1]={-v*c,u,v*s};
        axis[2]={s,0,c};
        // The pet motion study supplies a full basis for the hand, head,
        // paws and tail after composing their rig and world transforms.
        if(shape>=8){
            for(auto& a:axis)in>>a;
            shape-=8;rotated=true;
        }
        auto size=absolute(axis[0])*half.x+absolute(axis[1])*(half.y*(shape==5?1.34f:1.f))+absolute(axis[2])*half.z;
        bounds.add(center-size);bounds.add(center+size);
    }
    V local(V a) const {return {dot(a,axis[0]),dot(a,axis[1]),dot(a,axis[2])};}
    bool intersect(const Ray& ray,Hit& hit,int id) const {
        V o=ray.org-center,v=ray.inv;
        if(rotated){
            o=local(o);
            v=Ray({},local(ray.dir)).inv;
        }
        V extent=half;
        if(shape==5)extent.y*=1.34f;
        V a=(extent-o)*v,b=(extent+o)*v*(-1);
        V first=minimum(a,b),last=maximum(a,b);
        const float t=max(first.x,max(first.y,first.z));
        if(t<=.00012f||t>=hit.t||t>min(last.x,min(last.y,last.z)))return false;
        int k=t==first.x?0:t==first.y?1:2;
        if (shape) {
            const V inv{1/half.x,1/half.y,1/half.z};
            const V p=o*inv,d=local(ray.dir)*inv;
            // Solve in normalized space from the box entry to avoid
            // cancellation on tiny marks viewed with an orthographic camera.
            V a=p+d*t;
            float root=0;
            if(shape==5){
                // Intersect the same swept lock as the native mesh. Bracket
                // the front of the strand before refining its silhouette.
                const float end=min(last.x,min(last.y,last.z))-t;
                auto field=[&](float r){
                    const V q=a+d*r;
                    const float u=sat(.5f*(1+q.x)), s=1-u;
                    const float y=q.y-1.36f*u*s;
                    return y*y+q.z*q.z-6.75f*u*s*s;
                };
                float lo=0,hi=0;
                for(int j=1;j<=24;j++){
                    hi=end*(j/24.f);
                    if(field(hi)<=0)break;
                    if(j==24)return false;
                    lo=hi;
                }
                for(int j=0;j<11;j++){
                    const float mid=(lo+hi)*.5f;
                    if(field(mid)>0)lo=mid;else hi=mid;
                }
                root=hi;
            }else if(shape==4){
                // A capped cone along local +X, base radius 1 at X=-1.
                if(k==0 && a.x<0 && a.y*a.y+a.z*a.z<=1) {
                    hit={t,id,axis[0]*-1.f};
                    return true;
                }
                const float r=.5f*(1-a.x),dr=-.5f*d.x;
                const float A=d.y*d.y+d.z*d.z-dr*dr;
                const float B=d.y*a.y+d.z*a.z-dr*r;
                const float C=a.y*a.y+a.z*a.z-r*r;
                const float disc=B*B-A*C;
                if(disc<0)return false;
                // The root with negative derivative is the entering ray.
                const float h=sqrtf(disc);
                if(B<0)root=C/(h-B);
                else if(abs(A)>1e-12f)root=(-B-h)/A;
                else return false;
                if(root<-.00001f || abs(a.x+d.x*root)>1.0001f)return false;
            }else if(shape==3){
                const float end=min(last.x,min(last.y,last.z))-t;
                for(int j=0;j<9;j++) {
                    const V q=a+d*root;
                    const float val=dot(q*q,q*q)-1;
                    if(val<.0001f)break;
                    const float deriv=4*dot(q*q*q,d);
                    if(deriv>=0)return false;
                    root-=val/deriv;
                    if(root>end)return false;
                }
            }else{
                V dir=d,pt=a;
                if(shape==2) {
                    if(k==0 && a.y*a.y+a.z*a.z<=1){
                        hit={t,id,axis[k]*(v[k]>0?-1.f:1.f)};
                        return true;
                    }
                    pt.x=dir.x=0;
                }
                const float A=dot(dir,dir),B=dot(dir,pt),C=dot(pt,pt)-1;
                const float discriminant=B*B-A*C;
                if(A<1e-16f||discriminant<0)return false;
                root=(-B-sqrtf(discriminant))/A;
                if(root<-.0005f || (shape==2 && abs(a.x+d.x*root)>1.0001f))return false;
            }
            if(t+root>=hit.t)return false;
            V q=a+d*root;
            if(shape==5){
                const float u=sat(.5f*(1+q.x));
                q.y-=1.36f*u*(1-u);
                q.x=-.68f*q.y*(1-2*u)-1.6875f*(1-u)*(1-3*u);
            }
            if(shape==4)q.x=max(1e-6f,.25f*(1-q.x));
            if(shape==3)q=q*q*q;
            if(shape==2)q.x=0;
            const V g=q*inv;
            hit={t+root,id,unit(axis[0]*g.x+axis[1]*g.y+axis[2]*g.z)};
            return true;
        }
        hit={t,id,axis[k]*(v[k]>0?-1.f:1.f)};
        return true;
    }
};
struct Light { V position,color;float radius; };
struct Node {
    Bounds bounds;
    int left=0,right=0,begin=0,end=0,axis=0;
};
struct Scene {
    vector<Box> boxes;
    vector<Light> lights;
    vector<Node> tree;
    int build(int begin,int end) {
        int id=int(tree.size());
        Node n;
        tree.push_back(n);
        Bounds centers;
        for(int i=begin;i<end;i++){
            centers.add(boxes[i].center);
            n.bounds.add(boxes[i].bounds.lo);
            n.bounds.add(boxes[i].bounds.hi);
        }
        if(end-begin<=4){
            n.begin=begin;n.end=end;
        }else{
            auto size=centers.hi-centers.lo;
            int k=size.x>size.y?0:1;
            if(size.z>size[k])k=2;
            n.axis=k;
            int mid=(begin+end)/2;
            nth_element(boxes.begin()+begin,boxes.begin()+mid,boxes.begin()+end,
                [k](const Box& a,const Box& b){return a.center[k]<b.center[k];});
            n.left=build(begin,mid);
            n.right=build(mid,end);
        }
        tree[id]=n;
        return id;
    }
    Hit trace(const Ray& ray,float t=700,bool shadow=false)const{
        Hit hit{t,-1,{}};
        int stack[48]={},count=1;
        while(count>0){
            const Node& n=tree[stack[--count]];
            if(!n.bounds.hit(ray,hit.t))continue;
            if(n.left){
                bool forward=ray.dir[n.axis]>0;
                stack[count++]=forward?n.right:n.left;
                stack[count++]=forward?n.left:n.right;
            }else{
                for(int i=n.begin;i<n.end;i++)if(boxes[i].intersect(ray,hit,i)&&shadow)return hit;
            }
        }
        return hit;
    }
    V shade(const Ray& ray,Random& rng,float distance) const {
        const Hit hit=trace(ray);
        const V sky={.064f,.085f,.19f};
        if(hit.id<0)return sky;
        const Box& box=boxes[hit.id];
        const V n=hit.normal,position=ray.org+ray.dir*hit.t+n*.00064f;
        V albedo=box.color;
        if(box.lit)return albedo*(2.6f+.26f*n.y);
        // One cosine-weighted visibility ray per sample. Nearby emissive
        // geometry bounces colored light into shop windows and recesses.
        const Hit ao=trace({position,unit(n+rng.sphere())},1.72f);
        float open=1;
        V bounce;
        if(ao.id>=0){
            open=.24f+.76f*sqrtf(ao.t/1.72f);
            const Box& b=boxes[ao.id];
            bounce=b.color*((b.lit?.58f:.055f)*(1-open));
        }
        V shade=V{.091f,.102f,.197f}*(.87f+.28f*n.y+.19f*n.z-.24f*n.x)*open+bounce;
        // Blue hour rim light, a warm key and light pools at street level.
        const V moon=unit(V{-.55f,.79f,-.41f}+rng.sphere()*.22f);
        const float incidence=dot(n,moon);
        if(incidence>0&&trace({position,moon},40,true).id<0)
            shade=shade+V{.082f,.118f,.273f}*incidence;
        const V key=unit(V{.22f,.47f,1}+rng.sphere()*.39f);
        if(dot(n,key)>0&&trace({position,key},12,true).id<0)
            shade=shade+V{.25f,.196f,.192f}*(dot(n,key)*(.99f-.76f*n.y));
        for(const Light& lamp:lights) {
            V delta=lamp.position-position;
            float d2=dot(delta,delta),radius2=lamp.radius*lamp.radius;
            if(d2>=radius2)continue;
            V to=unit(delta+rng.sphere()*.44f);
            float facing=dot(n,to);
            if(facing<=0)continue;
            const float edge=1-d2/radius2;
            const float flux=4.8f*edge*edge/(1+.39f*d2);
            const float visibility=trace({position,to},sqrtf(d2)-.22f,true).id<0?1.f:.17f;
            shade=shade+lamp.color*(flux*facing*visibility);
        }
        V color=albedo*shade;
        if(n.y>.98f&&position.y<.1f&&position.y>-.02f){
            color=color*V{.61f,.69f,.89f};
        }
        // Depth haze softens the harbor and distant boroughs.
        float mist=1-expf(-max(0.f,hit.t-distance-4)*.0068f);
        return color*(1-mist)+sky*mist;
    }
};
struct Camera {
    V target,up,right,backward,origin;
    float span,yaw,pitch,distance,aperture;
    bool perspective;
    void read(istream& input){
        input>>target>>span>>yaw>>pitch>>distance>>aperture;
        yaw*=Pi/180;pitch*=Pi/180;
        perspective=distance>0;
        // Negative distance sets an explicit orthographic camera offset.
        if(!perspective)distance=distance<0?-distance:200;
        backward={sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)};
        right={cosf(yaw),0,-sinf(yaw)};
        up={-sinf(pitch)*sinf(yaw),cosf(pitch),-sinf(pitch)*cosf(yaw)};
        origin=target+backward*distance;
    }
    Ray ray(float x,float y,Random& rng) const {
        V delta=(right*x+up*y)*span;
        if(!perspective)return {origin+delta,backward*(-1)};
        const float a=rng.next()*Pi*2,r=sqrtf(rng.next())*aperture;
        const V start=origin+(right*cosf(a)+up*sinf(a))*r;
        return {start,unit(target+delta-start)};
    }
};
using Image=vector<V>;
void blur(const Image& src,Image& dst,int w,int h,int radius,bool vert){
    const int step=vert?w:1,len=vert?h:w,lines=vert?w:h;
    const float scale=1.f/(2*radius+1);
    for(int i=0;i<lines;i++){
        int off=vert?i:i*w;
        auto at=[&](int pos){return src[off+step*clamp(pos,0,len-1)];};
        V sum;
        for(int j=-radius;j<=radius;j++)sum=sum+at(j);
        for(int j=0;j<len;j++){
            dst[off+j*step]=sum*scale;
            sum=sum-at(j-radius)+at(j+radius+1);
        }
    }
}
// A short variance-guided filter smooths bokeh and soft shadows while
// preserving the sharp edges and single-voxel highlights.
void denoise(Image& image,const vector<float>& variance,int w,int h){
    Image src=image;
    for(int y=2;y<h-2;y++)for(int x=2;x<w-2;x++){
        int index=y*w+x;
        if(variance[index]<.000005f)continue;
        V sum;
        float total=0;
        for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){
            int k=index+i+w*j;
            const V diff=src[k]-src[index];
            const float sigma=max(.0002f,(variance[k]+variance[index])*1.33f);
            const float weight=expf(-.20f*(i*i+j*j)-dot(diff,diff)/sigma);
            sum=sum+src[k]*weight; total+=weight;
        }
        image[index]=sum*(1/total);
    }
}

void finish(Image& image,int width,int height){
    Image emission=image,tmp=image;
    for(V& v:emission)v=maximum({},v-V{.79f,.79f,.79f});
    for(float factor:{.0025f,.009f,.028f}){
        int r=max(1,int(width*factor));
        for(int i=0;i<2;i++){
            blur(emission,tmp,width,height,r,false);
            blur(tmp,emission,width,height,r,true);
        }
        for(size_t i=0;i<image.size();i++)image[i]=image[i]+emission[i]*.18f;
    }
    vector<unsigned char> bytes(image.size()*3);
    for(int j=0;j<height;j++)for(int i=0;i<width;i++){
        const float u=2.f*i/width-1,v=2.f*j/height-1;
        const float falloff=1-.21f*(u*u+v*v);
        int k=j*width+i;
        for(int n=0;n<3;n++){
            float x=max(0.f,image[k][n])*falloff;
            const float tone=sat((x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f));
            bytes[k*3+n]=static_cast<unsigned char>(.5f+255*powf(tone,1/2.2f));
        }
    }
    fwrite(bytes.data(),1,bytes.size(),stdout);
}
}

#ifndef SNAZ_RIDE
int main(int argc,char** argv){
    if(argc!=2)return 2;
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    ifstream input(argv[1]);
    int width,height,samples,nboxes,nlights;
    Scene scene;
    Camera camera;
    input>>width>>height>>samples;
    camera.read(input);
    input>>nboxes>>nlights;
    if(!input||width<=0||width>8192||height<=0||height>8192||samples<=0||samples>512||
        nboxes<=0||nboxes>1000000||nlights<0||nlights>10000)return 2;
    scene.boxes.resize(nboxes);scene.lights.resize(nlights);
    for(auto& b:scene.boxes)b.read(input);
    for(auto& l:scene.lights){int c;input>>l.position>>l.radius>>c;l.color=linear(c);}
    if(!input)return 2;
    scene.build(0,nboxes);
    Image pixels(width*height);
    vector<float> variance(width*height);
    atomic<int> row{0};
    vector<thread> workers;
    for(int i=0;i<clamp(int(thread::hardware_concurrency()),1,12);i++){
        workers.emplace_back([&]{
            for(;;){
                int y=row.fetch_add(1);
                if(y>=height)break;
                for(int x=0;x<width;x++){
                    float squares=0;
                    V sum;
                    for(int s=0;s<samples;s++) {
                        Random rng{uint32_t(y*width+x+1)*2654435761U,uint32_t(s)};
                        const float u=(x+rng.next())/width-.5f;
                        const float v=(height*.5f-y-rng.next())/width;
                        const Ray ray=camera.ray(u,v,rng);
                        const auto color=scene.shade(ray,rng,camera.distance);
                        sum=sum+color;
                        squares+=dot(color,color);
                    }
                    const V mean=sum*(1.f/samples);
                    pixels[y*width+x]=mean;
                    variance[y*width+x]=(squares/samples-dot(mean,mean))/max(1,samples-1);
                }
            }
        });
    }
    for(auto& worker:workers)worker.join();
    denoise(pixels,variance,width,height);
    if(camera.aperture>.05f)denoise(pixels,variance,width,height);
    finish(pixels,width,height);
}
#endif
