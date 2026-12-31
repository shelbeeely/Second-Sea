#pragma once
#include "bolt.h"
#include "dip.h"
// Set dressing and light rigs for the traced world, one per shot.
void Plate::stage(){
    rig.seconds=c.now;rig.story=c.t;rig.lamp=c.power;rig.gate=c.gate;rig.berth=c.berth;rig.city=c.city;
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
        if(Sights::prowling(c.t-Sights::TOUCH)){
            static const V off=Dive(Sights::TOUCH+Sights::HELD).at;
            Sights::squid(beast,dive.at,off,Sights::BELOW,World::HULL,true,c.t-Sights::TOUCH);put(beast);
        }
    }
    if(moored()){
        // The solver's anchor rides the same swell. Position is fixed at sea.
        auto motion=readData<float>(cache+"/buoy.bin",252*4);
        const int i=std::clamp(c.frame-(WIDE-108),0,251);
        const float* q=motion.data()+i*4;
        if(i<251 && c.clockFrame>c.frame)
            for(int k=0;k<4;k++)motion[i*4+k]=mix(q[k],q[4+k],c.clockFrame-c.frame);
        V at=World::MOORED;
        float swell=ocean.height({at.x,at.z},14);
        at=at+V{q[0]*World::BUOY,swell-3.2f,0};
        put(w.buoy,at,.5f,-q[2]);
        Instance hull=set.all.back(),t=Instance::turned(w.tongue,{},.5f,-q[3]);
        t.at=hull.at+hull.out({0,1.60f*World::BUOY,0});set.all.push_back(t);
    }
    // Key light directions are authored against the wide lens, then turned into
    // the tower's own frame: a shadow falls the same way in all three films.
    auto aim=[&](V d){d=norm(d);return moon.right*d.x+V{0,d.y,0}+moon.fwd*d.z;};
    if(c.shot==6){
        // The grey light of the storm comes from the left, that of the sun from the right.
        const float g=c.gale;
        rig.dir=aim(mix(V{.66f,.42f,.10f},V{-.74f,.46f,-.12f},g));rig.key=mix(V{.40f,.55f,.66f}*(1.15f+2.6f*squall),V{.42f,.58f,.66f}*(.80f+2.2f*squall),g);
        rig.zenith=mix(V{.018f,.040f,.066f},V{.040f,.072f,.094f},g);rig.skyline=mix(V{.080f,.150f,.190f},V{.120f,.180f,.205f},g);
        rig.ground=mix(V{.010f,.026f,.036f},V{.014f,.030f,.038f},g);rig.thin=1/mix(11000.f,7600.f,g);
        rig.key=mix(rig.key,V{.80f,.80f,.74f}*(1.35f+2.2f*squall),.75f*c.day);rig.zenith=mix(rig.zenith,V{.15f,.17f,.185f},.75f*c.day);rig.skyline=mix(rig.skyline,V{.21f,.235f,.25f},.75f*c.day);
        // In the storm the tower stands black against the light, as in the painting; not the lamp close up.
        const float black=g*ss(5.f,1.8f,c.size);
        rig.key*=mix(1.f,.07f,black);rig.skyline*=mix(1.f,.28f,black);rig.zenith*=mix(1.f,.25f,black);rig.thin*=mix(1.f,.25f,black);
        if(c.opens&&squall>0){
            // For a moment the strike is the key light: behind her on the left, behind her on
            // the right, then on her left wing. It changes places only while none burns.
            const V bolt=c.beat<7.3f?V{-.90f,.30f,.30f}:c.beat<8.5f?V{.92f,.30f,.25f}:V{-.68f,.48f,-.55f};
            rig.dir=norm(mix(rig.dir,aim(bolt),squall/(squall+.12f)));rig.key+=V{.62f,.80f,1}*(4.5f*squall);
            rig.zenith=rig.zenith*(1+2*squall);rig.skyline=rig.skyline*(1+2*squall);
        }
    }
}

