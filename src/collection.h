#pragma once
#include "fabric.h"
#include <sstream>
namespace Wardrobe {
// Fitted pieces use the same pose, units and dual-quaternion skinning as the clothes.
struct Collection {
    static constexpr uint32_t tag=0x58000000;
    using Map=std::array<unsigned char,64*64*3>;
    struct Fabric {const char *normal,*spec;Scan::Id scan;int kind;bool skirt;};
    const Fabric& fabric()const{
        static const std::map<std::string,Fabric> table={
            {"breadwinner",{"breadwinner_NORM","breadwinner_COLOR_SPEC",Scan::HERRINGBONE,WOOL,false}},
            {"cohen",{"Cohen_Normal","Cohen_Specular",Scan::GABARDINE,WOOL,false}},
            {"grossman",{"Doc02_NORM","Doc_SPEC",Scan::POPLIN,COTTON,true}},
            {"toasty",{"Toasty_NORM","Toasty_SPEC",Scan::GABARDINE,WOOL,false}},
            {"jane",{"BabyJane_NORM","BabyJane_SPEC",Scan::CREPE,SATIN,true}},
            {"lady",{"LS_Body_NORM","LS_Body_SPEC",Scan::CREPE,SATIN,true}},
            {"rosebud",{"ROSEBUD_NORMALS","ROSEBUD_SPEC",Scan::DENIMS,DENIM,false}}
        };
        return table.at(outfit);
    }
    Map relief{},shine{};
    struct Item {
        Piece piece;
        unsigned role;
        std::array<unsigned char,64*64*3> rgb;
    };
    vector<Item> items;
    const Piece* garment()const{
        for(auto& it:items)if(it.role==4)return &it.piece;
        return nullptr;
    }
    // Correct the game-local pivots in the original SSK1 catalog before posing.
    static void fitHead(Piece& c,const std::string& name){
        for(auto& p:c.p){
            if(name=="LP_LS_Hair"||name=="LS_NurseHat"||name=="LS_Hat"){
                p={-p.x,p.y+(name=="LS_NurseHat"?.31f:-.10f),-p.z-.65f};
            }else if(name=="Rosebud_Goggles"){
                p={-p.x,7.23f-(p.z-.32f),p.y-7.3f+.22f};
            }else if(name=="Wig_BJ_ShortHair"){
                p.y+=.21f;p.z-=.04f;
            }else if(name=="RabbitMask"){
                p.y-=.33f;p.z-=.17f;
            }else if(name=="SpiderMask"){
                p.y-=.45f;p.z+=.11f;
            }else if(name=="CatMask"){
                p.y+=.12f;p.z+=.09f;
            }else if(name=="ButterflyMask"){
                p.y-=.1f;p.z-=.08f;
            }else if(name=="FishMask"||name=="OwlMask"||name=="BirdMask"){
                p.y-=.16f;p.z+=.06f;
            }
        }
    }
    bool wig=false;
    std::string outfit;
    static const std::map<std::string,vector<std::string>>& outfits(){
        static const std::map<std::string,vector<std::string>> groups={
            {"women",{"jane","lady","rosebud"}},
            {"men",{"breadwinner","grossman","toasty","cohen"}}
        };
        return groups;
    }
    static std::string group(const std::string& name){
        for(const auto& pair:outfits())
            if(std::find(pair.second.begin(),pair.second.end(),name)!=pair.second.end())return pair.first;
        throw std::runtime_error("Unknown character: "+name);
    }
    // own() places the joint pivots for each hand. Override only the
    // occupied fingers, preserving the clip's wrist and free-hand animation.
    Pose grasp(Pose p)const{
        for(const auto& it:items)if(it.role==3){
            const int palm=it.piece.bones.front();
            for(int finger=0;finger<5;finger++)for(int joint=0;joint<4;joint++){
                constexpr float curl[]={0,.96f,1.94f,2.42f};
                float half=curl[joint]*(palm==20?-.5f:.5f);
                if(!finger)half*=-.19f;
                p[palm+1+4*finger+joint].q=p[palm].q*Quat{cosf(half),{0,0,sinf(half)}};
            }
        }
        return p;
    }
    V grip(const Look& l,int bone)const{
        const float side=bone==20?1.f:-1.f;
        return {side*(l.her?3.25f:3.61f),-1.26f,.65f};
    }
    static std::string path(const std::string& name){
        if(name.empty()||name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos)
            throw std::runtime_error("Invalid collection name: "+name);
        return "local-assets/splicers/"+name;
    }
    void validate(const Look& l)const{
        if(!outfit.empty()&&group(outfit)!=(l.her?"women":"men"))
            throw std::runtime_error("Choose a "+group(outfit)+" wardrobe look for "+outfit);
    }
    explicit Collection(const std::string& names){

        std::istringstream list(names);bool occupied[2]={};
        for(std::string token;std::getline(list,token,'+');){
            auto split=token.find('@');std::string name=token.substr(0,split);
            const bool clothes=name.rfind("outfit:",0)==0;
            if(clothes)name.erase(0,7);
            const bool left=name.rfind("left:",0)==0,right=name.rfind("right:",0)==0;
            if(left||right){
                if(occupied[right])throw std::runtime_error("Two items in one hand");
                occupied[right]=true;
                name.erase(0,left?5:6);
            }
            const auto file=path(clothes?"outfit-"+name:name);
            std::ifstream in((left||right?"local-assets/handheld/"+name:file)+".kit",std::ios::binary);
            const auto bad=[&](){throw std::runtime_error("Missing or damaged wardrobe item: "+name);};
            auto read=[&](auto& a){
                if(!in.read(reinterpret_cast<char*>(a.data()),a.size()*sizeof(a[0])))bad();
            };
            std::array<uint32_t,5> h;read(h);
            auto [magic,n,t,j,role]=h;
            if(memcmp(h.data(),"SSK1",4)||!n||n>20000||!t||t>40000||!j||j>69||role==1||role>4||(role==3)!=(left||right)||items.size()>=255)bad();
            if(clothes!=(role==4))throw std::runtime_error("Select clothing with outfit:NAME");
            if(clothes){
                if(!outfit.empty())throw std::runtime_error("Choose one outfit");
                group(name);outfit=name;
                auto channel=[&](const char* id,Map& m){
                    std::ifstream f(path(std::string("Characters-")+id)+".rgb",std::ios::binary);
                    if(!f.read((char*)m.data(),m.size())||f.peek()!=EOF)bad();
                };
                channel(fabric().normal,relief);channel(fabric().spec,shine);
            }
            wig|=name=="Wig_BJ_ShortHair"||name.find("LP_LS_Hair")==0;
            items.emplace_back();Item& it=items.back();it.role=role;
            auto& p=it.piece;
            for(unsigned i=0;i<j;i++){int bone=in.get();if(bone<0||bone>=69)bad();p.bones.push_back(bone);}
            p.p.resize(n);p.uv.resize(n);p.face.resize(t);p.w.resize(n*j);
            read(p.p);read(p.uv);read(p.face);read(p.w);read(it.rgb);
            if(in.peek()!=EOF)bad();
            if(role==3){
                if(j!=1||p.bones[0]!=20)bad();
                p.bones[0]=left?20:46;
                // Cant the grip out from the leg. Mirror the right side, including winding.
                for(auto& v:p.p){
                    const float x=.94f*v.x+.342f*v.z,z=.94f*v.z-.342f*v.x;
                    v={left?x:-x,.94f*v.y-.342f*z,.342f*v.y+.94f*z};
                }
                if(right)for(auto& tri:p.face)std::swap(tri[1],tri[2]);
            }else fitHead(p,name.substr(0,name.find("--")));
            for(auto f:p.face)for(auto i:f)if(i>=n)bad();
            if(split!=std::string::npos){
                std::ifstream map(path(token.substr(split+1))+".rgb",std::ios::binary);
                if(!map.read((char*)it.rgb.data(),it.rgb.size())||map.peek()!=EOF)bad();
            }
        }
    }
    void put(Builder& b,const Look& l,const Pose& given,const vector<V>& shift={})const{
        if(items.empty())return;
        const auto was=b.id;const Mat mat=b.mat;b.mat=STONE;
        validate(l);
        const Pose pose=own(l,given);
        Pose rest{};for(auto& t:rest)t={Quat{1,{}},{}};
        for(size_t i=0;i<items.size();i++){
            const auto& it=items[i];const Piece& c=it.piece;
            auto o=lay(l,c,it.role==2?rest:pose,false,it.role==4?&shift:nullptr);
            if(it.role==3){
                const int bone=c.bones.front();
                const V offset=pose[bone].q.rotate(grip(l,bone))*l.scale();
                for(auto& v:o.p)v+=offset;
            }
            if(l.her&&c.bones.size()==1&&c.bones.front()==68)
                for(auto& p:o.p)p+=pose[68].q.rotate({0,-NECK*l.scale(),0});
            b.id=tag|uint32_t(i);
            for(auto [a,d,e]:c.face)b.smoothTri(o.p[a],o.p[d],o.p[e],o.n[a],o.n[d],o.n[e],c.uv[a],c.uv[d],c.uv[e]);
        }
        b.id=was;b.mat=mat;
    }
    Stuff sample(const Mesh::Skin& k,const Mesh::Face& face,float u,float v,V ray,float px)const{
        const auto& it=items[k.id&255];
        const P q=k.uv[0]*(1-u-v)+k.uv[1]*u+k.uv[2]*v;
        const float x=q.x*64-.5f,y=q.y*64-.5f;
        const int a=int(floorf(x)),b=int(floorf(y));
        auto at=[](const Map& map,int i,int j){
            const auto* p=&map[3*((i&63)+64*(j&63))];
            return V{float(p[0]),float(p[1]),float(p[2])}*(1.f/255);
        };
        auto linear=[&](const Map& m){
            return mix(mix(at(m,a,b),at(m,a+1,b),x-a),mix(at(m,a,b+1),at(m,a+1,b+1),x-a),y-b);
        };
        Stuff s{};V dye=linear(it.rgb);s.ink=dye*dye;
        s.n=norm(k.n[0]*(1-u-v)+k.n[1]*u+k.n[2]*v);
        if(dot(s.n,ray)>0)s.n=s.n*-1;
        s.rough=.62f;
        if(it.role!=4)return s;
        const auto& mat=fabric();
        const P e=k.uv[1]-k.uv[0],g=k.uv[2]-k.uv[0];
        const float det=e.x*g.y-e.y*g.x;
        if(fabsf(det)<1e-10f)return s;
        V T=(face.e*g.y-face.f*e.y)/det,B=(face.f*e.x-face.e*g.x)/det;
        T=T-s.n*dot(T,s.n);B=B-s.n*dot(B,s.n);
        if(dot(T,T)<1e-10f||dot(B,B)<1e-10f)return s;
        T=norm(T);B=norm(B);
        px/=max(.25f,fabsf(dot(s.n,ray)));
        const auto& tile=Scan::tile(mat.scan);
        const auto h=tile(q*36.f,px);
        // Resolve dye boundaries with a bounded cubic filter up close.
        // Clamp each channel to the central cell to keep light rims off dark seams.
        const float close=clamp(1-px*64/36);
        if(close>0){
            auto cubic=[](V a,V b,V c,V d,float t){
                V value=b+((c-a)+((a*2-b*5+c*4-d)+(b*3-a-c*3+d)*t)*t)*(.5f*t);
                auto bound=[](float x,float y,float z){return clamp(x,min(y,z),max(y,z));};
                return V{bound(value.x,b.x,c.x),bound(value.y,b.y,c.y),bound(value.z,b.z,c.z)};
            };
            auto row=[&](int j){
                return cubic(at(it.rgb,a-1,j),at(it.rgb,a,j),at(it.rgb,a+1,j),at(it.rgb,a+2,j),x-a);
            };
            dye=mix(dye,cubic(row(b-1),row(b),row(b+1),row(b+2),y-b),close);
            s.ink=dye*dye;
        }
        const V n=linear(relief);
        const float spec=clamp(luma(linear(shine)));
        // Source maps use a downward green axis. Add the filtered thread slopes.
        s.n=norm(s.n+T*((2*n.x-1)*.75f-h.x)+B*((1-2*n.y)*.75f-h.y));
        if(dot(s.n,ray)>-.02f)s.n=norm(s.n-ray*(dot(s.n,ray)+.02f));
        s.ink=s.ink*h.light;
        s.rough=clamp(sqrtf(sq(tile.rough)+h.spread)+.06f-.34f*spec,.26f,.92f);
        s.mirror=V{1,1,1}*(.023f+.042f*spec);
        s.fuzz=mat.kind==WOOL?.65f:.22f;
        if(mat.kind==SATIN){s.along=norm(B-s.n*dot(B,s.n));s.stretch=.4f;}
        return s;
    }
};
}
