#include "collection.h"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace Wardrobe;
int main(){
    int count=0,bodies=0;
    const auto motion=Jack::rig().transforms(Jack::Motion::Travel,1);
    for(const auto& file:std::filesystem::directory_iterator("local-assets/splicers")){
        if(file.path().extension()!=".kit")continue;
        Collection kit(file.path().stem().string());++count;bodies+=kit.body;
        const auto& c=kit.items.front().piece;
        for(size_t i=0;i<c.p.size();i++){
            float total=0;
            for(size_t j=0;j<c.bones.size();j++)total+=c.w[i*c.bones.size()+j];
            assert(fabs(total-1)<.001);
        }
        // Catch sleeve vertices pulled across the chest in the swim.
        if(kit.body)for(auto clip:{Jack::Motion::Travel,Jack::Motion::Stand,Jack::Motion::Recovery}){
            Look look;
            const auto posed=lay(look,c,Jack::rig().transforms(clip,1),false);
            for(auto face:c.face)for(int k=0;k<3;k++){
                auto i=face[k],j=face[(k+1)%3];
                assert(far(posed.p[i],posed.p[j])-far(c.p[i],c.p[j])<1.f);
            }
        }
        for(bool her:{false,true}){
            Look look;look.her=her;Mesh m;Builder b(m);kit.put(b,look,motion);
            assert(!m.face.empty());
            for(auto& f:m.face)assert(std::isfinite(dot(f.e,f.e)+dot(f.f,f.f)));
            for(auto& k:m.skin)assert(k.id==Collection::tag);
        }
    }
    assert(count==55&&bodies==7);
    Collection test("lady@Characters-LS_Red_Body_DIFF+RabbitMask");
    assert(test.body&&test.items.size()==2);
    std::cout<<count<<" entries tested on both frames\n";
}
