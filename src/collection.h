#pragma once
#include "fabric.h"
#include <sstream>
namespace Wardrobe {
// Fitted pieces use the same pose, units and dual-quaternion skinning as the clothes.
struct Collection {
    static constexpr uint32_t tag=0x58000000;
    struct Item {
        Piece piece;
        unsigned role;
        std::array<unsigned char,64*64*3> rgb;
    };
    vector<Item> items;
    bool body=false,wig=false;
    static std::string path(const std::string& name){
        if(name.empty()||name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos)
            throw std::runtime_error("Invalid collection name: "+name);
        return "local-assets/splicers/"+name;
    }
    explicit Collection(const std::string& names){
        std::istringstream list(names);
        for(std::string token;std::getline(list,token,'+');){
            auto split=token.find('@');std::string name=token.substr(0,split);
            std::ifstream in(path(name)+".kit",std::ios::binary);
            const auto bad=[&](){throw std::runtime_error("Missing or damaged wardrobe item: "+name);};
            auto read=[&](auto& a){
                if(!in.read(reinterpret_cast<char*>(a.data()),a.size()*sizeof(a[0])))bad();
            };
            std::array<uint32_t,5> h;read(h);
            auto [magic,n,t,j,role]=h;
            if(memcmp(h.data(),"SSK1",4)||!n||n>20000||!t||t>40000||!j||j>69||role>2||items.size()>=255)bad();
            if(role==1&&body)throw std::runtime_error("Choose one body per look");
            body|=role==1;
            wig|=name=="Wig_BJ_ShortHair"||name.find("LP_LS_Hair")==0;
            items.emplace_back();Item& it=items.back();it.role=role;
            auto& p=it.piece;
            for(unsigned i=0;i<j;i++){int bone=in.get();if(bone<0||bone>=69)bad();p.bones.push_back(bone);}
            p.p.resize(n);p.uv.resize(n);p.face.resize(t);p.w.resize(n*j);
            read(p.p);read(p.uv);read(p.face);read(p.w);read(it.rgb);
            if(in.peek()!=EOF)bad();
            for(auto f:p.face)for(auto i:f)if(i>=n)bad();
            if(split!=std::string::npos){
                std::ifstream map(path(token.substr(split+1))+".rgb",std::ios::binary);
                if(!map.read((char*)it.rgb.data(),it.rgb.size())||map.peek()!=EOF)bad();
            }
        }
    }
    void put(Builder& b,const Look& l,const Pose& given)const{
        if(items.empty())return;
        const auto was=b.id;const Mat mat=b.mat;b.mat=STONE;
        const Pose pose=body?given:own(l,given);
        Pose rest{};for(auto& t:rest)t={Quat{1,{}},{}};
        for(size_t i=0;i<items.size();i++){
            const auto& it=items[i];const Piece& c=it.piece;
            auto o=lay(l,c,it.role==2?rest:pose,false);
            if(!body&&l.her&&c.bones.size()==1&&c.bones.front()==68)
                for(auto& p:o.p)p+=pose[68].q.rotate({0,-NECK*l.scale(),0});
            b.id=tag|uint32_t(i);
            for(auto [a,d,e]:c.face)b.smoothTri(o.p[a],o.p[d],o.p[e],o.n[a],o.n[d],o.n[e],c.uv[a],c.uv[d],c.uv[e]);
        }
        b.id=was;b.mat=mat;
    }
    Stuff sample(const Mesh::Skin& k,float u,float v,V ray)const{
        const auto& map=items[k.id&255].rgb;
        const P q=k.uv[0]*(1-u-v)+k.uv[1]*u+k.uv[2]*v;
        const float x=q.x*64-.5f,y=q.y*64-.5f;
        const int a=int(floorf(x)),b=int(floorf(y));
        auto at=[&](int i,int j){
            const auto* p=&map[3*((i&63)+64*(j&63))];
            V c=V{float(p[0]),float(p[1]),float(p[2])}*(1.f/255);
            return c*c;
        };
        Stuff s{};s.ink=mix(mix(at(a,b),at(a+1,b),x-a),mix(at(a,b+1),at(a+1,b+1),x-a),y-b);
        s.n=norm(k.n[0]*(1-u-v)+k.n[1]*u+k.n[2]*v);
        if(dot(s.n,ray)>0)s.n=s.n*-1;
        s.rough=.62f;return s;
    }
};
}
