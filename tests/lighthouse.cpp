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
// At each note one panel of the six-sided optic faces the lens square on.
static void panels(){
    const float step=PI/3;
    for(float onset:{6.75f,7.5f,9.f}){
        Cut cut(int(roundf(onset*FPS)));
        float off=(cut.spin()-cut.yaw)/step;
        assert(fabsf(off-roundf(off))<.02f);
        assert(cut.flash>.79f);
    }
}
int main(){
    for(int frame:{41,240,985,1489})repeatable(frame);
    panels();
    puts("Lighthouse and optic timing hold.");
    return 0;
}
