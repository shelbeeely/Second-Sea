#pragma once
#include "flight.h"
#include "lighthouse.h"
// What is left of DF-0301 on the water, for every camera: the tail and the outer wing, as Jack saw them when he came up,
// and the fuel that burns round them. Where all that lies, and how it drifts, is in slick.h; how the fuel spreads and
// burns is in fuel.h. The tail goes down slowly and is under at `Flight::SINKS` of the ride, where flight.h takes over
// and lets it fall past the city.
namespace Wreck {
constexpr float BEFORE=Slick::SINKS-Flight::SINKS;                     // from the ride's clock to that of the slick
// The ride has a clock of its own, that of the time that passes. Up to the door the story's own is that.
inline float when(const Cut& c){return c.t<36||c.now==c.t?c.t-25.5f+Slick::BEGINS:c.ride+BEFORE;}
// The place of the flames, for whoever hears them.
inline V at(float t){const P p=Slick::spot(Slick::TAIL,t);return{p.x,SEA,p.y};}
// The axes of the two pieces, given which way is right for him, up and ahead.
struct Axes {V x,y,z;};
inline Axes tail(float t,V right,V ahead){
    const Slick::Lean l=Slick::tail(t);const V up{0,1,0},along=right*cosf(l.a)+up*sinf(l.a),fin=right*-sinf(l.a)+up*cosf(l.a);
    const V y=norm(fin*cosf(l.turn)-ahead*sinf(l.turn));return{along,y,cross(along,y)};
}
inline Axes wing(float t,V right,V ahead){
    const V x=norm(right*-1+V{0,.46f+.04f*sinf(2*t),0}+ahead*.42f),y=norm(cross(ahead*-1,x));return{x,y,cross(x,y)};
}
// The outer ten metres of the port wing, by the plan of the same 707: 5.5 m deep where it broke, 2.7 m at the tip.
inline void wing(Builder& b){
    auto rib=[](float x){const float u=(x+43)/104;return P{mix(-27.f,28.f,u)-3*u,mix(28.f,55.f,u)-1*u};};
    b.mat=IRON;
    for(int e:{-1,1}){const float h=2.1f*e;b.quad({-43,h,rib(-43).x+16},{-43,h,rib(-43).y-22},{61,h*.4f+6,rib(61).y-11},{61,h*.4f+6,rib(61).x+8});}
    b.tube({{-43,0,rib(-43).x+16},{61,6,rib(61).x+8}},2.6f,1.f);
    b.tube({{-43,0,rib(-43).y-22},{61,6,rib(61).y-11}},2.2f,.7f);
    for(int i=0;i<14;i++){const float x=-42+7.8f*i,y=6*(x+43)/104;b.tube({{x,y,rib(x).x+15},{x,y-1.5f,rib(x).y}},.51f);}
    b.mat=BEACON;b.ball({61,6,rib(61).x+10},1);
}
}
// What burns, at one moment of the slick, and its light in the waves: before the sea is drawn.
void Plate::kindle(float t){
    fires.all.clear();rig.fires=&fires;
    if(t>=Fuel::ENDS-1.5f)return;
    for(const auto& q:Slick::PLACES){
        const auto lit=Blaze(fuel(cache),q,t,SEA).lights();fires.all.insert(fires.all.end(),lit.begin(),lit.end());
        const V o=Blaze::middle(q,t)-cam.eye;if(dot(o,cam.fwd)<-300)continue;                                   // behind the lens
        blazes.emplace_back(fuel(cache),q,t,SEA,[&](P p){return ocean.height(p,60);});
        const auto& all=blazes.back().embers;if(all.empty())continue;
        if(&q==Slick::PLACES||dot(o,o)<700*700)embers.insert(embers.end(),all.begin(),all.end());
        else{Blaze::Ember one=all[0];for(size_t i=1;i<all.size();i++)one.light+=all[i].light;embers.push_back(one);}      // so far off it is one light
    }
}
void Plate::kindled(){if(c.shot==6)kindle(Wreck::when(c));}
// One of them over the picture. `solid` is how far ahead something stands in each pixel.
void Plate::burn(const Blaze& b,const vector<float>& solid){
    float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
    for(int k=0;k<8;k++){
        const V e=b.world({k&1?Blaze::HALF:-Blaze::HALF,k&2?Blaze::HIGH+5:-6,k&4?Blaze::DEEP:0})-cam.eye;const float z=dot(e,cam.fwd);
        if(z<20){x0=y0=0;x1=WIDTH;y1=HEIGHT;break;}
        const P p=cam.project(e+cam.eye);x0=min(x0,p.x);y0=min(y0,p.y);x1=max(x1,p.x);y1=max(y1,p.y);
    }
    const float mid=max(60.f,dot(b.world({0,0,.5f*Blaze::DEEP})-cam.eye,cam.fwd)),step=clamp(1.5f*mid/cam.F*px/Blaze::M,.20f,1.2f),air=expf(-mid/mix(15000.f,8200.f,c.gale));
    box(max(0.f,x0),max(0.f,y0),min(float(WIDTH),x1),min(c.shot==6?c.line:HEIGHT,y1),[&](V& out,float x,float y){
        const int n=std::clamp(int(y*s),0,h-1)*w+std::clamp(int(x*s),0,w-1);float far=deep.empty()?1e9f:deep[n];if(!solid.empty())far=min(far,solid[n]);
        const V ray=cam.ray(x,y);b.over(out,cam.eye,ray,far/max(.1f,dot(ray,cam.fwd)),step,px/cam.F,air);
    });
}
// `front`: what lies nearer than the tower, once that is drawn. It passes it on its way.
void Plate::wreck(bool front){
    if(c.shot!=6)return;
    const float t=Wreck::when(c),tower=dot(cam.eye*-1,cam.fwd);
    vector<float> solid;
    const V at=Wreck::at(t);
    if(t<Slick::SINKS+2&&(dot(at-cam.eye,cam.fwd)<tower)==front&&dot(at-cam.eye,cam.fwd)>40){
        static const Mesh tail=[]{Mesh m;Builder b(m);Flight::tail(b,Flight::FALLING);m.build();return m;}(),wing=[]{Mesh m;Builder b(m);Wreck::wing(b);m.build();return m;}();
        solid.assign(img.size(),1e9f);
        const V right=Slick::right(),ahead=Slick::ahead();Scene one;Rig g=rig;g.haze=haze;
        g.dir=norm(right*.5f+V{0,.3f,0}+ahead*.6f);g.key={.05f,.06f,.09f};
        auto put=[&](const Mesh& m,const Wreck::Axes& a,V o){Instance i;i.mesh=&m;i.x=a.x;i.y=a.y;i.z=a.z;i.at=o;one.all.push_back(i);return i;};
        const auto a=Wreck::tail(t,right,ahead);const Instance i=put(tail,a,at+V{0,ocean.height({at.x,at.z},60),0}-a.x*Slick::tail(t).under);
        const P p=Slick::spot(Slick::WING,t);put(wing,Wreck::wing(t,right,ahead),{p.x,SEA-2-20*ss(40,100,t)+1.2f*sinf(3*t)+ocean.height(p,50),p.y});
        for(int k=0;k<2;k++){
            const V mid=one.all[k].at;const float far=dot(mid-cam.eye,cam.fwd);if(far<40)continue;const P q=cam.project(mid);const float r=170*cam.F/far;
            Scene each;each.all.push_back(one.all[k]);
            sunk(cam,q.x-1.3f*r,q.y-r,q.x+1.3f*r,q.y+1.6f*r,3,[&](const Dip& w,V& col,V& p){
                Hit hit;hit.t=160;if(!each.nearest(w.at,w.way,hit))return false;
                p=w.at+w.way*hit.t;Shader sh{each,g,1};col=sh.shade(w.at,w.way,hit,1);return p.y<SEA+ocean.height({p.x,p.z},4);});
            trace(each,cam,g,q.x-r,q.y-r,q.x+r,q.y+r,4,[&](V v,float x,float y){
                const float z=dot(v-cam.eye,cam.fwd);if(drowned(z,x,y)||v.y<=SEA+ocean.height({v.x,v.z},4)-1)return false;
                float& d=solid[std::clamp(int(y*s),0,h-1)*w+std::clamp(int(x*s),0,w-1)];d=min(d,z);return true;});
        }
        // The lamps still burn: red on the hull, white on the cone.
        auto lamp=[&](V q,V light){const V v=i.at+i.x*q.x+i.y*q.y+i.z*q.z;const float z=dot(v-cam.eye,cam.fwd);if(v.y>SEA+2&&z>40){const P e=cam.project(v);if(drowned(z,e.x,e.y))return;glow(e,2.2f,2.2f,light*1.6f);glow(e,9,9,light*.12f);}};
        lamp({60,20,0},V{3,.05f,.02f}*(.2f+.8f*sq(cosf(1.75f*c.now))));lamp({126,17,0},{1.2f,1.1f,.9f});
    }
    for(auto b=blazes.rbegin();b!=blazes.rend();++b){                  // the farther ones first
        const V mid=b->world({0,0,.5f*Blaze::DEEP});const float far=dot(mid-cam.eye,cam.fwd);if((far<tower)!=front)continue;
        burn(*b,solid);
        // What they throw on the smoke and the low cloud over them.
        float all=0;for(const auto& e:b->embers)all+=luma(e.light);
        if(far>300){const P q=cam.project(mid);const float r=300*cam.F/far;glow({q.x,q.y-.15f*r},1.1f*r,.42f*r,V{1,.30f,.06f}*(.0026f*all*expf(-far/mix(15000.f,8200.f,c.gale))*(1+.12f*field.n(c.now*3,far*.01f))));}
    }
}
