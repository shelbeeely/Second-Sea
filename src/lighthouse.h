#pragma once
#include "bolt.h"
// Set dressing and light rigs for the traced world, one per shot.
void Plate::stage(){
    rig.seconds=c.t;rig.lamp=c.power;rig.gate=c.gate;rig.berth=c.berth;rig.city=c.city;
    if(c.size<=0)return;
    const World& w=world();
    auto put=[&](const Mesh& m,V at={},float yaw=0,float roll=0){set.all.push_back(Instance::turned(m,at,yaw,roll));};
    put(w.tower);put(w.rock);put(w.lens,{},c.spin());
    if(c.shot==6){
        float slide=c.gate*31;
        put(w.doorL,World::GATE+V{-slide,0,World::GATE_Z-9});
        put(w.doorR,World::GATE+V{slide,0,World::GATE_Z-9});
        set.all.push_back(dive.stand(w.pod));put(w.line);
        const Sights& s=sights();put(s.gauge);put(s.mouth);
        s.perched(set.all,c.t);
        if(s.sinking(c.t))set.all.push_back(s.sink(c.t));
        if(Sights::reaching(c.t)){Sights::arm(limb,dive,c.t);put(limb);}
    }
    if(c.shot==0){
        // The solver's anchor rides the same swell. Position is fixed at sea.
        auto motion=readData<float>(cache+"/buoy.bin",144*4);
        const float* q=motion.data()+c.frame*4;
        V at=V{-360,SEA,905};
        float swell=ocean.height({at.x,at.z},14);
        at=at+V{q[0]*World::BUOY,swell-3.2f,0};
        put(w.buoy,at,.5f,-q[2]);
        Instance hull=set.all.back(),t=Instance::turned(w.tongue,{},.5f,-q[3]);
        t.at=hull.at+hull.out({0,1.60f*World::BUOY,0});set.all.push_back(t);
    }
    // Key light directions are authored against the camera, then turned into
    // the tower's own frame.
    auto aim=[&](V d){d=norm(d);return cam.right*d.x+V{0,d.y,0}+cam.fwd*d.z;};
    if(c.shot==6){
        rig.dir=aim({.66f,.42f,.10f});rig.key=V{.40f,.55f,.66f}*(1.15f+2.6f*squall);
        rig.zenith={.018f,.040f,.066f};rig.skyline={.080f,.150f,.190f};rig.ground={.010f,.026f,.036f};rig.thin=1.f/11000;
    }else if(c.shot==1){
        // For a moment the strike is the key light: behind her on the left, behind her on
        // the right, then on her left wing. It changes places only while none burns.
        const V from=norm(V{-.70f,.50f,-.50f}),bolt=norm(c.t<7.3f?V{-.90f,.30f,.30f}:c.t<8.5f?V{.92f,.30f,.25f}:V{-.68f,.48f,-.55f});
        rig.dir=aim(mix(from,bolt,squall/(squall+.12f)));rig.key=V{.40f,.55f,.63f}*1.75f+V{.62f,.80f,1}*(6.5f*squall);
        rig.zenith=V{.045f,.078f,.098f}*(1+3*squall);rig.skyline=V{.120f,.185f,.215f}*(1+3*squall);rig.ground={.012f,.022f,.028f};rig.thin=1.f/26000;
    }else{
        rig.dir=aim({-.74f,.46f,-.12f});rig.key=V{.42f,.58f,.66f}*(.80f+2.2f*squall);
        rig.zenith={.040f,.072f,.094f};rig.skyline={.120f,.180f,.205f};rig.ground={.014f,.030f,.038f};rig.thin=1.f/7600;
    }
}

