#pragma once
#include "crash.h"
#include "passengers.h"
// The beginning as it is seen: the cabin, Jack, what drifts there and the city, by the light of the fuel that burns on the
// water over them. The same light for the lens at the water line (recovery) and for the two that are down with him (dive).
namespace Crash {
struct Below {
    struct Lamp {V at,light;};
    static constexpr float CLEAR=95;                                   // how far that light comes through this water
    // The finest of the air the engine took down with it hangs behind it like milk.
    struct Milk {V at;float r,much;};
    const Mesh& solid;float t;Blaze fire;vector<Lamp> lamps;vector<Milk> milk;Section hull,cowl;V glare;
    Below(const Mesh& m,const std::string& cache,float now):solid(m),t(now),fire(fuel(cache),Slick::PLACES[Slick::HIS],now-6,SEA,[](P){return 0.f;}),hull(section(now)){
        for(const auto& e:fire.pools()){lamps.push_back({within(e.at),e.light});glare+=e.light;}
        const Debris& d=sinking();{const auto e=d.pose(d.engine_,t);cowl={e.at+e.turn.rotate({-3,0,0}),e.turn.rotate({1,0,0}),e.turn.rotate({0,1,0}),e.turn.rotate({0,0,1})};}
        for(float from=Debris::SWINGS;from<t&&from<Debris::ENDS-.1f;from+=.07f){const float age=t-from,tore=ss(Debris::TEARS-.1f,Debris::TEARS+.1f,from),r=5+4.5f*sqrtf(age)*(.4f+.6f*tore);
            milk.push_back({trails(d,from,{8,0,0},age)+V{0,4*age,0},r,(.12f+tore*expf(-.55f*(from-Debris::TEARS)))*expf(-age/1.5f)*ss(0,.08f,age)*sq(5/r)});}
    }
    // Where what left the engine at `from` is `age` later: the water it drags along takes it on for a while.
    static V trails(const Debris& d,float from,V place,float age){constexpr float SPENT=.38f;const auto a=d.pose(d.engine_,from),b=d.pose(d.engine_,from+1/24.f);return a.at+a.turn.rotate(place)+(b.at-a.at)*(24*.62f*SPENT*(1-expf(-age/SPENT)));}
    float milky(V p)const{float m=0;for(const auto& k:milk){const V d=p-k.at;const float far=dot(d,d)/(k.r*k.r);if(far<6)m+=k.much*expf(-far);}return m;}
    static float slope(P q,float t,float dx,float dz){                 // the sea over them, from under it
        const auto high=[&](float x,float z){return 6*field.n(x*.017f+.3f*t,z*.021f)+2.0f*field.n(x*.066f-.5f*t,z*.058f+.4f*t)+.62f*field.n(x*.24f+.9f*t,z*.27f-.7f*t);};
        return (high(q.x+dx,q.y+dz)-high(q.x-dx,q.y-dz))*.5f/(dx+dz);
    }
    // Waves gather the light and part it again, and what sinks stands in it: this is the pattern that comes down with it.
    float ripples(V p,const Lamp& l)const{
        const float k=p.y/min(-1e-3f,p.y-l.at.y);const V q=p+(l.at-p)*k;
        const float a=1-fabsf(field.n(q.x*.085f+.35f*t,q.z*.085f-.25f*t)),b=1-fabsf(field.n(q.x*.21f-.5f*t+7,q.z*.19f+.4f*t));return .07f+2.3f*a*a*a*a*a*a+1.1f*b*b*b*b*a*a;
    }
    V falls(V p,const Lamp& l)const{const V d=l.at-p;const float far=dot(d,d),wet=sqrtf(far)*clamp(p.y/min(-1e-3f,p.y-l.at.y));return l.light*V{1,.74f,.55f}*(850/(far+350)*expf(-wet/CLEAR));}
    bool dark(V p,V n,V to)const{V d=to-p;const float far=sqrtf(dot(d,d));Hit h;h.t=far;return solid.cast<true>(p+n*.04f,d/far,h);}

