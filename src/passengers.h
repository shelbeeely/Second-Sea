#pragma once
#include "jack.h"
#include "luggage.h"
// The passengers of DF-0301, strapped into the seats of the cabin the film begins in, as in the trailer (the owner,
// 2026-12-30). They are the one body the film has, posed by director/passengers.py, each in his own coat, hair and hat.
// The water moves them a little.
namespace Crash {
struct Passengers {
    static constexpr float HIPS=5.35f;                                 // of the pelvis over the floor: the same in passengers.py
    enum Hat {BARE_,CAP_,FEDORA,BOB};
    struct Dress {uint32_t coat,legs,hair;Hat hat;};
    struct Man {int row,side,seat;Jack::Rig::Pose pose[2];Dress dress;};
    vector<Man> all;
    Passengers(){
        static constexpr Dress DRESS[]={{NAVY,NAVY,WHITE,BARE_},{TWEED,BROWN,DARK,CAP_},{ASH,ASH,DARK,FEDORA},{ROSE,BROWN,FAIR,BOB},{BROWN,ASH,DARK,BARE_},{ASH,NAVY,WHITE,FEDORA},{NAVY,ASH,DARK,BOB},{TWEED,ASH,FAIR,BARE_}};
        std::ifstream f("shots/passengers.bin",std::ios::binary);char id[4];uint32_t n=0;
        if(!f.read(id,4)||memcmp(id,"SSP1",4)||!f.read((char*)&n,4)||n>60)throw std::runtime_error("Missing shots/passengers.bin: run python3 -m director.passengers");
        for(uint32_t i=0;i<n;i++){Man m;int32_t at[3];f.read((char*)at,12);m.row=at[0];m.side=at[1];m.seat=at[2];m.dress=DRESS[i%std::size(DRESS)];
            for(auto& p:m.pose)for(auto& j:p){Jack::Rig::Key k;f.read((char*)&k,sizeof k);j={Jack::Rig::quat(k).unit(),Jack::Rig::trans(k)};}
            all.push_back(m);}
        if(!f)throw std::runtime_error("shots/passengers.bin is cut short");
    }
    static Jack::Rig::Pose at(const Man& m,float t){
        const float phase=2.1f*m.row+1.3f*m.side+m.seat,w=.5f+.5f*sinf(.9f*t+phase);Jack::Rig::Pose p;
        for(size_t j=0;j<p.size();j++){const auto &a=m.pose[0][j],&b=m.pose[1][j];Quat q=b.q;if(a.q.inner(q)<0)q=q*-1;p[j]={(a.q*(1-w)+q*w).unit(),mix(a.t,b.t,w)};}
        return p;
    }
    // His pelvis on the cushion: his left, up and ahead. `b` is the cabin.
    static Builder sits(const Builder& b,const Man& m){
        const Builder w=Hull::stands(b,Hull::row(m.row,m.side));Builder o=w;o.O=w.to({-.15f,HIPS,4.75f*m.seat});o.X=w.Z*-1;o.Y=w.Y;o.Z=w.X;return o;
    }
    static void fedora(Builder& b){
        b.lathe({{1.80f,-.10f},{1.72f,-.16f},{1.18f,-.05f},{1.08f,.10f},{.98f,.86f},{.80f,1.02f},{.45f,.94f},{.001f,.80f}},28);b.lathe({{.001f,-.12f},{1.15f,-.14f},{1.72f,-.20f},{1.80f,-.10f}},28);
        b.id=SOCKET;b.lathe({{1.13f,-.02f},{1.10f,.22f}},28);
    }
    void draw(const Builder& cabin,float t)const{
        const auto& rig=Jack::rig();
        for(const Man& m:all){
            Builder b=sits(cabin,m);const auto pose=at(m,t);
            // Hair is what grows out of the skull, some millimetres thick, or down to the shoulders.
            vector<V> rest(rig.count);vector<char> hair(rig.count);
            for(unsigned i=0;i<rig.count;i++){V p{rig.vertices[i].p[0]*.001f,rig.vertices[i].p[1]*.001f,rig.vertices[i].p[2]*.001f};
                const bool bob=m.dress.hat==BOB;hair[i]=(p.y>7.72f&&p.z<.60f)||(p.y>(bob?5.9f:6.55f)&&p.z<(bob?.02f:-.42f)&&p.y>5.6f&&fabsf(p.x)<1.05f);
                if(hair[i]){const V o=p-V{0,7.2f,-.45f};p+=norm(o)*((bob?.30f*ss(8.4f,6.8f,p.y)+.16f:.09f)+.05f*field.n(5*p.x+p.z,4*p.y));}rest[i]=p;}
            const auto pos=rig.positions(pose,rest);vector<V> n(rig.count);
            for(auto [i,j,k]:rig.faces){const V d=cross(pos[j]-pos[i],pos[k]-pos[i]);for(auto a:{i,j,k})n[a]+=d;}
            for(auto& v:n)v=dot(v,v)>1e-18f?norm(v):V{0,1,0};
            for(unsigned f=0;f<rig.triangles;f++){
                const auto [i,j,k]=rig.faces[f];const float y=rest[i].y;const bool skin=rig.flags[f]&Jack::Rig::SKINNED;
                if(skin&&rig.flags[f]&Jack::Rig::HEAD&&hair[i]&&hair[j]&&hair[k]){b.mat=STONE;b.id=m.dress.hair;}
                else if(skin){b.mat=SKIN;b.id=0;}
                else{const bool collar=min({rest[i].y,rest[j].y,rest[k].y})>5.38f&&max({fabsf(rest[i].x),fabsf(rest[j].x),fabsf(rest[k].x)})<1.05f;b.mat=STONE;b.id=rig.flags[f]&Jack::Rig::ARM?m.dress.coat:collar?uint32_t(PAPER):y>-.4f?m.dress.coat:y>-8.3f?m.dress.legs:uint32_t(LEATHER);}
                b.smoothTri(pos[i],pos[j],pos[k],n[i],n[j],n[k]);
            }
            if(m.dress.hat==CAP_||m.dress.hat==FEDORA){
                const auto& h=pose[rig.head];Builder w=b;w.O=b.to(h.q.rotate({0,8.02f,-.36f})+h.t);w.X=b.dir(h.q.rotate({1,0,0}));w.Y=b.dir(h.q.rotate(norm(V{0,1,-.12f})));w.Z=b.dir(h.q.rotate(norm(V{0,.12f,1})));
                if(m.dress.hat==CAP_)Luggage::cap(w);else{w.mat=STONE;w.id=m.dress.legs;fedora(w);}
            }
            // The belt over his lap, and its buckle.
            b.mat=STONE;b.id=STRAP;vector<V> belt;for(int i=0;i<=12;i++){const float a=mix(-1.9f,1.9f,i/12.f);belt.push_back({2.0f*sinf(a),.42f+.10f*cosf(a),.10f+1.42f*cosf(a)});}Luggage::strip(b,belt,.24f,{0,1,-.35f});b.mat=IRON;b.id=STEEL;b.box(-.3f,.3f,.28f,.74f,1.50f,1.60f,.03f);
        }
    }
};
inline const Passengers& passengers(){static const Passengers p;return p;}
}
