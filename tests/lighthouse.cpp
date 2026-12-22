#include "architecture.h"
#include <cassert>
#include <cmath>

// The architecture pass is a pure function of the frame state and immutable
// noise fields. Rendering the same shot twice must produce identical pixels.
int main(){
    Plate first(41,320,"build/cache");
    Plate second(41,320,"build/cache");
    first.crown();
    second.crown();
    first.architecture();
    second.architecture();
    size_t lit=0;
    for(size_t i=0;i<first.img.size();i++){
        const V a=first.img[i],b=second.img[i];
        assert(std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z));
        assert(a.x==b.x&&a.y==b.y&&a.z==b.z);
        if(a.x+a.y+a.z>1e-5f)++lit;
    }
    assert(lit>100);
    return 0;
}
