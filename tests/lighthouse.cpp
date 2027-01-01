#include "abyss.h"
#include "lighthouse.h"
#include <cassert>
#include <cmath>
// The tower is a pure function of the frame number and immutable geometry, so
// tracing it twice has to give identical pixels.
static void repeatable(int frame){
    Plate first(frame,320,"build/cache"),second(frame,320,"build/cache");
    first.lighthouse();second.lighthouse();
    size_t lit=0;
    for(size_t i=0;i<first.img.size();i++){
        const V a=first.img[i],b=second.img[i];
        assert(std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z));
        assert(a.x==b.x&&a.y==b.y&&a.z==b.z);
        if(a.x+a.y+a.z>1e-5f)++lit;
    }
    assert(lit>100);
}
// At each note one of the six bull's-eyes faces the lens square on.
static void panels(){
    const float step=PI/3;
    for(float onset:{6.75f,7.5f,9.f}){
        Cut cut(int(roundf(onset*FPS)));
        float off=(cut.spin()-cut.yaw)/step;
        assert(fabsf(off-roundf(off))<.02f);
        assert(cut.flash>.79f);
    }
}
// The lens is a ball with round bull's-eyes. Facing the lens, a lit one is the same
// all the way round at any distance from its middle, so it has no straight edge, and
// nowhere on the ball, however it is turned, is there a seam between two of them.
static void round(){
    const Scene none;Rig g;g.lamp=1;                                  // no sky: only the lamp's own light
    const Shader shader{none,g,1};
    auto glass=[&](V n,float turn){return shader.glassPanel(n,V{sinf(turn),0,-cosf(turn)},.01f);};
    float middle=0;
    for(float r=.02f;r<1.2f;r+=.02f){
        float least=1e9f,most=0;
        for(int i=0;i<72;i++){
            const float a=TAU*i/72;const float v=glass({sinf(r)*cosf(a),sinf(r)*sinf(a),cosf(r)},0).y;
            least=min(least,v);most=max(most,v);
        }
        if(r<.03f)middle=least;
        assert(most-least<.02f*middle);
        assert(r<.95f||most<.08f*middle);                              // and it ends well inside the ball
    }
    for(int turn=0;turn<12;turn++){                                    // to a neighbour's place and half way back
        float before=0,step=0;
        for(int i=0;i<=40000;i++){
            const float a=(i/40000.f-.5f)*PI;const float v=glass({sinf(a),0,cosf(a)},turn*PI/36).y;
            if(i)step=max(step,fabsf(v-before));
            before=v;
        }
        assert(step<.05f*middle);
    }
}
// From nearer there is more to see in stone, but it is as bright as before, and no layer comes in at once.
static void layers(){
    for(auto kind:{Stone::BLOCK,Stone::ROCK,Stone::ICE,Stone::CRUST,Stone::SAND}){
        float was=0;vector<float> before;
        for(float px=.6f;px>.0008f;px*=.84f){
            RNG r{5};const int n=20000;float mean=0,more=0,step=0;vector<float> now;
            for(int i=0;i<n;i++){const V q{r(-80,80),r(-300,0),r(-80,80)};const auto f=Stone{kind,px,1e3f,uint32_t(i)}.face(q,{0,0,1});assert(std::isfinite(f.ink+f.tilt.x+f.tilt.y+f.tilt.z)&&f.ink>0);mean+=f.ink/n;more+=sq(f.ink-1)/n;now.push_back(f.ink);}
            if(!before.empty())for(int i=0;i<n;i++)step+=fabsf(now[i]-before[i])/n;
            assert(fabsf(mean-1)<.02f);assert(more>=was-.002f);assert(step<.08f);was=more;before=now;
        }
        assert(was>(kind==Stone::ICE?.0002f:.01f));
    }
}
int main(){
    layers();
    for(int frame:{761,240,985,1489})repeatable(frame);
    panels();round();
    puts("Lighthouse and optic timing hold.");
    return 0;
}
