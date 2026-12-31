#pragma once
#include "core.h"
// A small deterministic ray tracer for the built world: lighthouse, guardian,
// basalt, buoy and transit lock. Meshes are authored in code (model.h), stored
// in a surface-area-heuristic BVH and instanced with rigid transforms.
// Sampling uses integer hashes of pixel, sample and frame. There is no shared
// mutable state, so a frame is identical on any worker and in any order.
enum Mat : uint8_t {STONE,BRONZE,BRASS,IRON,PANE,BASALT,HULLRED,LENS,WINDOW,FLAME,DOOR,TUNNEL,PORTHOLE,PILOT,CAGE,
    CITY,CONCRETE,BEACON,GLASSHOUSE,TUBE,SEABED,NEON,GAUGE,GLOW,SKIN,STATUE,BOARD,PLATE,ARCH,CLEARDOME,GARDEN,FACADE_GLASS,DECO_WALL,ARCADE_GLASS};

// Screen proportions from the hotel pass. A floor pitch is a design
// choice in film units. Zero preserves the original trailer grid.
inline P roomGrid(uint32_t id,float pitch=0){
    if(pitch>0)return {pitch*(.51f+.10f*rnd(hash32(id))),pitch};
    uint32_t k=hash32(id);
    return {3.4f+1.5f*rnd(k),6.2f+2.f*rnd(k+1)};
}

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

