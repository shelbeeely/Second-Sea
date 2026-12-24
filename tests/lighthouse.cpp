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
int main(){
    for(int frame:{761,240,985,1489})repeatable(frame);
    panels();round();
    puts("Lighthouse and optic timing hold.");
    return 0;
}