template<class Keep> void Plate::trace(const Scene& scene,const View& view,const Rig& g,float x0,float y0,float x1,float y1,int spp,Keep keep,float most){
    int a=max(0,int(x0*s)),b=min(w,int(x1*s)+1),top=max(0,int((y0+oy)*s)),bot=min(h,int(((y1==HEIGHT?y1+oy:y1)+oy)*s)+1);
    for(int j=top;j<bot;j++)for(int i=a;i<b;i++){
        V sum;float cover=0;
        for(int k=0;k<spp;k++){
            // R2 sequence, rotated per pixel. No two workers share a stream.
            uint32_t seed=hash32(i*73856093u^j*19349663u^uint32_t(c.tick)*83492791u)+k*4099u;
            float jx=fract(rnd(hash32(i+j*w))+.7548777f*(k+1)),jy=fract(rnd(hash32(i+j*w)+7)+.5698403f*(k+1));
            float x=(i+jx)*px,y=(j+jy)*px-oy;
            V d=view.ray(x,y);Hit hit;
            if(!scene.nearest(view.eye,d,hit)){if(k==2&&cover==0)break;continue;}
            V p=view.eye+d*hit.t;
            if(!keep(p,x,y))continue;
            Shader shader{scene,g,seed};
            V col=shader.fog(shader.shade(view.eye,d,hit),hit.t);
            float peak=max({col.x,col.y,col.z});
            sum+=col*min(1.f,most/(peak+1e-5f));cover++;
        }
        if(cover>0){V& p=pix(i,j);p=mix(p,sum/cover,cover/spp);}
    }
}

void Plate::lighthouse(){
    if(c.size<=0)return;
    const float k=c.size;
    rig.haze=haze;
    // Clip against the swell at the point of contact, not a flat line.
    auto dry=[&](V p,float x,float y){return !drowned(dot(p-cam.eye,cam.fwd),x,y)&&p.y>SEA+ocean.height({p.x,p.z},4)-1&&(c.shot!=6||y<c.line+40);};
    // The ice is drawn floe by floe, from far to near, what is behind the tower before it and the rest after.
    struct Ice {Scene one;P at;float far,wide,tall;};vector<Ice> ice;
    const V o=cam.eye;const float middle=dot(o*-1,cam.fwd);
    for(const auto& f:World::floes()){
        const float swell=ocean.height({f.at.x,f.at.z},14),step=22*f.size,tx=(ocean.height({f.at.x+step,f.at.z},14)-ocean.height({f.at.x-step,f.at.z},14))/(2*step);
        Instance i=Instance::turned(world().floe[f.kind],f.at+V{0,swell-1,0},f.turn,.55f*tx*cosf(f.turn));for(V* v:{&i.x,&i.y,&i.z})*v=*v*(1/f.size);
        const float far=dot(f.at-o,cam.fwd);if(far<120)continue;
        Ice q;q.one.all.push_back(i);q.at=cam.project(i.at);q.far=far;q.wide=62*f.size*c.lens/far;q.tall=.8f*q.wide;if(q.at.x>-q.wide&&q.at.x<WIDTH+q.wide)ice.push_back(q);
    }
    for(const auto& f:World::afloat(c.now)){
        const float pitch=ocean.height({f.at.x+f.size*.4f,f.at.z},14)-ocean.height({f.at.x-f.size*.4f,f.at.z},14),lift=ocean.height({f.at.x,f.at.z},14);
        Instance i=Instance::turned(world().vessel[f.kind],f.at+V{0,lift*min(1.f,120/f.size),0},f.turn,min(.7f*pitch/max(80.f,f.size*.8f),.12f)*min(1.f,260/f.size));
        const float far=dot(f.at-o,cam.fwd);if(far<150)continue;
        Ice q;q.one.all.push_back(i);q.at=cam.project(i.at);q.far=far;q.wide=.62f*f.size*c.lens/far;q.tall=f.tall*c.lens/far;if(q.at.x>-q.wide&&q.at.x<WIDTH+q.wide)ice.push_back(q);
    }
    std::sort(ice.begin(),ice.end(),[](const Ice& a,const Ice& b){return a.far>b.far;});
    auto float_=[&](bool behind){for(const Ice& q:ice)if((q.far>middle)==behind)trace(q.one,cam,rig,q.at.x-q.wide,q.at.y-q.tall-6,q.at.x+q.wide,q.at.y+min(q.tall,.5f*q.wide)+6,4,dry);};
    // And what of it all is under water: first, so that what stands out of it comes over that.
    auto wet=[&](const Scene& one,float reach){return [&,reach](const Dip& w,V& col,V& p){
        Hit hit;hit.t=reach;if(!one.nearest(w.at,w.way,hit))return false;
        p=w.at+w.way*hit.t;if(p.y>SEA+ocean.height({p.x,p.z},4))return false;
        Shader sh{one,rig,hash32(uint32_t(p.x*50)*7919u+uint32_t(p.z*50))};col=sh.shade(w.at,w.way,hit,1);col=col*min(1.f,2.5f/(max({col.x,col.y,col.z})+1e-5f));return true;};};
    for(const Ice& q:ice)sunk(cam,q.at.x-1.3f*q.wide,q.at.y-.3f*q.wide,q.at.x+1.3f*q.wide,q.at.y+q.wide,3,wet(q.one,260));
    if(k>.12f)sunk(cam,0,c.lamp.y+300*k,WIDTH,HEIGHT,3,[&](const Dip& w,V& col,V& p){return len(P{w.at.x,w.at.z})<230&&wet(set,140)(w,col,p);});
    float_(true);
    trace(set,cam,rig,c.lamp.x-190*k,c.lamp.y-160*k,c.lamp.x+190*k,min(c.lamp.y+415*k,float(HEIGHT)),7,dry);
    float_(false);
    if(moored()){
        P o=cam.project(World::MOORED);
        trace(set,cam,rig,o.x-90,o.y-130,o.x+90,o.y+40,7,dry);
    }
    hits();
}