// What a place on some mesh is made of, where the mesh itself says so: Mesh::made.
struct Made {V n,ink;float gloss=.05f,power=14;bool flesh=false;};
struct Mesh {
    Made (*made)(const Mesh&,int tri,float u,float v,V d,float far)=nullptr;     // in its own axes; what sank with DF-0301: castaways.h
    float facadeScale=0; // positive on nearby director geometry only
    struct Face {V a,e,f;};                 // corner and two edges
    struct Skin {V n[3];P uv[3];Mat mat;uint32_t id;};
    struct Node {V lo;int first;V hi;int count;};
    vector<Face> face;
    vector<Skin> skin;
    bool clear=false;                                     // glass: light goes through it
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
        split(node,order,box,mid,0,n);
        vector<Face> f(n);vector<Skin> s(n);
        for(int i=0;i<n;i++){f[i]=face[order[i]];s[i]=skin[order[i]];}
        face.swap(f);skin.swap(s);
        wide.clear();block.clear();
        if(n)widen(0,0,n);
    }
    static int split(vector<Node>& node,vector<int>& order,const vector<Box3>& box,const vector<V>& mid,int a,int b){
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
        int r;
        if(b-a>20000){
            // Big halves are built side by side, then laid out in the same order.
            vector<Node> half[2];
            #pragma omp task shared(half,order,box,mid)
            split(half[0],order,box,mid,a,c);
            split(half[1],order,box,mid,c,b);
            #pragma omp taskwait
            r=id+1+int(half[0].size());
            for(auto& side:half){
                int shift=node.size();
                for(Node q:side){if(!q.count)q.first+=shift;node.push_back(q);}
            }
        }else{
            split(node,order,box,mid,a,c);
            r=split(node,order,box,mid,c,b);
        }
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

    // Rays walk a tree of eight-way nodes gathered from the binary one, with up
    // to eight triangles to a leaf. The binary walk stays the reference. For a
    // shadow ray, order cannot matter: a blocker counts if its own leaf box is
    // hit. For the nearest hit it matters in two cases: surfaces that coincide, and
    // triangles so nearly edge-on that their distance rounds to a point outside
    // their own box. A ray that meets either is walked again the reference way.
    // One difference is left on purpose: a triangle whose box starts behind the
    // nearest hit is never tested, where the binary walk, coming to it first,
    // could take a badly rounded distance for a nearer one.
    struct alignas(32) Wide {F8 side[6];int child[8];};       // low x, y, z, then high; ~block, or a node
    struct alignas(32) Block {F8 a[3],e[3],f[3],lo[3],hi[3];I8 solid;int first,count;};
    vector<Wide> wide;
    vector<Block> block;
    static constexpr int NONE=INT32_MAX;

    int pack(int at,int a,int b){
        Block k{};k.first=a;k.count=b-a;
        for(int i=0;i<8;i++)k.solid[i]=0;
        for(int i=a;i<b;i++){
            const Face& q=face[i];int l=i-a;Mat m=skin[i].mat;
            for(int c=0;c<3;c++){k.a[c][l]=axis(q.a,c);k.e[c][l]=axis(q.e,c);k.f[c][l]=axis(q.f,c);}
            k.solid[l]=m==PANE||m==LENS||m==FLAME?0:-1;             // these cast no shadow
        }
        leaves(at,k);block.push_back(k);
        return ~int(block.size()-1);
    }
    void leaves(int at,Block& k)const{
        const Node& n=node[at];
        if(n.count){
            for(int i=n.first-k.first,m=0;m<n.count;m++,i++)for(int c=0;c<3;c++){k.lo[c][i]=axis(n.lo,c);k.hi[c][i]=axis(n.hi,c);}
            return;
        }
        leaves(at+1,k);leaves(n.first,k);
    }
    int lowest(int at)const{while(!node[at].count)at++;return node[at].first;}
    int widen(int at,int a,int b){
        int id=wide.size();wide.push_back({});
        struct Part {int at,a,b;};
        Part part[8]={{at,a,b}};int n=1;
        while(n<8){
            int pick=-1;float most=-1;
            for(int i=0;i<n;i++){
                const Node& q=node[part[i].at];
                if(q.count||part[i].b-part[i].a<=8)continue;
                V d=q.hi-q.lo;float area=d.x*d.y+d.y*d.z+d.z*d.x;
                if(area>most){most=area;pick=i;}
            }
            if(pick<0)break;
            Part p=part[pick];int right=node[p.at].first,cut=lowest(right);
            part[pick]={p.at+1,p.a,cut};part[n++]={right,cut,p.b};
        }
        for(int i=0;i<8;i++){
            int child=NONE;
            if(i<n){
                const Node& q=node[part[i].at];
                for(int c=0;c<3;c++){wide[id].side[c][i]=axis(q.lo,c);wide[id].side[c+3][i]=axis(q.hi,c);}
                child=part[i].b-part[i].a<=8?pack(part[i].at,part[i].a,part[i].b):widen(part[i].at,part[i].a,part[i].b);
            }
            wide[id].child[i]=child;
        }
        return id;
    }
    static V reciprocal(V d){return {1/(abs(d.x)<1e-9f?1e-9f:d.x),1/(abs(d.y)<1e-9f?1e-9f:d.y),1/(abs(d.z)<1e-9f?1e-9f:d.z)};}
    bool walk(V o,V d,V inv,Hit& h)const{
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
    // Is the whole mesh out of reach?
    bool beyond(V p,float far)const{
        if(node.empty())return true;
        const Node& n=node[0];
        V gap={max(max(n.lo.x-p.x,p.x-n.hi.x),0.f),max(max(n.lo.y-p.y,p.y-n.hi.y),0.f),max(max(n.lo.z-p.z,p.z-n.hi.z),0.f)};
        return dot(gap,gap)>far*far*1.01f;
    }
    // Any-hit stops at the first blocker. Panes never cast shadows.
    template<bool any> bool cast(V o,V d,Hit& h)const{
        if(wide.empty())return false;
        const V inv=reciprocal(d);
        const float slack=any?1.f:1.00002f;const Hit start=h;
        float reach=h.t*slack;                       // look a little past the best so far
        const F8 O[3]={all8(o.x),all8(o.y),all8(o.z)},D[3]={all8(d.x),all8(d.y),all8(d.z)},I[3]={all8(inv.x),all8(inv.y),all8(inv.z)};
        // The direction decides which side of every box comes first.
        const int nx=inv.x<0?3:0,ny=inv.y<0?4:1,nz=inv.z<0?5:2;
        struct Todo {int child;float near;} stack[256];int top=0;
        stack[top++]={0,0};bool found=false;
        while(top){
            Todo now=stack[--top];
            if(now.near>reach)continue;
            if(now.child>=0){
                const Wide& n=wide[now.child];
                F8 a=hi8(hi8((n.side[nx]-O[0])*I[0],(n.side[ny]-O[1])*I[1]),hi8((n.side[nz]-O[2])*I[2],F8{}));
                F8 b=lo8(lo8((n.side[3-nx]-O[0])*I[0],(n.side[5-ny]-O[1])*I[1]),lo8((n.side[7-nz]-O[2])*I[2],all8(reach)));
                int hit=bits8(a<=b),base=top;
                for(;hit;hit&=hit-1){
                    int i=__builtin_ctz(hit);
                    if(n.child[i]==NONE)continue;
                    Todo t={n.child[i],a[i]};int at=top++;
                    __builtin_prefetch(t.child>=0?(const void*)&wide[t.child]:(const void*)&block[~t.child]);
                    // Nearest child ends on top of the stack.
                    if(!any)for(;at>base&&stack[at-1].near<t.near;at--)stack[at]=stack[at-1];
                    stack[at]=t;
                }
                continue;
            }
            const Block& k=block[~now.child];
            const F8 *e=k.e,*f=k.f;
            F8 px=D[1]*f[2]-D[2]*f[1],py=D[2]*f[0]-D[0]*f[2],pz=D[0]*f[1]-D[1]*f[0];
            F8 det=e[0]*px+e[1]*py+e[2]*pz,q=1/det;
            F8 sx=O[0]-k.a[0],sy=O[1]-k.a[1],sz=O[2]-k.a[2];
            F8 u=(sx*px+sy*py+sz*pz)*q;
            F8 rx=sy*e[2]-sz*e[1],ry=sz*e[0]-sx*e[2],rz=sx*e[1]-sy*e[0];
            F8 v=(D[0]*rx+D[1]*ry+D[2]*rz)*q,t=(f[0]*rx+f[1]*ry+f[2]*rz)*q;
            I8 ok=((det>=1e-12f)|(det<=-1e-12f))&(u>=0.f)&(u<=1.f)&(v>=0.f)&(u+v<=1.f)&(t>=1e-3f);
            ok&=any?(t<all8(reach))&k.solid:(t<=all8(reach));
            int hit=bits8(ok)&((1<<k.count)-1);
            if(!hit)continue;
            // Each triangle must also be reached through its own leaf box.
            F8 ax=(k.lo[0]-O[0])*I[0],bx=(k.hi[0]-O[0])*I[0];
            F8 ay=(k.lo[1]-O[1])*I[1],by=(k.hi[1]-O[1])*I[1];
            F8 az=(k.lo[2]-O[2])*I[2],bz=(k.hi[2]-O[2])*I[2];
            F8 a=hi8(hi8(lo8(ax,bx),lo8(ay,by)),hi8(lo8(az,bz),F8{}));
            F8 b=lo8(lo8(hi8(ax,bx),hi8(ay,by)),lo8(hi8(az,bz),all8(any?h.t:1e29f)));
            for(hit&=bits8(a<=b);hit;hit&=hit-1){
                int l=__builtin_ctz(hit),i=k.first+l;
                if(any)return true;
                if(t[l]>reach)continue;
                if((t[l]*slack>=h.t&&h.t<1e29f)||a[l]>t[l]*slack){h=start;return walk(o,d,inv,h);}
                h.t=t[l];h.u=u[l];h.v=v[l];h.tri=i;found=true;reach=h.t*slack;
            }
        }
        return found;
    }
};

struct Instance {
    const Mesh* mesh=nullptr;
    V x={1,0,0},y={0,1,0},z={0,0,1},at={};
    bool shade=false;                                     // only its shadow is there: something else draws it
    V in(V p)const{p=p-at;return dir(p);}
    V dir(V d)const{return{dot(x,d),dot(y,d),dot(z,d)};}
    V out(V d)const{return x*d.x+y*d.y+z*d.z;}
    V grown(V d)const{return x*(d.x/dot(x,x))+y*(d.y/dot(y,y))+z*(d.z/dot(z,z));}   // the same for one that has been made larger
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
            if(!all[i].shade&&all[i].mesh->cast<false>(all[i].in(o),all[i].dir(d),h)){h.inst=i;found=true;}
        return found;
    }
    bool blocked(V o,V d,float far)const{
        for(auto& i:all){
            if(i.mesh->clear)continue;
            V p=i.in(o);if(i.mesh->beyond(p,far))continue;
            Hit h;h.t=far;if(i.mesh->cast<true>(p,i.dir(d),h))return true;
        }
        return false;
    }
};

