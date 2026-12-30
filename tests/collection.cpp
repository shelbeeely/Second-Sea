#include "collection.h"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace Wardrobe;
static void check(const Collection& kit,const Look& look,const Pose& pose){
    Mesh m;Builder b(m);kit.put(b,look,pose);
    assert(!m.face.empty());
    for(auto& f:m.face)assert(std::isfinite(dot(f.e,f.e)+dot(f.f,f.f)));
    for(auto& k:m.skin)assert((k.id>>24)==(Collection::tag>>24));
}
template<class F> void reject(F f){
    try{f();}catch(const std::runtime_error&){return;}
    assert(false);
}
int main(){
    for(int i=0;i<2*Closet::LOOKS;i++)assert(closet().looks[i].face==i%Closet::LOOKS);   // a splicer is the same person
    const auto motion=Jack::rig().transforms(Jack::Motion::Travel,1);
    int props=0,garments=0,fits=0;
    for(const auto& file:std::filesystem::directory_iterator("local-assets/splicers")){
        if(file.path().extension()!=".kit")continue;
        std::string name=file.path().stem().string();
        if(name.rfind("outfit-",0)==0)name[6]=':';
        else{
            std::ifstream in(file.path(),std::ios::binary);
            in.seekg(16);
            if(in.get()==1){reject([&]{Collection old(name);});continue;}
        }
        Collection kit(name);
        const auto& c=kit.items.front().piece;
        for(size_t i=0;i<c.p.size();i++){
            float total=0;
            for(size_t j=0;j<c.bones.size();j++)total+=c.w[i*c.bones.size()+j];
            assert(fabs(total-1)<.001f);
        }
        if(kit.outfit.empty()){
            props++;
            for(bool her:{false,true}){Look l;l.her=her;check(kit,l,motion);}
            continue;
        }
        garments++;
        for(auto p:c.p)assert(p.y<6.85f);
        for(const Look& l:closet().looks){
            if(l.her!=(Collection::group(kit.outfit)=="women")){
                reject([&]{kit.validate(l);});continue;
            }
            fits++;check(kit,l,motion);
            for(auto clip:{Jack::Motion::Travel,Jack::Motion::Stand,Jack::Motion::Recovery}){
                const auto posed=lay(l,c,own(l,Jack::rig().transforms(clip,1)),false);
                for(auto f:c.face)for(int j=0;j<3;j++){
                    auto a=f[j],b=f[(j+1)%3];
                    assert(far(posed.p[a],posed.p[b])-far(c.p[a],c.p[b])*l.scale()<1);
                }
            }
        }
    }
    assert(props==48&&garments==7&&fits==70);
    for(std::string name:{"hook","machete","pipe","scalpel","pistol","smg","wrench","flashlight","bottle"}){
        Collection pair("left:"+name+"+right:"+name);
        assert(pair.items[0].piece.bones.front()==20&&pair.items[1].piece.bones.front()==46);
        for(bool her:{false,true}){Look l;l.her=her;check(pair,l,motion);}
    }
    Pose rest{};for(auto& t:rest)t={Quat{1,{}},{}};
    const auto held=Collection("left:hook").grasp(rest);
    assert(held[20].q.w==1&&held[27].q.w<.9f&&held[53].q.w==1);
    reject([]{Collection bad("left:hook+left:wrench");});
    reject([]{Collection bad("outfit:lady+outfit:jane");});
    std::cout<<fits<<" clean and spliced fits, "<<props<<" accessories and props, nine handheld pairs\n";
}
