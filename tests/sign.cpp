#include "abyss.h"
#include "title.h"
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
static void haul(){
    typedef Hoist G;
    // It breaks the surface after the last farewell note, S first, is clear of
    // the water before the title chord, and then only breathes. It is never let go.
    const float first=G::clears(76,-520),last=G::clears(76,500);
    assert(first>40.1f&&first<last&&last<40.6f);
    for(float x:{-520.f,500.f})assert(fabsf(G::clears(-69,x)-41.1f)<.12f);
    // The water holds it back, then lets go. It swings past its rest and settles.
    assert(G::speed(40.36f)<.6f*G::speed(39.6f)&&G::speed(40.95f)>2*G::speed(40.45f));
    float top=0;for(int f=int(G::FROM*FPS);f<1008;f++)top=max(top,G::lift(f/float(FPS)));
    assert(top>G::lift(42.02f)+4&&top<G::lift(42.02f)+12);
    for(int f=int(G::FROM*FPS)+1;f<1044;f++)for(float x:{-560.f,0.f,560.f}){
        const float t=f/float(FPS),step=G::rise(x,t)-G::rise(x,t-1.f/FPS);
        assert(step<13&&step>-2.5f);
        if(t>42.4f)assert(fabsf(G::rise(x,t)-G::lift(42.02f))<4&&fabsf(step)<.4f);
    }
    // It stays up until the lens draws back. Then it goes down into the sea again, steadily, and all of it.
    float sunk=0;
    for(int f=1008;f<COUNT-RIDE*FPS;f++){
        const Cut c(f+RIDE*FPS);const float down=G::LOW*c.pull.hung;assert(down>=sunk&&down-sunk<13);sunk=down;
        for(float x:{-560.f,0.f,560.f}){const float y=G::rise(x,f/float(FPS));assert(fabsf(y-G::lift(42.02f))<14);if(f<1060)assert(down==0&&y-80>2);if(c.pull.traced>0)assert(c.pull.hung==1&&y-down+80<0);}
    }
}
static void hang(){
    typedef Hoist G;const Sign& s=sign();
    const float left=G::X+s.glyph[0].lo.x*G::K,right=G::X+s.glyph[8].hi.x*G::K,gap=G::X+(s.glyph[5].hi.x+s.glyph[6].lo.x)*.5f*G::K;
    for(int f=1008;f<=1043;f++){                      // on the clock that leaves the ride out
        const Cut c(f+RIDE*FPS);const float y=G::lift(f/float(FPS)),top=c.horizon+(G::EYE-y-80)*G::K,foot=c.horizon+(G::EYE-y+74)*G::K;
        assert(top>60&&foot<c.horizon+4&&foot<c.line-40);          // in the sky, over the sea it came from
        assert(left>c.lamp.x+100*c.size+40&&right<WIDTH-96);       // clear of the tower and inside the safe area
        assert(fabsf(c.moon.x-gap)<16&&c.moon.y+c.radius<top-6);   // the moon stands over the space between the words, touching neither
    }
}
int main(){
    cast();copies();haul();hang();
    puts("The sign is whole, comes up on time and hangs clear.");
    return 0;
}