// Value noise in three dimensions, sliced from the immutable 2D table.
inline float noise3(V p){
    int i=int(floorf(p.z));
    return mix(field.n(p.x+71*i,p.y+103*i),field.n(p.x+71*(i+1),p.y+103*(i+1)),smooth(p.z-i));
}
inline float fbm3(V p,int octaves=4){
    // Both slices of up to four octaves are independent, so they share lanes.
    F8 x={},y={};float w[4];
    octaves=min(octaves,4);
    for(int k=0;k<octaves;k++){
        int i=int(floorf(p.z));w[k]=smooth(p.z-i);
        x[2*k]=p.x+71*i;y[2*k]=p.y+103*i;x[2*k+1]=p.x+71*(i+1);y[2*k+1]=p.y+103*(i+1);
        p=p*2.03f+V{13.7f,5.1f,9.2f};
    }
    F8 v=Noise::n8(x,y);
    float a=0,b=.5f;
    for(int k=0;k<octaves;k++,b*=.53f)a+=b*mix(v[2*k],v[2*k+1],w[k]);
    return a;
}
// Three octaves at four points at once.
struct Four {float at[4];};
inline Four fbm3(V p,V q,V r,V s){
    F8 x={p.x,q.x,r.x,s.x,p.x,q.x,r.x,s.x},y={p.y,q.y,r.y,s.y,p.y,q.y,r.y,s.y},z={p.z,q.z,r.z,s.z,p.z,q.z,r.z,s.z};
    F4 a={};float b=.5f;
    for(int k=0;k<3;k++,b*=.53f){
        const I8 slice=floor8(z);F8 f=z-__builtin_convertvector(slice,F8);f=f*f*(3-2*f);
        const I8 i=slice+I8{0,0,0,0,1,1,1,1};
        const F8 v=Noise::n8(x+__builtin_convertvector(71*i,F8),y+__builtin_convertvector(103*i,F8));
        F4 lo,hi,w;memcpy(&lo,&v,16);memcpy(&hi,(const char*)&v+16,16);memcpy(&w,&f,16);
        a+=b*(lo+(hi-lo)*w);
        x=x*2.03f+13.7f;y=y*2.03f+5.1f;z=z*2.03f+9.2f;
    }
    return {{a[0],a[1],a[2],a[3]}};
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