// Where the swell breaks on the rock it throws up spray: a soft cloud with drops in it.
// By itself it is hardly paler than the night. The side the beam passes over glows warm,
// one after the other as it turns, and lightning catches all of it.
void Plate::spray(){
    const float k=c.size,fall=85;
    for(int i=0;i<20;i++){
        RNG r{7700u+131u*i};
        const float a=r(-1.8f,1.8f),out=r(112,150),every=r(2.7f,4.4f),T=c.t/every+r(),age=fract(T)*every;
        RNG q{hash32(i*7919+uint32_t(T)*104729)};         // each time a little different
        const float up=q(62,112),life=2*up/fall,u=age/life;if(u>=1)continue;
        const V away=cam.right*sinf(a)-cam.fwd*cosf(a),foot=away*out+V{0,SEA+2,0},wind=cam.right*-15.f;
        const V light=V{.10f,.155f,.18f}+V{1,.62f,.29f}*(c.power*(.05f+.62f*expf(-sq((a-c.turn)/.6f))))+V{.72f,.92f,1.06f}*(.85f*min(squall,1.3f));
        auto at=[&](float v,float w,float side,float off,float t){return cam.project(foot+wind*t+cam.right*(off+side*t)+away*(w*t)+V{0,max(-3.f,v*t-.5f*fall*t*t),0});};
        const float show=ss(0,.16f,u)*ss(1,.45f,u),rise=up*age-.5f*fall*age*age;
        const P o=cam.project(foot+wind*age+away*(8*age)+V{0,rise*.45f,0});
        glow(o,(20+26*age)*k,(10+rise*.75f)*k,light*(.26f*show));
        for(int n=0;n<34;n++){
            const float v=up*q(.45f,1.08f),w=q(2,22),side=q(-12,12),off=q(-13,13),big=q(.45f,1.15f);
            line(at(v,w,side,off,age),at(v,w,side,off,max(0.f,age-.045f)),big*k,light,.42f*show,true,.6f);
        }
    }
}

template<class Keep> void Plate::trace(const Scene& scene,const View& view,const Rig& g,float x0,float y0,float x1,float y1,int spp,Keep keep){
    int a=max(0,int(x0*s)),b=min(w,int(x1*s)+1),top=max(0,int(y0*s)),bot=min(h,int(y1*s)+1);
    for(int j=top;j<bot;j++)for(int i=a;i<b;i++){
        V sum;float cover=0;
        for(int k=0;k<spp;k++){
            // R2 sequence, rotated per pixel. No two workers share a stream.
            uint32_t seed=hash32(i*73856093u^j*19349663u^uint32_t(c.frame)*83492791u)+k*4099u;
            float jx=fract(rnd(hash32(i+j*w))+.7548777f*(k+1)),jy=fract(rnd(hash32(i+j*w)+7)+.5698403f*(k+1));
            float x=(i+jx)*px,y=(j+jy)*px;
            V d=view.ray(x,y);Hit hit;
            if(!scene.nearest(view.eye,d,hit)){if(k==2&&cover==0)break;continue;}
            V p=view.eye+d*hit.t;
            if(!keep(p,x,y))continue;
            Shader shader{scene,g,seed};
            V col=shader.fog(shader.shade(view.eye,d,hit),hit.t);
            float peak=max({col.x,col.y,col.z});
            sum+=col*min(1.f,22/(peak+1e-5f));cover++;
        }
        if(cover>0){V& p=pix(i,j);p=mix(p,sum/cover,cover/spp);}
    }
}

void Plate::lighthouse(){
    if(c.size<=0)return;
    const float k=c.size;
    rig.haze=haze;
    if(c.shot==1){
        trace(set,cam,rig,0,0,WIDTH,HEIGHT,6,[](V,float,float){return true;});
        hits();
        return;
    }
    // Clip against the swell at the point of contact, not a flat line.
    auto dry=[&](V p,float,float y){return p.y>SEA+ocean.height({p.x,p.z},4)-1&&(c.shot!=6||y<c.line+40);};
    trace(set,cam,rig,c.lamp.x-190*k,c.lamp.y-160*k,c.lamp.x+190*k,min(c.lamp.y+415*k,float(HEIGHT)),7,dry);
    if(c.shot==0){
        P o=cam.project({-360,SEA,905});
        trace(set,cam,rig,o.x-90,o.y-130,o.x+90,o.y+40,7,dry);
        spray();
    }
}

