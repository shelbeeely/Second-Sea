#pragma once
#include "fabric.h"
#include "dye.h"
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
    Dye artwork;
    struct Item {
        Piece piece;
        unsigned role;
        vector<int> button;
        vector<V> centres;
        // Project each button centre onto the outer panel in bind space.
        // Reuse the barycentric anchor after simulation. The button stays rigid.
        void attach(Laid& o,float scale)const{
            for(size_t j=0;j<centres.size();j++){
                V centre=centres[j],anchor{},out{};
                float top=-1e6f;
                for(auto f:piece.face){
                    if(button[f[0]]>=0)continue;
                    V a=piece.p[f[0]],e=piece.p[f[1]]-a,g=piece.p[f[2]]-a,r=centre-a;
                    float det=e.x*g.y-e.y*g.x;
                    if(fabsf(det)<1e-7f)continue;
                    float u=(r.x*g.y-r.y*g.x)/det,v=(e.x*r.y-e.y*r.x)/det;
                    if(u<0||v<0||u+v>1)continue;
                    float z=a.z+u*e.z+v*g.z;
                    if(z<centre.z-.35f||z<=top)continue;
                    V b=o.p[f[0]],x=o.p[f[1]]-b,y=o.p[f[2]]-b;
                    V n=cross(x,y);
                    if(dot(n,n)<1e-12f)continue;
                    top=z;anchor=b+x*u+y*v;out=norm(n)*(det<0?-1.f:1.f);
                }
                if(top< -1e5f)continue;
                V mid{};
                for(size_t k=0;k<button.size();k++)if(button[k]==int(j)){
                    mid+=o.p[k];
                }
                mid=mid/20;
                V offset=anchor+out*(.05f*scale)-mid;
                for(size_t k=0;k<button.size();k++)if(button[k]==int(j))o.p[k]+=offset;
            }
        }
        // Find the small, isolated two-ring shank buttons on the double-breasted coat.
        void fasteners(){
            vector<vector<int>> edges(piece.p.size());
            for(auto f:piece.face)for(int k=0;k<3;k++)edges[f[k]].push_back(f[(k+1)%3]);
            button.assign(edges.size(),-1);
            vector<char> seen(edges.size());
            for(size_t i=0;i<edges.size();i++)if(!seen[i]){
                vector<int> group{int(i)};seen[i]=1;V centre{};
                for(size_t j=0;j<group.size();j++){
                    centre+=piece.p[group[j]];
                    for(int v:edges[group[j]])if(!seen[v]){seen[v]=1;group.push_back(v);}
                }
                if(group.size()!=20)continue;
                centre=centre/20;
                if(centre.y<.8f||centre.y>3.7f||centre.z<.65f)continue;
                for(int v:group)button[v]=int(centres.size());
                centres.push_back(centre);
            }
        }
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
            if(clothes&&name=="breadwinner")it.fasteners();
            if(split!=std::string::npos){
                std::ifstream map(path(token.substr(split+1))+".rgb",std::ios::binary);
                if(!map.read((char*)it.rgb.data(),it.rgb.size())||map.peek()!=EOF)bad();
            }
            if(clothes){
                const std::string key=split==std::string::npos?"outfit-"+name:token.substr(split+1);
                artwork.build(it.rgb,fabric().scan,path(key)+".1024.rgb");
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
            auto o=lay(l,c,it.role==2?rest:pose,false,it.role==4&&it.centres.empty()?&shift:nullptr);
            if(!it.centres.empty()&&!shift.empty()){
                auto draped=lay(l,c,pose,false,&shift);
                for(size_t k=0;k<it.button.size();k++)if(it.button[k]>=0){
                    draped.p[k]=o.p[k];draped.n[k]=o.n[k];
                }
                o=std::move(draped);
            }
            if(it.role==3){
                const int bone=c.bones.front();
                const V offset=pose[bone].q.rotate(grip(l,bone))*l.scale();
                for(auto& v:o.p)v+=offset;
            }
            if(l.her&&c.bones.size()==1&&c.bones.front()==68)
                for(auto& p:o.p)p+=pose[68].q.rotate({0,-NECK*l.scale(),0});
            if(!it.centres.empty())it.attach(o,l.scale());
            b.id=tag|uint32_t(i);
            // Middle 16 bits identify the rest triangle even after BVH sorting.
            for(size_t j=0;j<c.face.size();j++){
                if(it.role==4)b.id=tag|uint32_t(i)|uint32_t(j<<8);
                auto [a,d,e]=c.face[j];
                b.smoothTri(o.p[a],o.p[d],o.p[e],o.n[a],o.n[d],o.n[e],c.uv[a],c.uv[d],c.uv[e]);
            }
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
        const auto tri=it.piece.face[(k.id>>8)&65535];
        const auto& rest=it.piece.p;
        const V p=rest[tri[0]]*(1-u-v)+rest[tri[1]]*u+rest[tri[2]]*v;
        const V re=rest[tri[1]]-rest[tri[0]],rf=rest[tri[2]]-rest[tri[0]];
        const float footprint=px/max(.25f,fabsf(dot(s.n,ray)));
        // Transport a rest-space height gradient along the actual deformed surface.
        auto slope=[&](V grad){
            V axis=cross(face.e,face.f);float area=dot(axis,axis);
            if(area<1e-14f)return;
            V v=(cross(face.f,axis)*dot(grad,re)+cross(axis,face.e)*dot(grad,rf))/area;
            v=v-s.n*dot(v,s.n);
            s.n=norm(s.n-v*min(1.f,.6f/sqrtf(max(1e-12f,dot(v,v)))));
        };
        if(!it.button.empty()&&it.button[tri[0]]>=0){
            V r=p-it.centres[it.button[tri[0]]];float radius=sqrtf(dot(r,r));
            float ring=ss(.025f,.003f,fabsf(radius-.095f));
            float fade=ss(.04f,.01f,footprint);
            slope(r*(fade*(3.f+22.f*ring*(radius-.095f)/.025f)));
            float tarnish=Noise::n(p.x*64,p.y*64)*fade;
            s.ink=V{.035f,.018f,.008f};
            s.mirror=V{.37f,.21f,.07f}*(.85f-.48f*ring+.11f*tarnish);
            s.rough=.25f+.14f*ring+.055f*tarnish;
            return s;
        }
        const P e=k.uv[1]-k.uv[0],g=k.uv[2]-k.uv[0];
        const float det=e.x*g.y-e.y*g.x;
        if(fabsf(det)<1e-10f)return s;
        V T=(face.e*g.y-face.f*e.y)/det,B=(face.f*e.x-face.e*g.x)/det;
        T=T-s.n*dot(T,s.n);B=B-s.n*dot(B,s.n);
        if(dot(T,T)<1e-10f||dot(B,B)<1e-10f)return s;
        float density=1/sqrtf(max(1e-6f,min(dot(T,T),dot(B,B))));
        T=norm(T);B=norm(B);
        px/=max(.25f,fabsf(dot(s.n,ray)));
        const auto& tile=Scan::tile(mat.scan);
        const auto h=tile(q*36.f,px);
        s.ink=artwork.sample(q,px*density);
        // Compression wrinkles perpendicular to the shortening edge. Phase
        // stays on rest positions when the wearer turns or changes pose.
        float stretchU=far(V{},face.e)/max(.0001f,far(V{},re));
        float stretchV=far(V{},face.f)/max(.0001f,far(V{},rf));
        float compression=clamp((.98f-min(stretchU,stretchV))*3.f);
        if(compression>0&&p.y> -7.6f){
            float bend=ss(.95f,.12f,fabsf(p.y-2.25f))*ss(1.9f,2.65f,fabsf(p.x));
            bend+=ss(1.f,.12f,fabsf(p.y+4.4f))*(mat.skirt?.2f:1.f);
            float wave=TAU*(p.y*3.2f+p.z*.72f+.28f*Noise::n(p.x*2,p.y));
            slope(V{0,1,.225f}*(.24f*compression*bend*cosf(wave)*ss(.15f,.04f,px)));
        }
        const V n=linear(relief);
        const float spec=clamp(luma(linear(shine)));
        // Source maps use a downward green axis. Add the filtered thread slopes.
        s.n=norm(s.n+T*((2*n.x-1)*.75f-h.x)+B*((1-2*n.y)*.75f-h.y));
        if(dot(s.n,ray)>-.02f)s.n=norm(s.n-ray*(dot(s.n,ray)+.02f));
        s.ink=s.ink*h.light;
        // Milled nap and twill break up the baked colour. Frequencies in dm.
        const float nap=ss(.09f,.015f,px),fine=ss(.028f,.006f,px);
        const float across=p.x+.55f*p.z;
        float fleck=Noise::n(across*31,p.y*48)*nap;
        float grain=Noise::n(across*5,p.y*7);
        float twill=sinf(TAU*(across*29+p.y*24))*fine;
        bool wool=mat.kind==WOOL;
        s.ink=s.ink*(1+(wool?.23f:.13f)*fleck+.075f*grain+(wool?.065f:.025f)*twill);
        if(wool)slope(V{1,.8f,.55f}*(.055f*twill+.09f*fleck));
        // Topstitch the fitted panel lines. A recessed channel with a raised
        // thread at 3.5 mm intervals, filtered down to a welt from a distance.
        auto stitch=[&](float distance,V direction,float along,float amount){
            float width=.012f+.4f*px;
            float ridge=ss(width,0,fabsf(distance));
            float thread=ss(.006f+px*.2f,0,fabsf(distance))*(.58f+.42f*fine*cosf(TAU*along/.035f));
            float visibility=amount*ss(.09f,.008f,px);
            s.ink=s.ink*(1+visibility*(.95f*thread-.46f*ridge));
            slope(direction*(visibility*distance/width*(1.8f*ridge-3.8f*thread)));
        };
        float lateral=fabsf(p.x),side=p.x<0?-1.f:1.f;
        if(p.z>.12f&&lateral<2.1f){
            if(outfit=="breadwinner"){
                stitch(p.x-.35f,{1,0,0},p.y,ss(-.4f,0,p.y)*ss(2.45f,2.15f,p.y));
            }else if(mat.kind==SATIN){
                stitch(lateral-.70f-.035f*p.y*p.y,{side,-.07f*p.y,0},p.y,
                       ss(-3.8f,-2.6f,p.y)*ss(4.5f,3.8f,p.y));
            }
        }
        if(lateral>2.9f)stitch(p.y-.53f,{0,1,0},p.z,ss(2.9f,3.25f,lateral));
        if(p.y< -7.9f){
            const auto leather=Scan::tile(Scan::CALF)(q*36.f,px);
            s.ink=s.ink*leather.light;s.rough=.31f+.08f*grain;
            s.mirror={.045f,.045f,.045f};return s;
        }
        if(dot(s.n,ray)>-.02f)s.n=norm(s.n-ray*(dot(s.n,ray)+.02f));
        s.rough=clamp(sqrtf(sq(tile.rough)+h.spread)+.06f-.34f*spec,.26f,.92f);
        s.mirror=V{1,1,1}*(.023f+.042f*spec);
        s.fuzz=mat.kind==WOOL?.65f:.22f;
        if(mat.kind==SATIN){s.along=norm(B-s.n*dot(B,s.n));s.stretch=.4f;}
        return s;
    }
};
}
