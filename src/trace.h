#pragma once
#include "core.h"
// A small deterministic ray tracer for the built world: lighthouse, guardian,
// basalt, buoy and transit lock. Meshes are authored in code (model.h), stored
// in a surface-area-heuristic BVH and instanced with rigid transforms.
// Sampling uses integer hashes of pixel, sample and frame. There is no shared
// mutable state, so a frame is identical on any worker and in any order.
enum Mat : uint8_t {STONE,BRONZE,BRASS,IRON,PANE,BASALT,HULLRED,LENS,WINDOW,FLAME,DOOR,TUNNEL,PORTHOLE,PILOT,CAGE,
    CITY,CONCRETE,BEACON,GLASSHOUSE,TUBE,SEABED};

struct Hit {
    float t=1e30f,u=0,v=0;
    int tri=-1,inst=-1;
};
struct Box3 {
    V lo={1e30f,1e30f,1e30f},hi={-1e30f,-1e30f,-1e30f};
    void add(V p){
        lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
        hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};
    }
    void add(const Box3& b){add(b.lo);add(b.hi);}
    float area()const{V d=hi-lo;return d.x<0?0:2*(d.x*d.y+d.y*d.z+d.z*d.x);}
};
inline float axis(const V& p,int k){return k==0?p.x:k==1?p.y:p.z;}

struct Mesh {
    struct Face {V a,e,f;};                 // corner and two edges
    struct Skin {V n[3];P uv[3];Mat mat;uint32_t id;};
    struct Node {V lo;int first;V hi;int count;};
    vector<Face> face;
    vector<Skin> skin;
    vector<Node> node;

    void tri(V a,V b,V c,V na,V nb,V nc,Mat mat,uint32_t id=0,P ua={},P ub={},P uc={}){
        face.push_back({a,b-a,c-a});
        skin.push_back({{na,nb,nc},{ua,ub,uc},mat,id});
    }
    void build(){
        int n=face.size();
        vector<int> order(n);
        vector<Box3> box(n);
        vector<V> mid(n);
        for(int i=0;i<n;i++){
            const Face& f=face[i];
            order[i]=i;box[i].add(f.a);box[i].add(f.a+f.e);box[i].add(f.a+f.f);
            mid[i]=(box[i].lo+box[i].hi)*.5f;
        }
        node.clear();node.reserve(2*n+1);
        split(order,box,mid,0,n);
        vector<Face> f(n);vector<Skin> s(n);
        for(int i=0;i<n;i++){f[i]=face[order[i]];s[i]=skin[order[i]];}
        face.swap(f);skin.swap(s);
    }
    int split(vector<int>& order,const vector<Box3>& box,const vector<V>& mid,int a,int b){
        int id=node.size();node.push_back({});
        Box3 all,centers;
        for(int i=a;i<b;i++){all.add(box[order[i]]);centers.add(mid[order[i]]);}
        node[id].lo=all.lo;node[id].hi=all.hi;
        constexpr int BINS=16;
        float best=(b-a)*all.area();int bestAxis=-1,bestBin=0;
        if(b-a>2)for(int k=0;k<3;k++){
            float lo=axis(centers.lo,k),hi=axis(centers.hi,k);
            if(hi-lo<1e-5f)continue;
            Box3 bin[BINS];int count[BINS]={};
            for(int i=a;i<b;i++){
                int q=min(BINS-1,int((axis(mid[order[i]],k)-lo)/(hi-lo)*BINS));
                bin[q].add(box[order[i]]);count[q]++;
            }
            float right[BINS];Box3 sweep;int total=0;
            for(int q=BINS-1;q>0;q--){
                if(count[q])sweep.add(bin[q]);
                total+=count[q];right[q]=total*sweep.area();
            }
            Box3 left;int m=0;
            for(int q=0;q<BINS-1;q++){
                if(count[q])left.add(bin[q]);
                m+=count[q];
                float cost=m*left.area()+right[q+1]+.6f*all.area();
                if(m&&m<b-a&&cost<best){best=cost;bestAxis=k;bestBin=q;}
            }
        }
        if(bestAxis<0&&b-a<=8){node[id].first=a;node[id].count=b-a;return id;}
        int c;
        if(bestAxis<0){
            c=(a+b)/2;
        }else{
            float lo=axis(centers.lo,bestAxis),hi=axis(centers.hi,bestAxis);
            c=std::stable_partition(order.begin()+a,order.begin()+b,[&](int i){
                return min(BINS-1,int((axis(mid[i],bestAxis)-lo)/(hi-lo)*BINS))<=bestBin;
            })-order.begin();
        }
        split(order,box,mid,a,c);
        int r=split(order,box,mid,c,b);
        node[id].first=r;node[id].count=0;
        return id;
    }
    static float slab(const Node& n,V o,V inv,float far){
        float ax=(n.lo.x-o.x)*inv.x,bx=(n.hi.x-o.x)*inv.x;
        float ay=(n.lo.y-o.y)*inv.y,by=(n.hi.y-o.y)*inv.y;
        float az=(n.lo.z-o.z)*inv.z,bz=(n.hi.z-o.z)*inv.z;
        float a=max(max(min(ax,bx),min(ay,by)),max(min(az,bz),0.f));
        float b=min(min(max(ax,bx),max(ay,by)),min(max(az,bz),far));
        return a<=b?a:1e30f;
    }
    // Any-hit stops at the first blocker. Panes never cast shadows.
    template<bool any> bool cast(V o,V d,Hit& h)const{
        if(node.empty())return false;
        V inv={1/(abs(d.x)<1e-9f?1e-9f:d.x),1/(abs(d.y)<1e-9f?1e-9f:d.y),1/(abs(d.z)<1e-9f?1e-9f:d.z)};
        int stack[64],top=0;bool found=false;
        if(slab(node[0],o,inv,h.t)>1e29f)return false;
        stack[top++]=0;
        while(top){
            int at=stack[--top];
            const Node* n=&node[at];
            if(n->count){
                for(int i=n->first;i<n->first+n->count;i++){
                    const Face& f=face[i];
                    V p=cross(d,f.f);float det=dot(f.e,p);
                    if(abs(det)<1e-12f)continue;
                    float q=1/det;V s=o-f.a;
                    float u=dot(s,p)*q;if(u<0||u>1)continue;
                    V r=cross(s,f.e);float v=dot(d,r)*q;if(v<0||u+v>1)continue;
                    float t=dot(f.f,r)*q;if(t<1e-3f||t>=h.t)continue;
                    if(any){
                        Mat m=skin[i].mat;
                        if(m==PANE||m==LENS||m==FLAME)continue;
                        return true;
                    }
                    h.t=t;h.u=u;h.v=v;h.tri=i;found=true;
                }
                continue;
            }
            int l=at+1,r=n->first;
            float a=slab(node[l],o,inv,h.t),b=slab(node[r],o,inv,h.t);
            if(a>b){std::swap(a,b);std::swap(l,r);}
            if(b<1e29f)stack[top++]=r;
            if(a<1e29f)stack[top++]=l;
        }
        return found;
    }
};