// The same building below the lens waterline: foundation, reef, pressure lock
// and the bathysphere on its way out, seen through water lit by the city.
void Plate::drowned(){
    if(c.shot!=6)return;
    Rig g=rig;g.under=true;g.haze={};g.dir=norm(V{.25f,.95f,.30f});
    g.key=V{.16f,.62f,.72f}*(1.5f*day);g.zenith=V{.030f,.150f,.180f}*day;g.ground=V{.016f,.420f,.230f}*c.city;
    g.mark[0]=c.mark[0];g.mark[1]=c.mark[1];std::copy(c.arch,c.arch+5,g.arch);g.spot=dive.glow();g.beam=dive.beam;g.at=dive.head;
    vector<float> stop(img.size(),1e6f);                         // where the water ends, for the beam
    const float k=c.size;const int spp=6;
    // The rock dissolves into the water itself, never into the streets behind.
    int a=max(0,int((c.lamp.x-640*k)*s)),b=min(w,int((c.lamp.x+760*k)*s)+1),top=max(0,int((c.line-(c.held?90:30))*s));
    for(int j=top;j<h;j++)for(int i=a;i<b;i++){
        if((j+.5f)*px<lap((i+.5f)*px))continue;
        V sum,mist=behind.tap(6,(i+.5f)*px,(j+.5f)*px);float cover=0;
        for(int q=0;q<spp;q++){
            uint32_t seed=hash32(i*73856093u^j*19349663u^uint32_t(c.frame)*83492791u)+q*4099u;
            float jx=fract(rnd(hash32(i+j*w))+.7548777f*(q+1)),jy=fract(rnd(hash32(i+j*w)+7)+.5698403f*(q+1));
            V d=cam.ray((i+jx)*px,(j+jy)*px);Hit hit;
            if(!set.nearest(cam.eye,d,hit)){if(q==2&&cover==0)break;continue;}
            V p=cam.eye+d*hit.t;
            if(p.y>SEA)continue;
            stop[size_t(j)*w+i]=min(stop[size_t(j)*w+i],hit.t);
            Shader sh{set,g,seed};
            V col=sh.shade(cam.eye,d,hit);float peak=max({col.x,col.y,col.z});
            // Water between here and there, thicker toward the bottom.
            float T=.93f*expf(-(SEA-p.y)/900)*ss(-1010,-700,p.y),solid=ss(-1090,-930,p.y)*mix(ss(352,262,abs(p.x)+34*field.n(p.y*.035f,p.x>0?3.f:9.f)),1.f,ss(-860,-690,p.y));solid*=1-(fore.empty()?0.f:fore[size_t(j)*w+i]);
            // The bathysphere goes on past the rock, and the entrance stands clear of it: both are seen as far as the roofs.
            const Mesh* m=set.all[hit.inst].mesh;const bool way=m==&sights().mouth;
            if(way||m==&world().pod){T=max(T,.80f*ss(-1130,-960,p.y));solid=max(solid,ss(-1130,-1010,p.y));}
            sum+=(col*(min(1.f,14/(peak+1e-5f))*T)+mist*(1-T))*solid;cover+=solid;
        }
        if(cover>0){V& p=pix(i,j);p=p*(1-cover/spp)+sum/spp;}
    }
    // Its lamps burn into the silt.
    {
        const P o=cam.project(dive.head);
        box(o.x-300,o.y-150,o.x+300,o.y+330,[&](V& p,float x,float y){if(y>lap(x))p+=dive.light(cam.eye,cam.ray(x,y),stop[&p-img.data()]);});
    }
    if(sights().sinking(c.t)){                                   // the diver's lamp in the murk
        const Instance i=sights().sink(c.t);const P o=cam.project(i.at+i.y*47);const float on=ss(-1000,-760,i.at.y);
        if(o.y>c.line+6)glow(o,46*k,46*k,V{.30f,.52f,.50f}*(.30f*on));
    }
    // Light spilling out of the lock into silty water.
    if(c.gate>0){
        P o=cam.project(World::GATE+V{0,-352,World::GATE_Z+10});
        glow(o,170*k,150*k,V{1,.60f,.25f}*(.10f*c.gate*c.berth));
        glow(o+P{0,60*k},420*k,330*k,V{1,.55f,.22f}*(.022f*c.gate*c.berth));
    }
}

