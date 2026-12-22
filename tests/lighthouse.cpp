#include "abyss.h"
#include "lighthouse.h"
#include "type.h"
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
// The title comes only from the pinned face, with every glyph it needs.
static void title(){
    const Font& f=federo();
    for(char ch:std::string("THE SECOND SEA AN UNOFFICIAL FAN FILM"))assert(f.glyph((unsigned char)ch)>0);
    assert(f.glyph(0x4e00)==0);
    Line one("SECOND SEA",{500,200},80,10);
    float lo=1e9f,hi=-1e9f;
    for(auto& c:one.shape)for(P p:c){lo=min(lo,p.x);hi=max(hi,p.x);}
    assert(fabsf((lo+hi)*.5f-500)<8&&hi-lo>300);
    vector<float> mask(1000*300);one.fill(mask,1000,300,1);
    double ink=0;for(float m:mask){assert(m>=0&&m<=1.001f);ink+=m;}
    assert(ink>3000&&ink<40000);
}
int main(){
    for(int frame:{41,240,985})repeatable(frame);
    panels();title();
    puts("Lighthouse, optic timing and title face hold.");
    return 0;
}
