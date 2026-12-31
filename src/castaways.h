#pragma once
#include "under.h"
// What became of the cabin and the ten people in it. The opening leaves them sinking, but they are in the same world as
// everything else ("it's still the same rendered world so characters could see other characters", the owner, 2026-12-31):
// they glide down to Rapture (plunge.h), lie on the sand before it, and every camera can see them there.
namespace Crash {
struct Castaways {
    static Made made(const Mesh& m,int tri,float u,float v,V d,float far){
        const auto& k=m.skin[tri];const auto& f=m.face[tri];Hit h;h.t=far;h.u=u;h.v=v;h.tri=tri;const bool worn=Wardrobe::worn(k.id);
        Wardrobe::Stuff s;if(worn)s=Wardrobe::made(k,f,u,v,d,far/1300);const bool flesh=worn?s.free.x>0:k.mat==SKIN||k.id==0;
        Made o;o.n=worn?s.n:norm(k.n[0]*(1-u-v)+k.n[1]*u+k.n[2]*v);o.ink=Below::coat(k,h,f.a+f.e*u+f.f*v,s,worn,flesh);o.flesh=flesh;
        if(Below::shiny(k)){o.gloss=.45f;o.power=46;}return o;
    }
    // Close by they move with the water, and are drawn anew for each picture. From farther off they are still, and beyond
    // that there is only the hull, for a person is a few pixels high.
    static constexpr float NEAR=160,SEEN=.35f;                         // decimetres; and pixels to a decimetre
    Mesh hull,still,strewn,mine;vector<Mesh> live;float at=-1,seen=-1;int left=-1;
    static void finish(Mesh& m){m.made=&made;m.build();}
    void put(vector<Instance>& all,const std::string& cache,float t,V eye,float focal,int own=-1){
        if(t<=LEVELS)return;
        const Section s=moored(t);const auto stand=[&](const Mesh& m){Instance i;i.mesh=&m;i.x=s.x;i.y=s.y;i.z=s.z;i.at=s.at;all.push_back(i);};
        if(hull.face.empty()){hull.face=Hull::cabin().face;hull.skin=Hull::cabin().skin;finish(hull);}
        stand(hull);const V off=eye-s.out({-30,0,0});const float far=sqrtf(dot(off,off));if(focal/far<SEEN)return;
        const Aboard& them=aboard(cache);
        if(far<NEAR){
            // Each is a body by itself. So the next pair of eyes at the same moment only has its own head to take away.
            const auto one=[&](Mesh& m,size_t k,bool self){m=Mesh{};Builder b(m);them.draw(them.all[k],b,t,self);finish(m);};
            if(at!=t){live.resize(them.all.size());
                #pragma omp parallel for schedule(dynamic)
                for(size_t k=0;k<live.size();k++)one(live[k],k,false);
                at=t;}
            for(size_t k=0;k<live.size();k++){
                if(them.all[k].m->look!=own){stand(live[k]);continue;}
                if(left!=own||seen!=t){one(mine,k,true);left=own;seen=t;}
                stand(mine);}
        }else{if(still.face.empty()){Builder b(still);them.draw(b,LANDS+8);finish(still);}stand(still);}
        strewn=Mesh{};settling().draw(strewn,t);finish(strewn);
        Instance i;i.mesh=&strewn;i.x=wayOut({1,0,0});i.y={0,1,0};i.z=wayOut({0,0,1});i.at=placed({})+Dive::CITY;all.push_back(i);
    }
};
}
