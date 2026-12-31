#pragma once
#include "model.h"
// What lives in the water round the city: the bodies and their skin. Where each of them is, and when, is in shoal.h.
// All are animals of the North Atlantic, in their own size and shape: ten units are a metre.
namespace Fauna {
enum Kind:uint8_t {HERRING,SAITHE,COD,REDFISH,BASKING,KINDS};
enum Part:uint32_t {BODY,FIN,TAIL,PARTS};
// The outline, in parts of the length from the snout to the fork of the tail: how far the back, the belly and the side
// stand off the line through the middle. Taken from photographs of each (REF-36 in the register).
struct Rib {float at,back,belly,side;};
struct Fin {float from,to,high,front,low,rake;bool under;};                 // along the body; how high, where along it, what is left of that at its end, and how far it leans back
struct Pair {float at,y,length,wide,down,back;};                            // breast and belly fins, one on each side
struct Tail {float up,down,reachUp,reachDown,fork;};
struct Eye {float at,y,r;};
struct Build {float length;vector<Rib> rib;vector<Fin> fin;vector<Pair> pair;Tail tail;Eye eye;float gill,wave;};      // `wave`: lengths of the body to one wave along it
inline const Build& build(int kind){
    static const Build ALL[KINDS]={
        // Clupea harengus, 30 cm. Slender and flat-sided, one fin on the back, a deep fork.
        {3.0f,{{0,.004f,.004f,.004f},{.04f,.026f,.030f,.017f},{.10f,.047f,.056f,.029f},{.20f,.068f,.083f,.040f},{.32f,.080f,.100f,.046f},{.45f,.082f,.105f,.046f},{.58f,.073f,.094f,.040f},{.72f,.052f,.064f,.028f},{.84f,.032f,.034f,.015f},{.93f,.026f,.027f,.007f},{.96f,.028f,.029f,.004f}},
            {{.46f,.58f,.090f,.22f,.35f,.35f,false},{.73f,.87f,.032f,.12f,.45f,.5f,true}},{{.215f,-.62f,.125f,.036f,.75f,.9f},{.51f,-.92f,.070f,.030f,.55f,.9f}},{.135f,.150f,.165f,.180f,.045f},{.078f,.012f,.021f},.215f,1.0f},
        // Pollachius virens, 85 cm. Three fins on the back, two under it, dark above a straight pale line.
        {8.5f,{{0,.004f,.006f,.005f},{.04f,.026f,.032f,.020f},{.12f,.056f,.062f,.041f},{.22f,.082f,.092f,.056f},{.34f,.094f,.112f,.062f},{.46f,.090f,.110f,.058f},{.60f,.068f,.082f,.043f},{.74f,.045f,.052f,.028f},{.86f,.029f,.030f,.016f},{.94f,.028f,.028f,.009f},{.97f,.030f,.030f,.004f}},
            {{.32f,.44f,.085f,.25f,.25f,.45f,false},{.47f,.66f,.072f,.18f,.25f,.5f,false},{.69f,.83f,.058f,.25f,.30f,.5f,false},{.44f,.66f,.074f,.20f,.25f,.5f,true},{.69f,.83f,.056f,.25f,.30f,.5f,true}},
            {{.265f,-.05f,.125f,.042f,.25f,1.f},{.245f,-.93f,.060f,.024f,.5f,.9f}},{.125f,.125f,.105f,.105f,.045f},{.092f,.022f,.020f},.235f,1.0f},
        // Gadus morhua, 90 cm. A heavy head and belly, a pale curved line, a square tail.
        {9.0f,{{0,.010f,.012f,.010f},{.03f,.030f,.036f,.030f},{.10f,.064f,.066f,.056f},{.20f,.094f,.096f,.074f},{.31f,.106f,.122f,.079f},{.43f,.096f,.120f,.069f},{.56f,.072f,.084f,.049f},{.70f,.046f,.052f,.030f},{.83f,.029f,.030f,.017f},{.92f,.026f,.026f,.010f},{.96f,.030f,.030f,.004f}},
            {{.30f,.43f,.092f,.35f,.45f,.35f,false},{.45f,.62f,.080f,.25f,.40f,.4f,false},{.65f,.79f,.062f,.30f,.45f,.4f,false},{.48f,.64f,.074f,.30f,.40f,.4f,true},{.66f,.79f,.058f,.30f,.45f,.4f,true}},
            {{.27f,.02f,.130f,.055f,.30f,1.f},{.235f,-.95f,.085f,.026f,.6f,.8f}},{.100f,.100f,.085f,.085f,.075f},{.088f,.045f,.020f},.235f,1.05f},
        // Sebastes norvegicus, 45 cm. Red and deep, with a great eye and a long fin of spines.
        {4.5f,{{0,.012f,.014f,.010f},{.05f,.052f,.052f,.034f},{.13f,.100f,.092f,.060f},{.23f,.140f,.128f,.076f},{.35f,.152f,.150f,.080f},{.48f,.134f,.140f,.070f},{.61f,.102f,.108f,.052f},{.74f,.064f,.066f,.032f},{.85f,.044f,.044f,.019f},{.93f,.042f,.042f,.010f},{.96f,.046f,.046f,.004f}},
            {{.23f,.58f,.098f,.25f,.55f,.25f,false},{.585f,.79f,.105f,.35f,.35f,.4f,false},{.60f,.74f,.105f,.35f,.35f,.4f,true}},
            {{.29f,-.25f,.200f,.095f,.35f,1.f},{.34f,-.95f,.130f,.050f,.55f,.8f}},{.130f,.130f,.115f,.115f,.090f},{.118f,.050f,.040f},.29f,1.1f},
        // Cetorhinus maximus, 7 m. A pointed snout, gill slits almost all the way round, a high fin, a half-moon of a tail.
        {70.f,{{0,.006f,.006f,.006f},{.025f,.019f,.016f,.017f},{.06f,.034f,.028f,.030f},{.10f,.048f,.054f,.046f},{.17f,.066f,.078f,.064f},{.26f,.080f,.088f,.074f},{.38f,.086f,.088f,.076f},{.52f,.074f,.078f,.066f},{.66f,.052f,.054f,.046f},{.79f,.031f,.031f,.031f},{.89f,.019f,.019f,.027f},{.96f,.018f,.018f,.014f}},
            {{.375f,.52f,.118f,.50f,.10f,.62f,false},{.735f,.785f,.028f,.45f,.10f,.8f,false},{.775f,.82f,.026f,.45f,.10f,.8f,true}},
            {{.275f,-.62f,.165f,.074f,.62f,.75f},{.615f,-.85f,.060f,.046f,.60f,.8f}},{.190f,.115f,.150f,.080f,.030f},{.055f,.10f,.0062f},.20f,.85f}};
    return ALL[kind];
}
// The outline there, smooth through all of the points.
inline Rib rib(const Build& b,float u){
    const auto& r=b.rib;const int n=r.size();u=clamp(u,0,r.back().at);int k=0;while(k+2<n&&u>r[k+1].at)k++;
    const auto pass=[&](float Rib::*m){
        const auto slope=[&](int i){const int a=max(0,i-1),c=min(n-1,i+1);return (r[c].*m-r[a].*m)/(r[c].at-r[a].at);};
        const float h=r[k+1].at-r[k].at,t=clamp((u-r[k].at)/h),t2=t*t,t3=t2*t;
        // The snout is round: there it goes with the root.
        if(k==0)return mix(r[0].*m,r[1].*m,powf(t,.62f));
        return max(.0008f,(2*t3-3*t2+1)*(r[k].*m)+(t3-2*t2+t)*h*slope(k)+(3*t2-2*t3)*(r[k+1].*m)+(t3-t2)*h*slope(k+1));};
    return{u,pass(&Rib::back),pass(&Rib::belly),pass(&Rib::side)};
}
// How a fish is at one moment. `beat` counts the strokes of its tail; `turn` is how much its way bends, in radians to the length.
struct Pose {V at,ahead{0,0,-1},up{0,1,0};float beat=0,push=1,turn=0,size=1;};
// The way from its middle to where its backbone is, sideways, in lengths. A wave runs down it and grows towards the tail, as it does in every
// fish that swims with its tail (Videler and Hess 1984 for saithe and mackerel).
inline float sway(const Build& b,const Pose& q,float u){
    const float w=(.020f-.0825f*u+.1625f*u*u)*q.push;return w*sinf(TAU*(q.beat-u/b.wave))-.5f*q.turn*sq(max(0.f,u-.30f))+.20f*q.turn*sq(max(0.f,.30f-u))*-1;}

// `fine`: 0 from afar, 1 in the middle, 2 near by.
inline void fish(Builder& out,int kind,const Pose& q,int fine){
    const Build& b=build(kind);const float L=b.length*q.size;const V up=norm(q.up-q.ahead*dot(q.up,q.ahead)),side=cross(q.ahead,up);constexpr float MID=.42f;
    const auto spine=[&](float u,V& p,V& z){
        const float e=.01f,s=sway(b,q,u),d=(sway(b,q,u+e)-sway(b,q,u-e))/(2*e);p=q.at+(q.ahead*(MID-u)+side*s)*L;z=norm(side+q.ahead*d);};
    out.O={};out.X={1,0,0};out.Y={0,1,0};out.Z={0,0,1};out.k=1;
    const int rings=fine==2?26:fine==1?9:4,round=fine==2?14:fine==1?6:4;const bool silver=kind==HERRING||kind==SAITHE;
    struct Dot {V p,n;P uv;};static thread_local vector<Dot> dot_;dot_.resize(size_t(rings+1)*round);const uint32_t id=PARTS*kind;const float end=b.rib.back().at;
    for(int i=0;i<=rings;i++){
        const float g=float(i)/rings,u=fine?end*(.55f*g+.45f*g*g):end*g*(1.3f-.3f*g);const Rib r=rib(b,u),s=rib(b,min(end,u+.012f)),t=rib(b,max(0.f,u-.012f));V p,z;spine(u,p,z);
        const float gap=max(.004f,s.at-t.at),taper=(s.back+s.belly+2*s.side-t.back-t.belly-2*t.side)/(4*gap);
        for(int k=0;k<round;k++){
            const float a=TAU*k/round,y=sinf(a),x=cosf(a),high=y>0?r.back:r.belly;Dot& o=dot_[size_t(i)*round+k];
            o.p=p+(up*(y*high)+z*(x*r.side))*L;V n=norm(z*(x/max(.002f,r.side))+up*(y/max(.002f,high)));n=norm(n+q.ahead*taper);
            // The crystals in the skin of a silver fish stand upright, whatever the curve of the body is: its side is one mirror.
            if(silver)n=norm(mix(n,z*(x>0?1.f:-1.f)+up*(.22f*y),.80f*ss(1.0f,.70f,fabsf(y))));
            o.n=n;o.uv={u,y};}}
    out.id=id+BODY;const auto put=[&](const Dot& a,const Dot& c,const Dot& e){out.smoothTri(a.p,c.p,e.p,a.n,c.n,e.n,a.uv,c.uv,e.uv);};
    for(int i=0;i<rings;i++)for(int k=0;k<round;k++){const Dot &a=dot_[size_t(i)*round+k],&c=dot_[size_t(i)*round+(k+1)%round],&d=dot_[size_t(i+1)*round+k],&e=dot_[size_t(i+1)*round+(k+1)%round];put(a,c,e);put(a,e,d);}
    // Fins are thin sheets. They bend with the body under them, and their tips trail behind it.
    const auto sheet=[&](auto at,int along,int out_,uint32_t part){
        out.id=id+part;vector<Dot> g(size_t(along+1)*(out_+1));for(int i=0;i<=along;i++)for(int k=0;k<=out_;k++){Dot& o=g[size_t(i)*(out_+1)+k];o.p=at(float(i)/along,float(k)/out_);o.uv={float(i)/along,float(k)/out_};}
        const auto of=[&](int i,int k)->Dot&{return g[size_t(std::clamp(i,0,along))*(out_+1)+std::clamp(k,0,out_)];};
        for(int i=0;i<=along;i++)for(int k=0;k<=out_;k++)of(i,k).n=norm(cross(of(i+1,k).p-of(i-1,k).p,of(i,k+1).p-of(i,k-1).p)+side*1e-5f);
        for(int i=0;i<along;i++)for(int k=0;k<out_;k++){put(of(i,k),of(i+1,k),of(i+1,k+1));put(of(i,k),of(i+1,k+1),of(i,k+1));}};
    const Tail& T=b.tail;
    sheet([&](float v,float w){                                               // v from the lower tip to the upper, w from the root to the edge
        const float s=2*v-1,a=fabsf(s),span=s>0?T.up:T.down,reach=s>0?T.reachUp:T.reachDown;const Rib r=rib(b,end);
        const float edge=mix(T.fork,reach,powf(a,1.45f)),u=end-.02f+w*(edge+.02f),y=mix(s*(s>0?r.back:r.belly),s*span*(1-.10f*(1-a)),powf(w,mix(1.f,.72f,a)));
        V p,z;spine(u,p,z);return p+up*(y*L);},fine==2?14:fine==1?6:4,fine==2?4:fine==1?2:1,TAIL);
    if(!fine)return;
    for(const Fin& f:b.fin)sheet([&](float v,float w){
        const float u=f.from+(f.to-f.from)*v,h=f.high*min(1.f,powf(v/f.front,.75f))*mix(1.f,f.low,ss(f.front,1,v)),lean=u+w*h*f.rake;const Rib r=rib(b,u);
        V p,z;spine(lean,p,z);const float y=(f.under?-r.belly:r.back)*.94f+(f.under?-h:h)*w;return p+up*(y*L);},fine==2?9:4,fine==2?3:1,FIN);
    if(fine<2&&kind!=BASKING)return;
    for(const Pair& f:b.pair)for(int s:{-1,1})sheet([&](float v,float w){      // v across the blade, w out along it
        const Rib r=rib(b,f.at);const float y=f.y*(f.y<0?r.belly:r.back),x=r.side*sqrtf(max(0.f,1-f.y*f.y))*.92f;
        const float blade=f.wide*(kind==BASKING?mix(1.f,.30f,powf(w,1.2f)):sinf(PI*min(1.f,.30f+.62f*w)))*(v-.35f),sweep=w*f.length*f.back*.72f+blade,paddle=kind==BASKING?.04f*sinf(TAU*q.beat*.5f):.10f*sinf(TAU*(q.beat*.37f)+f.at*9);
        V p,z;spine(f.at+sweep,p,z);const float out_=w*f.length*.72f;return p+(up*(y-out_*(f.down+paddle))+z*(s*(x+out_*(1-.45f*f.down))))*L;},fine==2?5:3,fine==2?6:3,FIN);
}

// ---- jellyfish --------------------------------------------------------
// Cyanea capillata, the lion's mane, and Aurelia, the moon jelly. The bell draws together quickly and opens slowly, and every stroke lifts it a
// little. What hangs from it only trails: it is where the bell was, and goes where the water takes it.
struct Jelly {V at,axis{0,1,0};float wide=4,beat=0,trail=1,seconds=0;uint32_t seed=1;bool mane=true;};
enum Gel:uint32_t {BELL,ARMS,STRING,MOON,VEIL,GELS};
inline float squeeze(float beat){const float x=fract(beat);return x<.32f?ss(0,.32f,x):1-ss(.32f,1.f,x);}
// The water is never quite still. `a` tells one thread from the next: neighbours go almost the same way.
inline V wander(float a,float s,float t){return V{field.n(a,s-t)+.45f*field.n(a+31,2.3f*s-1.4f*t),.4f*field.n(a+57,s-t),field.n(a+83,s-t)+.45f*field.n(a+97,2.3f*s-1.4f*t)};}
// `px`: how wide a pixel is there. A thread thinner than that is drawn as wide and so much fainter.
inline void jelly(Mesh& m,const Jelly& q,int fine,float px=0){
    Builder b(m);b.mat=JELLY;const V up=norm(q.axis);V x=norm(cross(up,fabsf(up.x)<.8f?V{1,0,0}:V{0,0,1})),z=cross(x,up);
    const float R=.5f*q.wide,in=squeeze(q.beat),late=squeeze(q.beat-.10f);const int seg=fine?64:24,rows=fine?18:8;
    // The bell: a low dome whose rim, cut into eight lobes and those again, folds under as it closes.
    const auto dome=[&](float s,float a)->V{
        const float lobe=q.mane?.5f+.5f*cosf(8*a):.5f+.5f*cosf(8*a)*.3f,cut=q.mane?.17f*(1-lobe)+.05f*(1-fabsf(cosf(16*a))):.03f*(1-fabsf(cosf(8*a)));
        const float reach=s*(1-cut*ss(.62f,1,s)),pull=mix(in,late,ss(.5f,1,s)),r=sinf(min(1.62f,reach*mix(1.42f,1.60f,pull)))*mix(1.f,.80f,pull)*(1-.16f*pull*ss(.75f,1,s)),y=(q.mane?mix(.74f,.98f,pull):mix(.50f,.70f,pull))*(cosf(reach*mix(1.52f,1.92f,pull)))-.10f*ss(.8f,1,s)*sinf(8*a+3*q.seconds)*.25f;
        const V f=wander(q.seed*7+1.3f*cosf(a)+1.3f*sinf(a),s,q.seconds*.4f)*(.05f*s*s);
        return q.at+(x*(r*cosf(a))+z*(r*sinf(a))+up*y+f)*R;};
    const auto sheet=[&](auto at,int along,int out,uint32_t id){
        b.id=id;struct Dot {V p,n;};vector<Dot> g(size_t(along+1)*(out+1));for(int i=0;i<=along;i++)for(int k=0;k<=out;k++)g[size_t(i)*(out+1)+k].p=at(float(i)/along,float(k)/out);
        const auto of=[&](int i,int k)->Dot&{return g[size_t(std::clamp(i,0,along))*(out+1)+std::clamp(k,0,out)];};
        for(int i=0;i<=along;i++)for(int k=0;k<=out;k++)of(i,k).n=norm(cross(of(i+1,k).p-of(i-1,k).p,of(i,k+1).p-of(i,k-1).p)+up*1e-6f);
        for(int i=0;i<along;i++)for(int k=0;k<out;k++){const P A={float(i)/along,float(k)/out},B={float(i+1)/along,A.y},C={B.x,float(k+1)/out},D={A.x,C.y};
            b.smoothTri(of(i,k).p,of(i+1,k).p,of(i+1,k+1).p,of(i,k).n,of(i+1,k).n,of(i+1,k+1).n,A,B,C);b.smoothTri(of(i,k).p,of(i+1,k+1).p,of(i,k+1).p,of(i,k).n,of(i+1,k+1).n,of(i,k+1).n,A,C,D);}};
    sheet([&](float a,float s){return dome(max(.002f,s),TAU*a);},seg,rows,q.mane?BELL:MOON);
    // Its way through the water: what hangs `s` bells below was with the bell that much earlier, and the water has carried it aside since.
    const auto hang=[&](V from,float s,float loose,float a){
        const float far=s/(1+.22f*s);const V all=wander(q.seed*7.f,s*.42f,q.seconds*.12f),own=wander(q.seed*7+11+a,s*.85f,q.seconds*.17f);
        return from+(up*(-2*s*(1-.05f*loose*far))+(all*(1.5f*far)+own*(loose*far))+(x*.62f+z*.40f)*(q.trail*.34f*s*far))*R;};
    // The arms round its mouth: curtains with a hem far too long for them, in folds and rags.
    const int curtains=q.mane?8:4;
    for(int c=0;c<curtains;c++){const float a0=TAU*(c+.5f)/curtains;
        sheet([&](float v,float w){
            const float rag=q.mane?.55f+.45f*field.n(v*7+c*9,q.seed)+.30f*field.n(v*23+c*5,3):1,s=w*(q.mane?1.25f:.80f)*(.80f+.4f*rnd(q.seed*31+c))*(q.mane?rag+.35f:1-1.2f*sq(v-.5f)),frill=(.03f+.26f*w)*(q.mane?1.f:.42f),a=a0+(v-.5f)*(q.mane?1.1f:.5f)*(1+.5f*w)*(q.mane?1.f:1-.75f*w);
            const float fold=sinf(v*(q.mane?37.f:12.f)+c*2+4.1f*w+1.5f*sinf(5*w+c))+.6f*sinf(v*71+c*5-7*w)+.8f*field.n(v*11+c*3,w*5+q.seed);const float r=(q.mane?.26f:.16f)+.16f*w*(q.mane?1.f:-.4f)+frill*.60f*fold;
            const V root=q.at+(x*(r*cosf(a))+z*(r*sinf(a))+up*.12f)*R;return hang(root,s,.35f,.8f*cosf(a)+.3f*v);},fine?(q.mane?72:20):12,fine?20:7,q.mane?ARMS:VEIL);}
    if(!q.mane){                                                              // a fringe, short and fine
        for(int k=0;k<(fine?96:24);k++){const float a=TAU*k/(fine?96:24);const V root=dome(.985f,a);b.id=STRING+GELS*20;V last=root;
            for(int i=1;i<=4;i++){const float s=.05f*i;const V p=hang(root,s,1.6f,k*.21f);const V w=norm(cross(p-last,up+x*.3f))*(.006f*R);b.tri(last-w,last+w,p+w,{0,s},{1,s},{1,s});b.tri(last-w,p+w,p-w,{0,s},{1,s},{0,s});last=p;}}
        return;}
    // Eight bundles of threads. The longest are ten bells long, and no two alike.
    const int threads=fine?24:7,links=fine?34:14;const float real=.011f*R,seen=max(real,.45f*px);b.id=STRING+GELS*uint32_t(31.5f*min(1.f,real/seen*(fine?1.f:1.8f)));
    for(int c=0;c<8;c++)for(int k=0;k<threads;k++){
        const uint32_t h=hash32(q.seed*977+c*61+k);const float a=TAU*(c+.5f)/8+(rnd(h)-.5f)*.62f,far=2.f+8*sq(rnd(h+1));const float from=(.40f+.22f*rnd(h+2))*mix(1.f,.80f,in);const V root=q.at+(x*(from*cosf(a))+z*(from*sinf(a))+up*.20f)*R;V last=root;      // from under the bell, not from its rim
        for(int i=1;i<=links;i++){const float g=float(i)/links,s=far*.5f*g*(.6f+.4f*g);const V p=hang(root,s,.55f+.35f*rnd(h+3),2.1f*c+1.1f*rnd(h+4));
            const V go=norm(p-last),w=norm(cross(go,V{.3f,.2f,1}))*(seen*(1-.6f*g)),e=cross(go,w);const float t0=float(i-1)/links;
            b.tri(last-w,last+w,p+w,{0,t0},{1,t0},{1,g});b.tri(last-w,p+w,p-w,{0,t0},{1,g},{0,g});if(fine){b.tri(last-e,last+e,p+e,{0,t0},{1,t0},{1,g});b.tri(last-e,p+e,p-e,{0,t0},{1,g},{0,g});}
            last=p;}}
}

// ---- skin -------------------------------------------------------------
// `mirror`: how much of it is silver. `thin`: how much light comes through from behind.
struct Look {V ink;float mirror=0,shine=.25f,power=30,thin=0;};
inline Look look(uint32_t id,P uv,float px,V q){
    const int kind=id/PARTS,part=id%PARTS;const Build& b=build(kind);const float u=uv.x,y=uv.y,L=b.length;Look o;
    static const V BACK[KINDS]={{.020f,.052f,.060f},{.030f,.040f,.034f},{.115f,.100f,.052f},{.46f,.070f,.030f},{.088f,.094f,.092f}},BELLY[KINDS]={{.62f,.66f,.66f},{.50f,.53f,.52f},{.56f,.54f,.46f},{.62f,.26f,.17f},{.150f,.155f,.150f}};
    if(part!=BODY){                                                           // skin between rays
        const float rays=ss(.35f,.10f,px*30/L),line=.72f+.28f*sinf((part==TAIL?u*46:u*38)*TAU*.5f);
        static const V SKIN[KINDS]={{.13f,.14f,.13f},{.070f,.080f,.070f},{.15f,.125f,.070f},{.44f,.085f,.040f},{.090f,.096f,.094f}};
        o.ink=SKIN[kind]*mix(1.f,line,rays);o.thin=kind==BASKING?0:.55f;o.shine=.12f;return o;}
    const float edge=kind==COD?-.15f+.10f*sinf(u*9):kind==REDFISH?-.45f:kind==BASKING?-.70f:.30f,back=ss(edge-.22f,edge+.28f,y);
    o.ink=mix(BELLY[kind],BACK[kind],back);
    // Rows of scales, each a little plate that lies at an angle of its own.
    const float high=rib(b,u).back+rib(b,u).belly,near_=ss(.010f,.003f,px/L);
    if(near_>0&&kind!=BASKING){
        const float s=kind==HERRING?.019f:kind==REDFISH?.017f:.0085f,row=floorf(y*high*.5f/s),along=u/s+.5f*(int(row)&1);const float own=rnd(hash32(uint32_t(int(floorf(along))*7919+int(row)*104729)));
        const float cx=fract(along)-.5f,cy=fract(y*high*.5f/s)-.5f,rim=ss(.30f,.52f,len(P{cx+.18f,cy}));const float on=near_*ss(b.gill,b.gill+.03f,u);
        o.ink=o.ink*(1+on*((own-.5f)*(kind==HERRING?.55f:.22f)-.34f*rim));}
    if(kind==HERRING||kind==SAITHE)o.mirror=(kind==HERRING?.92f:.55f)*(1-back)*ss(-1.02f,-.72f,y)*ss(.02f,.07f,u),o.shine=.4f,o.power=60;
    if(kind==SAITHE||kind==COD){                                               // the line along the side, straight in one and bowed in the other
        const float at=kind==COD?.12f+.42f*ss(.62f,.28f,u):.10f+.06f*ss(.5f,.2f,u);o.ink=mix(o.ink,V{.60f,.60f,.52f},.75f*ss(.055f+px/L*8,.02f,fabsf(y-at))*ss(.20f,.27f,u));}
    if(kind==COD)o.ink=o.ink*mix(1.f,.52f+.95f*ss(-.12f,.30f,fbm3(V{q.x*.0f+u*46,y*7,3},3)),ss(-.75f,-.1f,y));                                                         // spots of brown on it
    if(kind==REDFISH)o.ink=o.ink*(1-.32f*ss(.05f,.35f,fbm3(V{u*15,y*2.2f,7},3)));
    if(kind==BASKING){                                                        // grey and brown, blotched, scarred, and paler round the mouth
        const float a=fbm3(V{u*17,y*2.6f,1},4),c=fbm3(V{u*60,y*9,5},3);o.ink=o.ink*(1+.75f*a+.40f*c);o.ink=mix(o.ink,V{.26f,.25f,.225f},.55f*ss(.16f,.42f,a+.4f*c)*ss(-.6f,.5f,y));
        for(int k=0;k<5;k++){const float at=.178f+.0195f*k+.012f*sq(y);o.ink=o.ink*(1-.86f*ss(.0032f+px/L,.0008f,fabsf(u-at))*ss(.86f,.62f,fabsf(y+.10f)));}
        o.ink=o.ink*(1-.75f*ss(.0040f+px/L,.001f,fabsf(y*high*.5f+.012f-.10f*(u-.085f)))*ss(.022f,.032f,u)*ss(.135f,.115f,u));o.shine=.18f;o.power=22;
    }else o.ink=o.ink*(1-.55f*ss(.0065f+px/L,.001f,fabsf(u-(b.gill-.045f*y*y)))*ss(.95f,.7f,fabsf(y)));                                                                 // the cover of the gills
    const float ey=(y>0?y*rib(b,u).back:y*rib(b,u).belly)-b.eye.y,e=len(P{u-b.eye.at,ey})/b.eye.r;
    if(e<1.15f){const float s=max(.10f,px/L/b.eye.r);o.ink=mix(e<.56f?V{.004f,.005f,.006f}:kind==BASKING?V{.05f,.05f,.045f}:kind==COD?V{.30f,.24f,.12f}:V{.52f,.52f,.42f},o.ink,ss(1.f-s,1.f+s,e));o.mirror*=ss(.9f,1.1f,e);o.shine=.8f;o.power=90;}
    return o;
}
}
