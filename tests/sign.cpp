#include "abyss.h"
#include "pipeline.h"
#include <cassert>
#include <cmath>
// The owner's sign: how it is cast, how it is hauled up and where it hangs.
// Nothing here says the title is good. It says it is whole, on time and in frame.
static void cast(){
    const Sign& s=sign();const Sign::Level& relief=s.relief[0];
    assert(s.glyph.size()==9);                                      // S E C O N D, S E A
    size_t brass=0,patina=0,metal=0;
    for(int j=1;j<Sign::H-1;j++)for(int i=1;i<Sign::W-1;i++){
        const size_t id=size_t(j)*Sign::W+i;const F4 g=relief.p[id],a=s.paint[0].p[id],f=s.finish[0].p[id];
        for(int k=0;k<4;k++)assert(std::isfinite(g[k])&&std::isfinite(a[k])&&std::isfinite(f[k])&&a[k]>=0&&a[k]<=1.001f&&f[k]>=0&&f[k]<=1.001f);
        // Well inside a letter every neighbour is inside too. A scanline that
        // slips through the seam of an outline breaks this.
        if(g[0]<-2.5f){
            metal++;
            for(size_t n:{id-1,id+1,id-Sign::W,id+Sign::W})assert(relief.p[n][0]<0);
            if(a[3]>.8f&&a[0]>a[2]*1.4f)brass++;
            if(a[3]<.5f&&a[1]>a[0]*1.15f)patina++;
        }
    }
    assert(metal>200000&&brass>metal/8&&patina>metal/8);            // both metals of the original are there
    // Letters keep their gaps, and the words are farther apart than the letters.
    float widest=0,prev=s.glyph[0].hi.x;
    for(size_t k=1;k<9;k++){const float gap=s.glyph[k].lo.x-prev;prev=s.glyph[k].hi.x;if(k==6)widest=gap;else assert(gap>2&&gap<30);}
    assert(widest>45);
    for(const Sign::Lip& a:s.lips)assert(a.x>Sign::X0&&a.x<-Sign::X0&&a.y>-80&&a.y<80);
    assert(s.lips.size()>60&&s.lips.size()<400);
}
// Every smaller copy of the maps is read inside its own table, the last of them,
// a single row, too: a reading never leaves the range of what the copy holds.
static void copies(){
    const Sign& s=sign();
    for(const Sign::Maps* maps:{&s.relief,&s.paint,&s.finish})for(const Sign::Level& a:*maps){
        assert(a.w>0&&a.h>0&&a.p.size()==size_t(a.w)*a.h);
        F4 lo=a.p[0],hi=a.p[0];for(const F4& q:a.p)for(int k=0;k<4;k++){lo[k]=min(lo[k],q[k]);hi[k]=max(hi[k],q[k]);}
        for(float u:{-1.f,0.f,.31f,.5f,.99f,1.f,2.f})for(float v:{-1.f,0.f,.27f,.5f,.99f,1.f,2.f}){
            const F4 q=Sign::tap(a,u,v);for(int k=0;k<4;k++){const float slack=1e-3f+.002f*(hi[k]-lo[k]);assert(q[k]>=lo[k]-slack&&q[k]<=hi[k]+slack);}
        }
    }
    const Sign::Level& last=s.relief.back();assert(last.h==1);
}
// The film opens with the sign still under water. It breaks the surface within the first
// second, S first, and rests before the words are begun. They are done half a second before the cut.
static void haul(){
    typedef Hoist G;const float CUT=G::OPENS+108/float(FPS);
    const float first=G::clears(76,-520),last=G::clears(76,500);
    assert(first>G::OPENS+.1f&&first<last&&last<G::OPENS+1);
    for(float x:{-520.f,500.f})assert(fabsf(G::clears(-69,x)-41.f)<.15f);
    // The water holds it back, then lets go. It swings past its rest and settles.
    assert(G::speed(40.36f)<.6f*G::speed(39.6f)&&G::speed(40.95f)>2*G::speed(40.45f));
    const float rest=G::lift(G::STILL);float top=0;
    for(float t=G::OPENS;t<CUT;t+=1.f/FPS)top=max(top,G::lift(t));
    assert(top>rest+3&&top<rest+12);
    for(float t=G::OPENS+1.f/FPS;t<CUT;t+=1.f/FPS)for(float x:{-560.f,0.f,560.f}){
        const float step=G::rise(x,t)-G::rise(x,t-1.f/FPS);
        assert(step<46&&step>-2.5f);
        if(t>G::STILL+.4f)assert(fabsf(G::rise(x,t)-rest)<4&&fabsf(step)<.4f);
    }
    assert(G::STILL+2.46f/G::BRUSH<CUT-.5f);
}
static void hang(){
    typedef Hoist G;const Sign& s=sign();
    const float level=Crash::LEVEL+11200/G::AWAY,at=level-G::lift(G::STILL)*G::K;
    const float left=G::X+s.glyph[0].lo.x*G::K,right=G::X+s.glyph[8].hi.x*G::K;
    const float top=at-80*G::K,foot=at+74*G::K,high=G::WIDE*216/664;
    printf("The sign hangs at %.0f to %.0f, the words from %.0f to %.0f.\n",top,foot,G::WORDS-high/2,G::WORDS+high/2);
    assert(top>14+10&&left>540&&right<1335-90);                 // under the edge, between the tail and the tower
    assert(G::WORDS-high/2>foot-30&&G::WORDS+high/2<Crash::LEVEL-200);      // the words below it, high over the sea
}
int main(){
    cast();copies();haul();hang();
    puts("The sign is whole, comes up on time and hangs clear.");
    return 0;
}
