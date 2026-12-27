#include "sights.h"
#include <cassert>

// Check the whole rendered assembly against the envelopes in check_district.py.
int main(){
    const float halfWidth[]={35,106,86,128}, top[]={131,63,97,75};
    for(float shift:{0.f,-50.f}){
        Mesh signs[4];
        float base[]={-487,-531,-418,-319};
        for(float &y:base)y+=shift;
        Sights::neon(signs,base);
        Mesh theater[4];
        Sights::neon(theater,base,true);
        theater[3].build();
        const auto &shops=theater[3].node[0];
        assert(abs(shops.lo.y-base[3])<.001f && shops.hi.y<=top[3]);
        assert(shops.lo.x>=-210 && shops.hi.x<=halfWidth[3]);
        assert(shops.lo.z>=-25 && shops.hi.z<=4);
        for(int i=0;i<4;i++){
            signs[i].build();
            const auto &box=signs[i].node[0];
            assert(abs(box.lo.y-base[i])<.001f && box.hi.y<=top[i]);
            assert(box.lo.x>=-halfWidth[i] && box.hi.x<=halfWidth[i]);
            assert(box.lo.z>=-25 && box.hi.z<=4);
        }
    }
    puts("All four sign meshes reach both test foundations and fit the clearance bounds.");
}
