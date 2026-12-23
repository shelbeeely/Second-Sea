#include "solid.h"
#include <cassert>
// The renderer does its arithmetic eight lanes at a time and walks an eight-way
// tree. Both must give exactly what the plain version of the same thing gives.
static bool same(float a,float b){return !memcmp(&a,&b,4);}

static void fields(){
    // The fine lattice, rebuilt as a table and read the ordinary way.
    static float table[1024*1024];
    for(int i=0;i<1024*1024;i++)table[i]=rnd(Noise::SEED+i)*2-1;
    RNG r{17};
    for(int k=0;k<200000;k++){
        F8 x,y;for(int i=0;i<8;i++){x[i]=r(-3000,3000);y[i]=r(-3000,3000);}
        const F8 fine=Noise::n8(x,y),broad=field.f8(x,y);
        for(int i=0;i<8;i++){
            assert(same(fine[i],Noise::at(table,x[i],y[i],true)));
            assert(same(fine[i],Noise::n(x[i],y[i])));
            assert(same(broad[i],field.f(x[i],y[i])));
        }
    }
    for(int k=0;k<50000;k++){
        V p[4];for(V& q:p)q={r(-900,900),r(-900,900),r(-900,900)};
        const Four four=fbm3(p[0],p[1],p[2],p[3]);
        for(int i=0;i<4;i++){
            float a=0,b=.5f;V q=p[i];
            for(int o=0;o<3;o++,b*=.53f){a+=b*noise3(q);q=q*2.03f+V{13.7f,5.1f,9.2f};}
            assert(same(four.at[i],a)&&same(fbm3(p[i],3),a));
        }
    }
}
static void exponential(){
    // Within one unit in the last place of the C library, from 1 to underflow.
    int off=0;
    for(int k=0;k<400000;k++){
        F8 x;for(int i=0;i<8;i++)x[i]=-105.f*(k*8+i)/3200000;
        const F8 y=exp8(x);
        for(int i=0;i<8;i++){
            float e=expf(x[i]);if(same(e,y[i]))continue;
            off++;assert(y[i]==std::nextafter(e,0.f)||y[i]==std::nextafter(e,1.f));
        }
    }
    assert(off<100);
}
static void rays(){
    const struct {const char* name;const Mesh& mesh;} all[]={{"tower",world().tower},{"rock",world().rock},
        {"optic",world().lens},{"bathysphere",world().pod},{"city",town().city},{"spire",town().spire}};
    for(auto& [name,m]:all){
        for(auto& f:m.face)for(V v:{f.a,f.e,f.f})assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));
        const V lo=m.node[0].lo,hi=m.node[0].hi;int hits=0,wrong=0;
        #pragma omp parallel for reduction(+:hits,wrong)
        for(int i=0;i<60000;i++){
            RNG r{uint32_t(i)*97+5};
            V o={r(lo.x,hi.x),r(lo.y,hi.y),r(lo.z,hi.z)},to={r(lo.x,hi.x),r(lo.y,hi.y),r(lo.z,hi.z)},d=norm(to-o);
            Hit a,b;const bool x=m.cast<false>(o,d,a),y=m.walk(o,d,Mesh::reciprocal(d),b);
            hits+=y;wrong+=x!=y||(y&&(!same(a.t,b.t)||a.tri!=b.tri||!same(a.u,b.u)||!same(a.v,b.v)));
            // A shadow ray is blocked if anything solid stands in the way.
            float far=r(1,400);bool solid=false;Hit c;c.t=far;
            if(y&&b.t<far){Mat t=m.skin[b.tri].mat;solid=t!=PANE&&t!=LENS&&t!=FLAME;}
            const bool stopped=m.cast<true>(o,d,c);
            wrong+=(solid&&!stopped)||(stopped&&!(y&&b.t<far));
            // Out of reach means exactly that.
            V away=o+(hi-lo)*r(-2,2);Hit e;e.t=far;
            wrong+=m.beyond(away,far)&&m.cast<true>(away,d,e);
        }
        printf("%s: %zu triangles, %d of 60000 rays hit, %d wrong\n",name,m.face.size(),hits,wrong);
        assert(hits>5000&&!wrong);
    }
}
int main(){
    fields();exponential();rays();
    puts("Eight lanes agree with one.");
    return 0;
}