// Sea haze. It lies on the water in banks, thickest at the foot of the tower, and drifts past it, so that the tower is
// now half lost in it and now clear.
void Plate::mist(){
    if(c.shot!=6||c.size<=0)return;
    const float k=c.size,foot=c.lamp.y+368*k,open=ss(2.4f,1.1f,k);if(open<=0)return;          // close to the lamp one is above it
    const float thick=mix(.62f,.86f,c.gale)*open;
    const V light=haze*mix(1.25f,1.5f,c.gale)+V{.012f,.022f,.028f};
    box(0,foot-430*k,WIDTH,min(c.line+4,foot+150*k),[&](V& p,float x,float y){
        const float up=(foot-y)/k,wx=(x-c.lamp.x)/k;
        const float bank=.5f+.62f*field.f(wx*.55f-c.now*9,up*1.2f+c.now*1.5f)+.34f*field.f(wx*1.7f-c.now*17+90,up*3.1f);
        const float lie=up>0?expf(-up/((70+190*clamp(bank))*mix(1.f,.42f,c.gale)))*ss(430,250,up):ss(-150,0,up);
        const float a=thick*ss(.18f,.95f,bank)*lie;
        // The lamp and the windows light it from inside, and a bolt lights it round its foot.
        p=mix(p,light+V{.20f,.10f,.035f}*(c.power*.35f*expf(-sq(wx/150))*ss(520,200,abs(up-368)))+V{.40f,.33f,.52f}*(struckBy/(1+sq((x-struck.x)/110)+sq((y-struck.y)/70))),a);
    });
}
// The wind snaps the tops off the waves and carries them off as spray, and where a breaker meets the
// terrace of the lighthouse it goes up in a sheet.
void Plate::spray(){
    if(c.shot!=6||c.wind<.02f||!ocean.ready())return;
    const float blow=max(c.gale,c.wind);
    auto puff=[&](V p,V go,float r,float a){
        if(p.y<SEA+ocean.height({p.x,p.z},8)-3)return;
        const float far=dot(p-cam.eye,cam.fwd);if(far<260)return;
        const P q=cam.project(p),e=cam.project(p-go);float w=r*c.lens/far;w=min(w,1.6f+.30f*w);
        if(q.x<-90||q.x>WIDTH+90||q.y>c.line+20||w<.12f||(q.x>0&&q.x<WIDTH&&drowned(far,q.x,q.y)))return;       // or behind a nearer wave
        const V white=V{.62f,.69f,.71f}*(a*expf(-far*rig.thin*.6f));
        const float wide=max(1.2f,3.2f*w);const int n=std::clamp(int(len(q-e)/(.35f*wide))+2,3,60);        // one smear, however far it flies
        for(int k=0;k<n;k++){const P m=mix(e,q,k/(n-1.f));glow(m,wide,max(1.2f,2.6f*w),white*(1.65f/n*min(1.f,w)));}
    };
    for(int i=0;i<1700;i++){
        const float life=.9f+.7f*rnd(hash32(i*7+1)),u=c.now/life+rnd(hash32(i*7+2));const uint32_t q=hash32(uint32_t(int(floorf(u)))*7919u+i*31u);const float k=fract(u);
        const float far=300+3600*sq(rnd(q)),across=(rnd(q+1)*2-1)*far*.66f;const V at=cam.eye+cam.fwd*far+cam.right*across;
        const float crest=ocean.height({at.x,at.z},8);if(crest-ocean.rolling({at.x,at.z}).z<7.5f-3*blow)continue;
        const float gone=k*life*(70+50*rnd(q+2)),blown=9+8*rnd(q+4);
        const V p={at.x+gone*Chop::WIND.x,SEA+crest+3+17*k*(1-k)*(.5f+rnd(q+3)),at.z+gone*Chop::WIND.y};
        puff(p,V{blown*Chop::WIND.x,1.2f*(1-2*k),blown*Chop::WIND.y},.7f+2.2f*k,.34f*blow*sinf(PI*k));
    }
    const float side=World::TERRACE+4;
    // A swell that strikes throws up plumes: jets of drops, most of them small, and a mist that hangs where they were.
    constexpr int DROPS=70;
    for(int j=0;j<96*DROPS;j++){
        const int i=j/DROPS;const float life=1.1f+.5f*rnd(hash32(i*11+3)),wave=c.now/2.9f+.25f*(i%4)+.06f*rnd(hash32(i*11+4))-.05f*rnd(hash32(j*5+2));const uint32_t q=hash32(uint32_t(int(floorf(wave)))*104729u+i*17u),own=hash32(q+j*977u);
        const float k=fract(wave)*2.9f/life;if(k>1)continue;
        const float along=(rnd(q)*2-1)*side,on=ss(.15f,.9f,.5f+.5f*sinf(along*.04f+int(floorf(wave))*2.1f+i%4));const int e=i%4;
        float hit=on*(e==0?mix(.30f,1.f,ss(World::STAIR,World::STAIR+20,abs(along))):1.f);            // up the steps it runs, and does not leap
        V wall=e==0?V{along,0,side}:e==1?V{along,0,-side}:e==2?V{side,0,along}:V{-side,0,along},out=e==0?V{0,0,1}:e==1?V{0,0,-1}:e==2?V{1,0,0}:V{-1,0,0};
        if(World::imported()){
            const float angle=2*PI*rnd(q)+.17f*(rnd(own)+rnd(own+1)-1);
            out={cosf(angle),0,sinf(angle)};
            wall=out*world().shore({out.x,out.z});
            const float across=(wall.x+fabsf(wall.z-World::MIDST))*.70710678f;
            hit=on*mix(.3f,1.f,ss(10,19,fabsf(across-66)));
        }
        const float v=(42+78*rnd(q+1))*(.35f+.65f*sqrtf(rnd(own+2)))*hit*(.55f+.45f*blow),time=k*life,h=v*time-62*time*time;const bool mist=j%14==0;
        const V to=wall+out*(3+(6+26*rnd(own+3))*time*(.4f+.6f*rnd(q+2)))+V{26*time*time,SEA+4+h,(rnd(own+4)-.5f)*14*time};
        if(mist)puff(to+V{14*time,4*time,0},V{3,0,0},4+11*k,.055f*hit*(1-k)*min(1.f,k*5));
        else puff(to,V{1.1f,(v-124*time)*.022f,0},.12f+.62f*sq(rnd(own+5))+.30f*k,.46f*hit*(1-k)*min(1.f,k*9));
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
    int a=max(0,int((c.lamp.x-640*k)*s)),b=min(w,int((c.lamp.x+760*k)*s)+1),top=max(0,int((c.line-30)*s));
    // The gameplay route can leave the old lighthouse crop. Include the whole hull.
    const V localPod=cam.local(dive.at-cam.eye);
    if(localPod.z>40){
        const float x=cam.project(dive.at).x;
        const float radius=40*(cam.F+abs(x-cam.center.x))/(localPod.z-40);
        a=min(a,max(0,int((x-radius)*s)));
        b=max(b,min(w,int((x+radius)*s)+1));
    }
    for(int j=top;j<h;j++)for(int i=a;i<b;i++){
        if((j+.5f)*px-oy<lap((i+.5f)*px))continue;
        V sum,mist=behind.tap(6,(i+.5f)*px,(j+.5f)*px-oy);float cover=0;
        for(int q=0;q<spp;q++){
            uint32_t seed=hash32(i*73856093u^j*19349663u^uint32_t(c.tick)*83492791u)+q*4099u;
            float jx=fract(rnd(hash32(i+j*w))+.7548777f*(q+1)),jy=fract(rnd(hash32(i+j*w)+7)+.5698403f*(q+1));
            V d=cam.ray((i+jx)*px,(j+jy)*px-oy);Hit hit;
            if(!set.nearest(cam.eye,d,hit)){if(q==2&&cover==0)break;continue;}
            V p=cam.eye+d*hit.t;
            if(p.y>SEA)continue;
            stop[size_t(j)*w+i]=min(stop[size_t(j)*w+i],hit.t);
            Shader sh{set,g,seed};
            V col=sh.shade(cam.eye,d,hit);float peak=max({col.x,col.y,col.z});
            // Water between here and there, thicker toward the bottom.
            float T=.93f*expf(-(SEA-p.y)/900)*ss(-1010,-700,p.y),solid=ss(-1090,-930,p.y)*mix(ss(352,262,abs(p.x)+34*field.n(p.y*.035f,p.x>0?3.f:9.f)),1.f,ss(-860,-690,p.y));solid*=1-(fore.empty()?0.f:fore[size_t(j)*w+i]);
            // The bathysphere goes on past the rock, and the entrance stands clear of it: both are seen as far as the roofs.
            const Mesh* m=set.all[hit.inst].mesh;const bool way=m==&sights().mouth||m==entranceOverride||m==posterOverride;
            if(way||m==&world().pod||m==&beast){T=max(T,.80f*ss(-1130,-960,p.y));solid=max(solid,ss(-1130,-1010,p.y));}
            sum+=(col*(min(1.f,14/(peak+1e-5f))*T)+mist*(1-T))*solid;cover+=solid;
        }
        if(cover>0){V& p=pix(i,j);p=p*(1-cover/spp)+sum/spp;}
    }
    // Its lamps burn into the silt.
    {
        const P o=cam.project(dive.head);
        box(o.x-300,o.y-150,o.x+300,o.y+330,[&](V& p,float x,float y){if(y>lap(x))p+=dive.light(cam.eye,cam.ray(x,y),stop[&p-img.data()],g.beamPower);});
    }
    if(sights().sinking(c.t)){                                   // the diver's lamp in the murk
        const Instance i=sights().sink(c.t);const P o=cam.project(i.at+i.y*(47*Sights::DIVER));const float on=ss(-1000,-760,i.at.y);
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
    int level=std::clamp(int((c.horizon+oy)*s),1,h);
    for(int j=level;j<h;j++)for(int i=0;i<w;i++)copy[j*w+i]=img[max(0,2*level-1-j)*w+i];
    air.build(copy,w,h,s,9,oy);
}

// Two beams, one to each side of the lens, that open into broad fans. Integrate the medium around the optical axis in three
// dimensions, so it foreshortens and flares as it swings past the lens.
void Plate::shaft(bool front){
    if(c.size<=0)return;
    const float to=(cosf(c.turn)>0)==front?1:-1;                 // one comes toward the lens, the other goes away from it
    float k=c.size,dir=sinf(c.turn)*to;
    float side=dir>0?1:-1;
    const float open=.19f,strong=1.9f+1.1f*c.day;               // the owner's poster: broad fans. By day it takes more to be seen
    float limit=c.shot==6?min(c.horizon+4,c.line):c.horizon+4;
    // Its notes are for the lens: they light the glass, and the beam beside it stays as it is.
    const float power=(c.power-(c.opens?1.6f*c.flash:0))*mix(1.f,.5f,c.gale*ss(5.f,1.8f,k));
    // From afar it ends at the horizon. Close by, it is in front of the sea as well.
    const float below=ss(.2f,2.f,logf(k));
    box(0,0,WIDTH,below>0?min(float(HEIGHT),c.line):limit,[&](V& out,float x,float y){
        float across=(x-c.lamp.x)*side;
        if(across<0)return;
        float dist=across/(.15f+abs(dir));
        float width=9*k+dist*open;
        float v=(y-c.lamp.y-c.beam*dist)/width;
        if(abs(v)>3.2f)return;
        float light=ss(3*k,20*k,across)*1.75f/(1+dist/(k*210))*ss(1900*k,500*k,dist);
        float mist=clamp(field.f((x+c.now*22)*.75f,y*1.3f)+.55f*field.f((x+c.now*41)*2.1f,y*3.3f),-.8f,.8f);
        const float b=.44f*ss(1.12f,.88f,abs(v))+.20f*expf(-v*v*40);     // a fan with an edge to it
        out+=V{1,.70f,.36f}*(.150f*strong*(1+.30f*mist)*b*light*power*ss(0,.22f,abs(dir))*(y<limit?1:below));
    });
}

// Veiling glare from the optic: a compact core, a wide halo, a faint
// horizontal streak from the lens coating.
void Plate::glare(){
    if(c.size<=0)return;
    float k=c.size,panel=c.spin()-c.yaw;
    float on=expf(-sq((fract(panel/(PI/3)+.5f)-.5f)*PI/3/.13f));
    P o=c.lamp;
    // Close by, the lamp is a thing to look at and not a light in one's eyes: the glare goes over from one to the other.
    const float close=ss(.2f,2.f,logf(k));
    if(close>0){
        const float a=c.power*(.10f+.90f*on)*close;
        glow(o,150+11*k,130+10*k,V{1,.56f,.20f}*(.11f*a));
        glow(o,1500,900,V{1,.50f,.18f}*(.028f*a));
        glow(o,1700,7+1.6f*k,V{1,.66f,.34f}*(.10f*a));
        if(close>=1)return;
    }
    const float a=c.power*(.45f+1.5f*on)*(1-close);
    glow(o,30*k,30*k,V{1,.72f,.38f}*(1.6f*a));
    // White in the rain, with a pale halo.
    const float w=c.gale*(1-close);
    glow(o,14*k,20*k,V{3.2f,2.7f,1.9f}*w);glow(o,78*k,72*k,V{.30f,.26f,.19f}*w);glow(o+P{-26*k,39*k},215*k,196*k,V{.060f,.055f,.044f}*w);
    glow(o,150*k,120*k,V{1,.52f,.19f}*(.17f*a));
    glow(o,520*k,330*k,V{1,.52f,.22f}*(.022f*a));
    glow(o,760*k,5*k,V{1,.72f,.44f}*(.10f*a));
}