struct Instance {
    const Mesh* mesh=nullptr;
    V x={1,0,0},y={0,1,0},z={0,0,1},at={};
    V in(V p)const{p=p-at;return dir(p);}
    V dir(V d)const{return{dot(x,d),dot(y,d),dot(z,d)};}
    V out(V d)const{return x*d.x+y*d.y+z*d.z;}
    static Instance turned(const Mesh& m,V at={},float yaw=0,float roll=0){
        Instance i;i.mesh=&m;i.at=at;
        V a={cosf(yaw),0,-sinf(yaw)},c={sinf(yaw),0,cosf(yaw)},b={0,1,0};
        i.x=a*cosf(roll)+b*sinf(roll);i.y=b*cosf(roll)-a*sinf(roll);i.z=c;
        return i;
    }
};
struct Scene {
    vector<Instance> all;
    bool nearest(V o,V d,Hit& h)const{
        bool found=false;
        for(size_t i=0;i<all.size();i++)
            if(all[i].mesh->cast<false>(all[i].in(o),all[i].dir(d),h)){h.inst=i;found=true;}
        return found;
    }
    bool blocked(V o,V d,float far)const{
        for(auto& i:all){Hit h;h.t=far;if(i.mesh->cast<true>(i.in(o),i.dir(d),h))return true;}
        return false;
    }
};

// Value noise in three dimensions, sliced from the immutable 2D table.
inline float noise3(V p){
    int i=int(floorf(p.z));
    return mix(field.n(p.x+71*i,p.y+103*i),field.n(p.x+71*(i+1),p.y+103*(i+1)),smooth(p.z-i));
}
inline float fbm3(V p,int octaves=4){
    float a=0,b=.5f;
    for(int k=0;k<octaves;k++,b*=.53f){a+=b*noise3(p);p=p*2.03f+V{13.7f,5.1f,9.2f};}
    return a;
}
inline void basis(V n,V& a,V& b){
    a=norm(abs(n.y)>.9f?cross(n,{1,0,0}):cross(n,{0,1,0}));b=cross(n,a);
}
// Cosine-weighted direction about a normal.
inline V hemisphere(V n,float u,float v){
    V a,b;basis(n,a,b);
    float r=sqrtf(u),f=TAU*v;
    return norm(a*(r*cosf(f))+b*(r*sinf(f))+n*sqrtf(max(0.f,1-u)));
}
