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