    // The surface with the fire on it, through the waves. The small ones break it into glints: each bends the ray elsewhere,
    // so several are looked through for one point of the picture.
    V surface(V eye,V d,float wide)const{
        const float s=-eye.y/d.y,spot=s*wide;const V q=eye+d*s;const V swell{-slope({q.x,q.z},t,1.2f,0),1,-slope({q.x,q.z},t,0,1.2f)};
        const uint32_t id=hash32(int(q.x*37)*7919+int(q.z*37));constexpr int LOOKS=4;V sum;
        for(int e=0;e<LOOKS;e++){
            const V p=q+V{rnd(id+2*e)-.5f,0,rnd(id+2*e+1)-.5f}*min(3.f,1.2f*spot);V n=swell;float f=.55f,steep=.17f;
            for(int o=0;o<5;o++,f*=2.05f,steep*=.92f){const float c=.8f*sqrtf(f)*t*(o&1?-1:1),seen=max(.35f,1-f*spot);n+=V{field.n(p.x*f+c,p.z*f*.86f+9*o),0,field.n(p.x*f*.86f+40,p.z*f-c)}*(steep*seen);}
            n=norm(n);sum+=through(p,d,n,wide)/LOOKS;
        }
        return sum;
    }
    V through(V q,V d,V n,float wide)const{
        const float in=dot(d,n),k=1-sq(1.333f)*(1-in*in);const V w=placed(q);const auto film=fire.film({w.x,w.z});V up;float mirror=1;
        if(in>0&&k>0){
            const V r=d*1.333f+n*(sqrtf(k)-1.333f*in);mirror=.02f+.98f*powf(1-sqrtf(k),5.f);
            up=V{.003f,.007f,.010f};fire.over(up,V{w.x,SEA+.5f,w.z},wayOut(norm(r)),240,.5f,wide*2);up=up*V{1.25f,1.18f,.68f}*expf(-.22f*film.thick*(1-film.lit));
        }
        // Where it burns the film is lit through from above, brightest where a wave gathers that light.
        const float a=1-fabsf(field.n(q.x*.55f+1.1f*t,q.z*.50f-.9f*t)),b=1-fabsf(field.n(q.x*1.7f-1.8f*t,q.z*1.8f+1.5f*t)),spark=a*a*a*b*b*b*b;
        up+=(V{.85f,.13f,.012f}*(.15f+.6f*a*a)+V{9.5f,3.9f,.95f}*(spark*spark))*film.lit;
        return up*(1-mirror)+(V{.0025f,.009f,.0105f}+V{.16f,.024f,.003f}*film.lit)*mirror+V{.022f,.007f,.002f}*(film.under*.4f);
    }
    // What the water between shows of that light: shafts, and the shadows of him and of the cabin in them. Worked out on a
    // coarse grid, in steps away from the lens.
    static constexpr int GX=241,GY=103,SLICES=14;static constexpr float CELL=8;
    static float slice(int k){return 5*(powf(1.36f,k+1.f)-1);}
    vector<V> air;
    template<class Ray> void shafts(Ray ray,V eye){
        air.assign(size_t(GX)*GY*SLICES,{});
        #pragma omp parallel for schedule(dynamic,4)
        for(int j=0;j<GY;j++)for(int i=0;i<GX;i++){
            const V d=ray(i*CELL,j*CELL);V sum;float from=0;const uint32_t id=hash32(j*GX+i+int(t*24)*7919);
            for(int k=0;k<SLICES;k++){
                const float to=slice(k),s=mix(from,to,rnd(id+k));const V p=eye+d*s;
                const float white=milk.empty()?0:milky(p);if(p.y<-.5f)sum+=V{.030f,.075f,.070f}*(white*(1-expf(-.10f*(to-from)))*expf(-s/170));
                if(p.y<-.5f&&s<420)for(size_t l=0;l<lamps.size()&&l<3;l++){
                    const V to_=norm(lamps[l].at-p);const float c=dot(to_,d);if(dark(p,to_,lamps[l].at))continue;
                    const float ahead=.75f/powf(1.5625f-1.5f*c*.8333f,1.5f);
                    float ripple=0;for(int e=0;e<4;e++)ripple+=.25f*ripples(eye+d*mix(from,to,(e+rnd(id+k+31*e))*.25f),lamps[l]);
                    sum+=falls(p,lamps[l])*((ripple*(.03f+ahead)*.0021f*(to-from)+white*(.5f+.5f*ripple)*.22f*(1-expf(-.10f*(to-from))))*expf(-s/170));
                }
                air[(size_t(j)*GX+i)*SLICES+k]=sum;from=to;
            }
        }
        // The dice leave grain. The water does not.
        vector<V> was=air;
        #pragma omp parallel for
        for(int j=0;j<GY;j++)for(int i=0;i<GX;i++)for(int k=0;k<SLICES;k++){V s;float all=0;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){const int x=i+a,y=j+b;if(x<0||y<0||x>=GX||y>=GY)continue;const float w=(2-abs(a))*(2-abs(b));s+=was[(size_t(y)*GX+x)*SLICES+k]*w;all+=w;}air[(size_t(j)*GX+i)*SLICES+k]=s/all;}
    }
    V haze(float x,float y,float far)const{
        const float u=clamp(x/CELL,0.f,GX-1.01f),v=clamp(y/CELL,0.f,GY-1.01f),k=clamp(logf(far/5+1)/logf(1.36f)-1,-1.f,SLICES-1.01f);const int i=int(u),j=int(v),n=int(floorf(k));const float a=u-i,b=v-j,c=k-n;V r;
        for(int e=0;e<8;e++){const int s=n+(e>>2);if(s<0)continue;r+=air[(size_t(j+(e>>1&1))*GX+i+(e&1))*SLICES+s]*((e&1?a:1-a)*(e&2?b:1-b)*(e&4?c:1-c));}
        return r;
    }
    // What metal shows of the water round it: the burning surface over it, the green of the city under it, and itself, which is dark.
    V mirrored(V p,V n,V d,float dull)const{
        const V r=norm(d-n*(2*dot(d,n)));const float up=r.y>.03f?-p.y/r.y:1e9f;if(dark(p,n,p+r*min(up,80.f)))return V{.004f,.010f,.010f};
        return mix(V{.012f,.040f,.038f},V{.010f,.026f,.029f},ss(-.6f,.3f,r.y))+(up<500?surface(p,r,dull)*V{1,.80f,.62f}*expf(-up/CLEAR):V{});
    }
    // A place on something solid. `d` is the ray that found it.
    V shade(const Hit& h,V eye,V d)const{
        const auto& k=solid.skin[h.tri];const V p=eye+d*h.t;V n=norm(k.n[0]*(1-h.u-h.v)+k.n[1]*h.u+k.n[2]*h.v);if(dot(n,d)>0)n=n*-1;
        V paint=k.uv[0].x>0&&k.id<BARE?Jack::Rig::dress(k,h.u,h.v,h.t/1700).ink:k.mat==SKIN?V{.42f,.24f,.17f}:ink(k.id,k.mat);const bool wet=k.id==POLISH||k.id==STEEL||k.id==GLASSY||k.id==PEARL||k.id==LEATHER||k.mat==IRON||k.mat==PLATE;
        const float rim=sq(1-fabsf(dot(n,d)));const V q=hull.in(p);const float in=ss(1,-3,q.x)*ss(-Hull::LONG-1,-Hull::LONG+3,q.x)*ss(Hull::R,Hull::R-.5f,sqrtf(q.y*q.y+q.z*q.z));
        // The sheets of the hull lap over each other every half metre along it and every metre round it.
        if(k.id==BARE){const float lap=max(ss(.44f,.49f,fabsf(fract(q.x/5.1f)-.5f)),ss(.475f,.495f,fabsf(fract(atan2f(q.z,q.y)*1.9f)-.5f)));paint=paint*((1-.55f*lap)*(.86f+.14f*field.n(q.x*.4f,atan2f(q.z,q.y)*6)))*1.5f;}
        // The cowling of the engine is streaked with oil and soot, riveted at its laps, and burnt at the back.
        if(k.id==PALE){const V q=cowl.in(p);const float round=atan2f(q.z,q.y),near=ss(.10f,.04f,h.t/1700),stud=ss(.16f,.08f,fabsf(fract(round*9)-.5f)*sqrtf(q.y*q.y+q.z*q.z)/9)*ss(.12f,.04f,fabsf(fabsf(fract((q.x+13.2f)/4.6f)-.5f)*4.6f-1.9f))*near;
            const float oil=ss(-.1f,.55f,field.n(q.x*.11f,round*4.2f)+.5f*field.n(q.x*.32f+9,round*11)),soot=ss(4,17,q.x+5*field.n(q.x*.2f,round*2));paint=paint*((1-.55f*oil)*(1-.65f*soot)*(.85f+.3f*field.n(q.x*.9f,round*7))*(1-.35f*stud));}
        // Dark water, a little of the night through the surface, and the green of the streets from below.
        V out=paint*V{.011f,.029f,.031f}*(.55f+.45f*n.y)+paint*V{.21f,.40f,.40f}*(max(0.f,dot(n,norm(V{-.35f,.55f,.76f})))*(.10f+.9f*expf(-sq(h.t/13))))*(k.mat==SKIN||k.id==0?.4f:1.f);
        out+=V{.05f,.20f,.16f}*((1-in)*(rim*.55f+.16f)*sq(max(0.f,.15f-n.y+.18f*n.x))*luma(paint)*2.2f);
        const uint32_t id=hash32(uint32_t(int(p.x*91))*73856093u^uint32_t(int(p.y*87))*19349663u^uint32_t(int(p.z*83))*83492791u);
        if(k.id==POLISH||k.id==PALE){const float share=k.id==POLISH?.62f:luma(paint)*.45f;out+=mirrored(p,n,d,k.id==POLISH?.03f:.12f)*(share+(1-share)*rim*rim*.7f);}
        // A pearl lets the light in and glows with it, and its skin throws the brightest of it back.
        if(k.id==PEARL)for(size_t l=0;l<lamps.size()&&l<4;l++){const V to=norm(lamps[l].at-p),light=falls(p,lamps[l]);out+=light*paint*(.20f+.16f*dot(to,n))+light*(.9f*powf(max(0.f,dot(norm(to-d),n)),90.f)+.12f*rim);}
        constexpr int LOOKS=3;                                          // a fire is wide, and so is the edge of its shadow
        for(size_t l=0;l<lamps.size()&&l<4;l++)for(int e=0;e<LOOKS;e++){
            const uint32_t die=id+l*3+e*977;const V at=lamps[l].at+V{rnd(die)-.5f,.3f*(rnd(die+1)-.5f),rnd(die+2)-.5f}*26,to=norm(at-p);const float c=dot(to,n);
            const float thin=k.id==PAPER||k.id==BLUE||k.id==COVER?.30f*max(0.f,-c):0;                          // light comes through cloth and paper
            if(c<=0&&thin<=0)continue;
            if(dark(p,c>0?n:n*-1,at))continue;
            const V light=falls(p,lamps[l])*(ripples(p,lamps[l])/LOOKS);const V half=norm(to-d);
            out+=light*paint*(max(0.f,c)*.55f+thin);if(c>0)out+=light*((wet?.55f:.05f)*powf(max(0.f,dot(half,n)),wet?46.f:14.f)+.30f*rim*c*(k.mat==SKIN?1.4f:1.f));
        }
        return out;
    }
};
constexpr float LENS=1300;
// What he looks down on is the city itself, with its own lamps, windows and water, as every other shot has it.
inline vector<V> city(Plate& p,const Sight& l,float t){
    Plate deep(39.65f*FPS,p.w,p.cache,p.shape(),-1,true,60+t);
    if(p.bindSplit)p.bindSplit(deep);
    deep.citySamples=p.citySamples;deep.c.whales.clear();deep.c.line=-100;
    auto& v=deep.c.town;v.eye=placed(l.eye)+Dive::CITY;v.fwd=wayOut(l.ahead);v.right=wayOut(l.right);v.up=wayOut(l.up);v.F=LENS;v.center={960,408};
    deep.skyline();return deep.img;
}
// A loose school between the falling debris and the distant roofs.
inline void school(Mesh& mesh,float t){
    Builder b(mesh);b.mat=IRON;RNG r{904};
    for(int i=0;i<54;i++){
        const float z=r(120,290),phase=r(0,TAU),beat=phase+7*t,x=z*(r(-.70f,.66f)+.14f*(t-4.4f)),y=-34-z*(r(.16f,.60f)-.03f*sinf(t+phase));
        b.O={x,y,-z};b.k=r(.82f,2.15f);b.yaw(.4f*sinf(phase+t));
        const float wag=.95f*sinf(beat);
        b.tube({{-3,0,0},{0,0,0}},.20f,.88f,6);b.tube({{0,0,0},{2,0,0}},.88f,.18f,6);
        b.tri({-2.7f,0,0},{-4,1,wag},{-4,-1,wag});b.tri({-1.6f,.38f,0},{-.9f,1.35f,0},{.38f,.60f,0});b.tri({-.85f,0,.58f},{-1.4f,-.94f,1.35f},{.35f,0,.7f});
    }
}
// All that is solid there. `own`: through his own eyes there is no head.
inline Mesh gathered(float t,bool own){
    Mesh m;school(m,t);
    const Section s=section(t);const Mesh& cabin=Hull::cabin();
    for(size_t i=0;i<cabin.face.size();i++){auto f=cabin.face[i];const auto way=[&](V d){return s.x*d.x+s.y*d.y+s.z*d.z;};f.a=s.out(f.a);f.e=way(f.e);f.f=way(f.f);m.face.push_back(f);auto k=cabin.skin[i];for(V& n:k.n)n=way(n);m.skin.push_back(k);}
    {Builder b(m);b.O=s.at;b.X=s.x;b.Y=s.y;b.Z=s.z;passengers().draw(b,t);}
    sinking().draw(m,t);
    Builder jack(m);body(jack,t);Jack::rig().draw(jack,Jack::Motion::Recovery,t,own?Jack::View::Own:Jack::View::Body,BELOW);
    m.build();return m;
}
// One bubble as a lens sees it that is `F` long: dark round its edge, the fire on its top, and the green of the city under it.
inline void bubble(Plate& p,const Sight& l,float F,const vector<float>& depth,V at,float wide,float fire=1,float part=1){
    if(at.y>-.3f)return;
    const V e=at-l.eye;const float z=dot(e,l.ahead);if(z<2.5f)return;
    const P q{960+F*dot(e,l.right)/z,408-F*dot(e,l.up)/z};if(q.x<0||q.y<0||q.x>=WIDTH||q.y>=HEIGHT)return;
    if(depth[size_t(clamp((q.y+p.oy)*p.s,0,p.h-1))*p.w+size_t(clamp(q.x*p.s,0,p.w-1))]<z)return;
    const float R=max(.9f,.5f*F*wide/z),far=part*expf(-z/120),near=ss(2.5f,9,z);
    // In a crowd of them each is a clear round skin with the light in a thin arc at its top.
    if(fire<1){
        const V top=V{1.5f,.55f,.14f}*(fire*ss(-60,-4,at.y))+V{.13f,.24f,.23f};const float flat=mix(1.f,.72f,ss(.15f,.6f,wide));
        p.disc(q,R,R*flat,V{.020f,.040f,.040f},.30f*far*near);p.disc(q,R,R*flat,top*.10f,far*near,true);
        if(R>1.6f){p.disc(q+P{.12f*R,-.62f*R*flat},R*.52f,R*.20f*flat,top,.75f*far*near,true);p.disc(q+P{-.34f*R,-.38f*R*flat},R*.16f,R*.14f,top,.8f*far*near,true);p.disc(q+P{-.1f*R,.66f*R*flat},R*.50f,R*.15f,{.06f,.20f,.17f},.5f*far*near,true);}
        else p.disc(q+P{0,-.3f*R},R*.5f,R*.4f,top,.5f*far*near,true);
        return;
    }
    p.disc(q,R,R*.86f,V{.010f,.016f,.016f},.35f*far*near);p.disc(q+P{0,-.45f*R},R*.75f,R*.40f,V{1.5f,.50f,.10f}*(fire*ss(-60,-4,at.y))+V{.16f,.27f,.26f}*(1-fire),.55f*far*near,true);p.disc(q+P{-.2f*R,.5f*R},R*.45f,R*.18f,{.10f,.26f,.24f},.35f*far*near,true);
}
// The air that was left in the cabin goes up out of its open end, past him.
inline void air(Plate& p,const Sight& l,float F,const vector<float>& depth,float t){
    RNG r{216};
    for(int i=0;i<340;i++){
        const float from=r(-.8f,4.6f),wide=.02f+.34f*sq(r())*r(),age=t-from;const V seat{r(-30,-2),r(-4,14),r(-15,15)};const float phase=r(0,TAU),turn=r(5,9);
        if(age<0)continue;
        const Section s=section(from);V at=s.out(seat);const float rise=10*Bubble::speed(wide/10);
        // Under the roof it runs along that to the end first.
        const float along=min(-seat.x,.75f*rise*age),up=max(0.f,age-along/(.75f*rise));at+=s.x*along+V{0,rise*up,0}+V{sinf(turn*age+phase),0,cosf(turn*age+phase)}*(.5f+wide);
        bubble(p,l,F,depth,at,wide);
    }
    // The engine takes air down with it, in its cowling and behind it. The water it drags along holds that back for a while.
    const Debris& d=sinking();constexpr float TORE=Debris::TEARS;
    for(int i=0;i<4200;i++){
        const float k=r(),from=k<.12f?r(Debris::SWINGS-.1f,TORE):k<.38f?TORE+.35f*sq(r()):TORE+3.4f*powf(r(),1.35f),wide=.05f+.85f*sq(sq(r())),lip=r(),x=k<.38f?r(-6,9):lip<.5f?r(-16,-9):r(-9,19),round=r(0,TAU),out=(k<.38f?r(5,9):lip<.5f?r(7.8f,9):r(3,7.4f))*(x>8?.6f:1.f),age=t-from;
        const V any{r(-1,1),r(-1,1),r(-1,1)};const uint32_t id=hash32(i*11+3);if(age<0)continue;
        const auto is=[&](float age){return Below::trails(d,from,{x,out*cosf(round),out*sinf(round)},age)+any*(3*sqrtf(age)*(from<TORE?.5f:1.f))+V{0,(Bubble::speed(wide)+5*expf(-.6f*age))*age,0}+Bubble::sway(wide,age,id);};
        // What it has only just let go is as fast as it is, and draws a line while the shutter is open.
        const V at=is(age),last=is(age+1/48.f);const float far=max(3.f,dot(at-l.eye,l.ahead));const V go=last-at;const int looks=age<.5f?std::clamp(int(F*sqrtf(dot(go,go))/far/max(1.f,.35f*F*wide/far)),1,6):1;
        for(int e=0;e<looks;e++)bubble(p,l,F,depth,at+go*(looks>1?e/(looks-1.f):0.f),wide,.30f,1/powf(looks,.7f));
    }
}
inline void dive(Plate& p,float t){
    const Sight l=p.pov==Plate::JACK?eyes(t):after(t);const Mesh m=gathered(t,p.pov==Plate::JACK);
    const vector<V> deep=l.ahead.y<.42f?city(p,l,t):vector<V>{};
    const auto ray=[&](float x,float y){return norm(l.right*((x-960)/LENS)+l.up*((408-y)/LENS)+l.ahead);};
    Below water(m,p.cache,t);water.shafts(ray,l.eye);
    // The lens opens for the dark city, and not for the fire that hangs in the water before it.
    const float veil=1/mix(1.f,3.f,ss(.1f,-.35f,l.ahead.y));const V night{.0022f,.0068f,.0074f};vector<float> depth(p.img.size(),700);
    p.box(0,0,WIDTH,HEIGHT,[&](V& out,float x,float y){
        const V d=ray(x,y);Hit h;const bool solid=m.cast<false>(l.eye,d,h)&&l.eye.y+d.y*h.t<0;const float up=d.y>.015f?-l.eye.y/d.y:1e9f;
        V behind=deep.empty()?night:mix(deep[size_t(clamp((y+p.oy)*p.s,0,p.h-1))*p.w+size_t(clamp(x*p.s,0,p.w-1))],night,ss(-.10f,.12f,d.y));
        float far=700;
        if(solid){far=h.t;const float thin=expf(-far/230);behind=water.shade(h,l.eye,d)*thin+mix(night,behind,.25f)*(1-thin);}
        else if(up<900){far=up;behind=mix(behind,water.surface(l.eye,d,p.px/LENS),expf(-up/210));}
        depth[size_t(&out-p.img.data())]=far;out=behind+water.haze(x,y,far)*veil;
    });
    air(p,l,LENS,depth,t);
    // His eyes are on what lies some metres off, and what drifts close by is soft. It runs out over its own edge.
    vector<float> soft(size_t(Below::GX)*Below::GY);
    for(int j=0;j<p.h;j++)for(int i=0;i<p.w;i++){const float blur=min(15.f,75*max(0.f,1/depth[size_t(j)*p.w+i]-.055f));float& c=soft[size_t(clamp((j/p.s-p.oy)/Below::CELL,0.f,Below::GY-1.f))*Below::GX+size_t(clamp(i/p.s/Below::CELL,0.f,Below::GX-1.f))];c=max(c,blur);}
    for(int pass=0;pass<2;pass++){const auto was=soft;for(int j=0;j<Below::GY;j++)for(int i=0;i<Below::GX;i++){float most=0,all=0,sum=0;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){const float c=was[size_t(std::clamp(j+b,0,Below::GY-1))*Below::GX+std::clamp(i+a,0,Below::GX-1)];most=max(most,c);sum+=c;all++;}soft[size_t(j)*Below::GX+i]=pass?sum/all:max(was[size_t(j)*Below::GX+i],most>10?most*.8f:0.f);}}
    // The light hangs in the water. The picture falls off into the dark on every side.
    Pyramid scatter;scatter.build(p.img,p.w,p.h,p.s,6);
    const float reveal=ss(-.05f,.36f,t),down=ss(.1f,-.35f,l.ahead.y);
    p.box(0,0,WIDTH,HEIGHT,[&](V& col,float x,float y){
        const float edge=mix(1.f,.16f,ss(.12f,1.15f,sq((x-960)/980)+sq((y-420)/520)));
        const float u=clamp(x/Below::CELL-.5f,0.f,Below::GX-1.01f),v=clamp(y/Below::CELL-.5f,0.f,Below::GY-1.01f);const size_t n=size_t(v)*Below::GX+size_t(u);
        const float blur=mix(mix(soft[n],soft[n+1],u-int(u)),mix(soft[n+Below::GX],soft[n+Below::GX+1],u-int(u)),v-int(v));
        if(blur>.8f)col=mix(col,V(scatter.at(x,y+p.oy,blur)),ss(.8f,2.f,blur));
        V c=col*.70f+scatter.at(x,y+p.oy,9)*.17f+scatter.at(x,y+p.oy,37)*.13f;
        c=c*(powf(luma(c)/(luma(c)+mix(.05f,.16f,down)),.75f)*mix(1.25f,3.4f,down));
        col=V{.002f,.005f,.006f}+c*V{mix(1.f,.82f,down),1,mix(1.f,1.02f,down)}*(reveal*edge);
    });
    p.snow(1450,1);
    RNG motes{116};
    for(int i=0;i<210;i++){
        const float z=motes(.45f,2),wide=motes(.02f,.10f),r=50*wide/z;     // two to ten millimetres, a hundred pixels to the unit at a metre
        const P at={960+motes(-860,860)/z+18*sinf(i+t),fract(motes()-t*.1f*Bubble::speed(wide)/z)*1000-90};
        p.disc(at,r,r,{.02f,.08f,.07f},.43f);p.disc(at+P{-.28f*r,.52f*r},r*.48f,r*.21f,V{.31f,.64f,.55f}+V{.6f,.15f,-.2f}*(1-down),.36f,true);
    }
}
// The same from the lens at the water line, under the line.
inline void recovery(Plate& p,float t){
    const Mesh m=gathered(t,false);const V eye=SPLIT;const auto ray=[&](float x,float y){return norm(V{x-960,408-y,-p.c.lens});};
    Below water(m,p.cache,t);water.shafts(ray,eye);vector<float> depth(p.img.size(),0);
    p.box(0,p.c.line-40,WIDTH,HEIGHT,[&](V& out,float x,float y){
        if(y<p.lap(x))return;
        const V d=ray(x,y);Hit h;const bool solid=m.cast<false>(eye,d,h);depth[size_t(&out-p.img.data())]=solid?h.t:700;
        if(solid){const float thin=expf(-max(0.f,h.t-150)/420);out=water.shade(h,eye,d)*thin+V{.010f,.027f,.026f}*(1-thin);}
        // Bright where it is near the fire. Farther off the lamps of the city are stronger, and it stays green.
        const V glow=water.haze(x,y,solid?h.t:700)*.5f;const float much=luma(glow);out+=glow*(much/(much+.07f));
    });
    air(p,Sight(eye,0,0,0),p.c.lens,depth,t);
}
}