// Keep the sky alone for the water to reflect. Rows below the horizon hold a
// mirror image, so wide blurs near the horizon do not pull in black.
void Plate::mirror(){
    vector<V> copy=img;
    int level=std::clamp(int(c.horizon*s),1,h);
    for(int j=level;j<h;j++)for(int i=0;i<w;i++)copy[j*w+i]=img[max(0,2*level-1-j)*w+i];
    air.build(copy,w,h,s,9);
}

// Rotating beam. Integrate the medium around the optical axis in three
// dimensions, so it foreshortens and flares as it swings past the lens.
// This is how much of it is in the air at one point of the picture.
float Plate::ray(float x,float y)const{
    if(c.size<=0||c.shot==1)return 0;
    const float k=c.size,dir=sinf(c.turn),across=(x-c.lamp.x)*(dir>0?1:-1);
    if(across<0)return 0;
    const float dist=across/(.15f+abs(dir)),v=(y-c.lamp.y-c.beam*dist)/(9*k+dist*.060f);
    if(abs(v)>3.2f)return 0;
    const float light=ss(3*k,20*k,across)*1.75f/(1+dist/(k*210))*ss(1900*k,500*k,dist);
    return (expf(-v*v*1.9f)*.62f+expf(-v*v*9)*.42f)*light*c.power*ss(0,.22f,abs(dir));
}
void Plate::shaft(bool front){
    if(c.size<=0||c.shot==1||front!=(cosf(c.turn)>0))return;
    box(0,0,WIDTH,c.shot==6?min(c.horizon+4,c.line):c.horizon+4,[&](V& out,float x,float y){
        const float b=ray(x,y);if(b<=0)return;
        float mist=clamp(field.f((x+c.t*22)*.75f,y*1.3f)+.55f*field.f((x+c.t*41)*2.1f,y*3.3f),-.8f,.8f);
        // The rain out there is too far off for single drops. It shows as fine bright threads.
        const float threads=c.rain<.1f?0:c.rain*ss(.20f,.85f,field.n((x+.30f*y)*.30f,(y-620*c.t)*.030f));
        out+=V{1,.70f,.36f}*(.150f*(1+.30f*mist+1.1f*threads)*b);
    });
}

// How squarely a panel of the optic faces the lens.
float Plate::square()const{return expf(-sq((fract((c.spin()-c.yaw)/(PI/3)+.5f)-.5f)*PI/3/.13f));}
// Veiling glare from the optic: a compact core, a wide halo, a faint
// horizontal streak from the lens coating.
void Plate::glare(){
    if(c.size<=0)return;
    float k=c.size,on=square();
    P o=c.lamp;
    if(c.shot==1){
        float a=c.power*(.10f+.90f*on);
        glow(o,150+11*k,130+10*k,V{1,.56f,.20f}*(.11f*a));
        glow(o,1500,900,V{1,.50f,.18f}*(.028f*a));
        glow(o,1700,7+1.6f*k,V{1,.66f,.34f}*(.10f*a));
        return;
    }
    float a=c.power*(.45f+1.5f*on);
    glow(o,30*k,30*k,V{1,.72f,.38f}*(1.6f*a));
    glow(o,150*k,120*k,V{1,.52f,.19f}*(.17f*a));
    glow(o,520*k,330*k,V{1,.52f,.22f}*(.022f*a));
    glow(o,760*k,5*k,V{1,.72f,.44f}*(.10f*a));
}
