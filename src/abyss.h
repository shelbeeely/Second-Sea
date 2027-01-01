#pragma once
#include "plate.h"
#include "bubble.h"
// Everything below the waterline.
// Shafts of light below a broken surface, fanned from a source above frame.
inline float shafts(float x,float y,P source,float t,float spread=1){
    float dy=max(40.f,y-source.y),a=(x-source.x)/dy*spread;
    float n=field.f(a*330+t*9,t*5.1f+11)+.7f*field.f(a*790-t*13,t*7.3f+301)+.35f*field.f(a*2100+t*21,t*9+77);
    float f=ss(-.35f,1.15f,n);
    return f*f*1.25f;
}

// The city lights the low water before it is seen itself: green, in uneven banks, and
// a little amber from the forges until the city is there to outshine it.
inline V cityglow(const Cut& c,float x,float y,float f,float g){
    const float low=ss(.35f,1.25f,y/HEIGHT),early=c.glow-c.city;
    return V{.0040f,.0620f,.0400f}*((c.city+.75f*early)*low*max(0.f,1+(.8f+.7f*early)*f+.3f*g))+V{.0620f,.0200f,.0016f}*(early*low*low*bell((x-420)/220)*clamp(.45f+1.2f*f));
}

void Plate::abyss(){
    if(c.shot==2){
        // Looking up at the underside of the sea, all of it in motion. Real water
        // squeezes the sky into one round window with the dark deep mirrored
        // about it. That is true, and looked like a hole in ice; so the light here
        // bends less than it should, and thins out evenly to the sides instead.
        // The beacon is a direction above the water, so the swell breaks it into
        // real glints.
        constexpr float BEND=1.10f;
        const float F=575,H=300;const P up={905-46*c.u,-6+34*c.u};
        const float beat=.50f+.50f*c.power;
        const P lampAt={1330+40*c.u,140-20*c.u};
        auto bend=[](V v,V n,float& k){
            float cosi=dot(v,n);k=1-BEND*BEND*(1-cosi*cosi);
            return norm(v*BEND-n*(BEND*cosi-sqrtf(max(0.f,k))));
        };
        float k0;V aim=bend(norm(V{(lampAt.x-up.x)/F,1,(lampAt.y-up.y)/F}),{0,1,0},k0);
        const int sub=3;
        box(0,0,WIDTH,HEIGHT,[&](V& out,float x0,float y0){
            V sum;
            for(int q=0;q<sub;q++){
                float x=x0+(fract(.7548777f*(q+.5f))-.5f)*px,y=y0+(fract(.5698403f*(q+.5f))-.5f)*px;
                V d={(x-up.x)/F,1,(y-up.y)/F};
                float wide=sqrtf(dot(d,d)),dist=H,foot=dist/F*px,depth=dist*wide;
                P at={d.x*dist+c.now*7,d.z*dist+c.now*4};
                auto w=ocean.at(at,max(foot*2.f,2.6f));
                float fine=ss(4.f,.3f,foot);
                P r1=rot(at,.6f)*.085f;
                const F8 chop=Noise::n8(F8{r1.x+c.now*.7f,r1.x+50,r1.x*2.7f-c.now*1.1f,r1.x*2.7f+30},F8{r1.y,r1.y-c.now*.6f,r1.y*2.7f+7,r1.y*2.7f+c.now});
                float ax=chop[0],ay=chop[1],bx=chop[2],by=chop[3];
                V n=norm({w.x*.34f+fine*(.026f*ax+.008f*bx),1,w.z*.34f+fine*(.026f*ay+.008f*by)});
                float k;V r=bend(norm(d),n,k);
                // Swell and chop tilt the surface to the light and away from it.
                const float away=len(P{x-up.x,(y-up.y)*1.15f})/F,tilt=w.x*.62f+w.z*.50f+fine*(.10f*ax+.05f*bx);
                // Crests run across in three trains that bend and cross, and die away and come again.
                auto train=[&](float turn,float often,float bow,float run,float seed){
                    const P u=rot(at,turn);const float a=u.y*often+bow*field.f(at.x*.24f+seed,at.y*.24f+c.now*2)+.35f*bow*field.f(at.x*.9f+seed,at.y*.9f)+c.now*run;
                    const float top=.5f+.5f*sinf(a);return (.6f*sq(top)*top+.4f*sq(sq(sq(top))))*ss(-.40f,.35f,field.f(u.x*.36f+seed*3,u.y*.7f-c.now*3));};
                const float c1=train(.30f,.060f,3.4f,1.1f,40),c2=train(-.42f,.105f,3.0f,1.5f,230),c3=train(1.05f,.170f,2.8f,-1.9f,410),crest=.75f*c1+.55f*c2+.40f*c3;
                const float high=clamp(r.y),clouds=.90f+.40f*field.f(r.x/(.35f+high)*230+300,r.z/(.35f+high)*230)+.18f*field.f(r.x/(.35f+high)*620,r.z/(.35f+high)*620+90);
                V above=V{.060f,.170f,.215f}*((.30f+.62f*high)*clouds*clamp(.58f+2.0f*tilt+.95f*crest,.22f,2.6f));
                // Silver where a crest gathers the sky.
                above+=V{.10f,.24f,.28f}*(.24f*crest*ss(.2f,.9f,crest)+.6f*sq(ss(.2f,.7f,tilt)));
                // The lamp comes through in pieces: each wave shows its own.
                const float gx=r.x-aim.x+.30f*tilt+.13f*(c1-.35f),gz=r.z-aim.z+.24f*tilt-.13f*(c2-.35f),e=gx*gx+gz*gz;
                above+=V{1,.50f,.17f}*(beat*(.20f*expf(-e*5.f)+.95f*expf(-e*26))*(.55f+.75f*crest));
                above+=V{1,.76f,.44f}*(beat*7.f*expf(-e*150)*(.35f+1.1f*crest));
                const V mirror={.0045f,.030f,.041f};
                V col=mix(above,mirror*(1+1.2f*tilt),.94f*ss(.25f,1.55f,away));
                float T=expf(-depth/820);
                V deep=V{.0026f,.0165f,.0250f}*(1+.9f*ss(640,0,y));
                sum+=col*T+deep*(1-T);
            }
            V col=sum/sub;
            float ray=shafts(x0,y0,{lampAt.x+30,-560},c.now,1.f)*ss(-60,330,y0)*ss(HEIGHT+300,120,y0);
            col+=(V{.008f,.036f,.044f}+V{.115f,.064f,.024f}*(beat*bell((x0-lampAt.x)/360)))*(ray*.85f);
            out=col+cityglow(c,x0,y0,field.f(x0*.35f+c.now*3,y0*.45f-c.now*4),field.f(x0*1.1f-c.now*5,y0*.9f));
        });
        return;
    }
    if(c.shot==4){
        box(0,0,WIDTH,HEIGHT,[&](V& out,float x,float y){
            float v=y/HEIGHT,f=field.f(x*.35f+c.now*3,y*.45f),g=field.f(x*1.1f-c.now*5,y*.9f);
            V col=mix(V{.0060f,.0420f,.0640f},V{.0014f,.0088f,.0160f},powf(v,.65f));
            col+=cityglow(c,x,y,f,g);
            col+=V{.020f,.075f,.092f}*(shafts(x,y,{1180,-640},c.now,1.1f)*ss(1.05f,.05f,v));
            col+=V{.13f,.070f,.022f}*(c.flash*.35f*shafts(x,y,{1500,-520},c.now+3,1.1f)*ss(.95f,.05f,v));
            out=col*(1+.20f*f);
        });
    }
}

// Volumetric water between the lens and the city: a fixed extinction, green
// light pooled around the streets and the last blue from above.
struct Murk {
    float sigma,glow,seconds,ceiling,song=0;
    float day=1;                                    // how much of the blue from above
    // The city is an island of light in dark water. The light stands in pools
    // between the towers, one bright and nearly white, the others green; at its
    // right edge the shelf breaks off into a trench that glows blue from below, and in
    // the south the vent smoulders that Hephaestus lives off. `tall` is how much further up it reaches.
    struct Well {V at;float wide,tall;V ink;};
    static constexpr Well WELL[]={{{-190,40,-700},150,1.9f,{.035f,1.10f,.74f}},{{150,70,-860},185,2.2f,{.24f,1.45f,1.08f}},{{800,40,-640},150,1.7f,{.05f,.98f,.60f}},
        {{-640,30,-330},150,1.3f,{.03f,.80f,.48f}},{{1300,-40,-560},235,2.3f,{.05f,.80f,2.10f}}};
    static constexpr V VENT={Rapture::at(Rapture::HEPHAESTUS).x,Rapture::CONE-22,Rapture::at(Rapture::HEPHAESTUS).y-34};
    // Searchlights on the roofs, feeling about in the water above them.
    struct Beam {V at,to;};
    static constexpr int ROOFS=5,STREETS=12;
    Beam beam[ROOFS+STREETS]={};
    void lights(){
        // And from the streets, standing between the houses.
        for(int k=0;k<STREETS;k++){const float a=k*2.39996f,r=150+620*sqrtf((k+.5f)/STREETS),lean=.16f*sinf(seconds*.21f+k*1.9f);
            const P o={-60+1.15f*r*sinf(a),-520+.62f*r*cosf(a)};beam[ROOFS+k]={{o.x,max(4.f,Rapture::ground(o)+4),o.y},norm(V{.20f*sinf(k*4.1f)+lean,1,.16f*cosf(k*2.7f)})};}
        static constexpr float S[][6]={{-330,250,-560,-.30f,.13f,0},{60,330,-820,.24f,.10f,2.1f},{330,290,-780,-.16f,.12f,4.4f},{900,280,-560,.34f,.11f,1.2f},{-840,300,-420,.20f,.12f,3.3f}};
        for(int k=0;k<5;k++){const float* q=S[k];beam[k]={{q[0],q[1],q[2]},norm(V{q[3]+.34f*sinf(seconds*q[4]*2.2f+q[5]),1,.10f+.20f*cosf(seconds*q[4]*1.7f+q[5]*2)})};}
    }
    V searching(V o,V d,float far)const{
        V sum;if(glow<=.01f)return sum;
        for(const Beam& q:beam){
            const V w=o-q.at;const float b=dot(d,q.to),dw=dot(d,w),bw=dot(q.to,w),den=max(1e-4f,1-b*b),s=(b*bw-dw)/den,a=(bw-b*dw)/den;
            if(s<=0||a<0||a>900)continue;
            const V m=w+d*s-q.to*a;const float r=5+a*.060f,e=sqrtf(dot(m,m))/r;if(e>=1.2f)continue;
            sum+=V{.30f,.86f,.78f}*(glow*.26f*ss(1.2f,.25f,e)*ss(0,16,a)*expf(-a/330)*(12/(12+a*.05f))*ss(-r,r,far-s)*expf(-s*sigma*.8f));
        }
        return sum;
    }
    // The vent: a hot foot, the plume over it, and the amber water round about. They are too narrow for the steps
    // of `along`, so the light along the ray is summed up exactly.
    // So are the fires that are left in the old crater and where its channels come to the abyss.
    struct Fire {V at;float wide,tall;V ink;};
    static constexpr Fire FIRE[]={{VENT,165,1.5f,{1.15f,.52f,.045f}},{VENT,78,3.4f,{4.2f,1.20f,.16f}},{VENT,44,1.7f,{10.5f,3.9f,.70f}},
        {{-60,40,-1130},210,1.5f,{1.6f,.52f,.055f}},{{-60,90,-1130},80,3.2f,{4.6f,1.35f,.15f}},{{800,20,-1090},150,1.7f,{1.9f,.60f,.065f}},{{1300,-60,-740},120,1.6f,{3.2f,.95f,.10f}},{{-90,20,-1640},170,1.5f,{2.1f,.66f,.07f}},{{-540,20,-430},90,1.4f,{1.3f,.42f,.045f}},{{-800,250,-700},85,2.3f,{2.4f,.70f,.07f}}};
    V ember(V o,V d,float far)const{
        V sum;if(glow<=.01f)return sum;
        for(const auto& [at,wide,tall,ink]:FIRE){
            const V a={(o.x-at.x)/wide,(o.y-at.y)/(wide*tall),(o.z-at.z)/wide},b={d.x/wide,d.y/(wide*tall),d.z/wide};
            const float k=dot(b,b),s=-dot(a,b)/k,off=dot(a,a)-k*s*s;if(off>7||s<=0)continue;
            const float root=sqrtf(k),part=.5f*(erff((far-s)*root)+erff(s*root));
            sum+=ink*(.42f*glow*sigma*expf(-off-s*sigma*.8f)*part*1.7725f/root*(1+.16f*sinf(seconds*1.9f+wide)+.09f*sinf(seconds*4.7f)));
        }
        return sum;
    }
    V along(V eye,V d,float dist,float& through,float jitter)const{
        // Light and density at every step first, eight at a time, then one pass
        // front to back.
        V sum;through=1;
        const int n=11;const float step=dist/n;
        auto ss8=[](float a,float b,F8 x)LANES_FN{F8 q=(x-a)/(b-a);q=lo8(all8(1),hi8(all8(0),q));return q*q*(3-2*q);};
        const float song8=glow*(1+.8f*song)*.44f,dim=.80f*min(1.f,glow);
        float R[16],G[16],B[16],T[16],S[16];
        auto steps=[&](int o,auto count)LANES_FN{
            constexpr int M=decltype(count)::value;
            const F8 reach=step*(F8{0,1,2,3,4,5,6,7}+float(o)+jitter);
            const F8 x=eye.x+d.x*reach,y=eye.y+d.y*reach,z=eye.z+d.z*reach,h=hi8(y,-.6f*y);        // and off the edge of the shelf the lamps fade again
            const F8 silt=.74f+.75f*field.f8<M>(x*.115f+z*.05f+seconds*1.3f,h*.21f-z*.07f)+.35f*field.f8<M>(x*.36f-seconds*2,h*.55f+z*.2f);
            const F8 hx=x-World::HEART.x,hz=z-World::HEART.y,ix=x-170,near=exp8.of<M>(-(ix*ix+hz*hz)/sq(800)),mid=(.10f+.90f*near)*ss8(1100,-100,z);
            const F8 lamps=glow*mid*exp8.of<M>(-h/110)*3.3f,wash=glow*mid*exp8.of<M>(-h/360)*.62f,rise=glow*mid*exp8.of<M>(-h/330)*.42f;
            const F8 oy=y-150,bell=song8*exp8.of<M>(-(hx*hx+oy*oy+hz*hz)/sq(235));
            const F8 blue=(.40f+1.9f*ss8(260,ceiling,y))*(1-dim*ss8(620,240,y))*day;
            const F8 fade=exp8.of<M>(-step*sigma*(.8f+.4f*silt)),thick=hi8(all8(.12f),silt);
            F8 r=(.006f+.10f*near)*lamps+.003f*wash+1.f*bell+.003f*rise+.0022f*blue;
            F8 g=.570f*lamps+.125f*wash+.112f*rise+.60f*bell+.0175f*blue;
            F8 b=(.250f+.05f*near)*lamps+.066f*wash+.064f*rise+.24f*bell+.0275f*blue;
            for(const Well& q:WELL){
                const F8 wx=x-q.at.x,wy=(y-q.at.y)*(1/q.tall),wz=z-q.at.z,on=(.95f*glow)*exp8.of<M>(-(wx*wx+wy*wy+wz*wz)*(1/sq(q.wide)));
                r+=q.ink.x*on;g+=q.ink.y*on;b+=q.ink.z*on;
            }
            memcpy(R+o,&r,32);memcpy(G+o,&g,32);memcpy(B+o,&b,32);memcpy(T+o,&fade,32);memcpy(S+o,&thick,32);
        };
        steps(0,std::integral_constant<int,8>{});steps(8,std::integral_constant<int,n-8>{});
        for(int k=0;k<n;k++){
            sum+=V{R[k],G[k],B[k]}*(through*(1-T[k])*S[k]);through*=T[k];
        }
        return sum+searching(eye,d,dist)+ember(eye,d,dist);
    }
};

inline void addBuildings(Scene& streets,float ride,float now){
    const World& built=town();
    streets.all.push_back(Instance::turned(built.city));
    streets.all.push_back(Instance::turned(built.spire,World::SPIRE));
    sights().far(streets.all,built);sights().put(streets.all,ride,now);
}

void Plate::addSkyline(Scene& streets)const{
    addBuildings(streets,c.ride,c.now);
    if(dressCity)dressCity(streets);
    // All that is small makes way for the bathyspheres and for the whales, which swim to the right.
    const V craft=dive.at+Dive::CITY;vector<Fauna::Body> comes={{craft,craft,30}};
    for(size_t k=0;k<c.whales.size();k++){const Whale& w=c.whales[k];const float far=(1750-w.among)/1500;const V nose{40+(w.nose.x-960)*far,735+(330-w.nose.y)*far,w.among};comes.push_back({nose-V{k?160.f:300.f,0,0},nose,k?22.f:38.f});}
    for(const Instance& i:streets.all)if(i.mesh==&town().pod)comes.push_back({i.at,i.at,30});
    Fauna::put(fry,gels,cache,c.ride+92,c.town,comes);
    if(!fry.face.empty())streets.all.push_back(Instance::turned(fry));
    if(!gels.face.empty())streets.all.push_back(Instance::turned(gels));
}

void Plate::skyline(const Scene* directed){
    if(c.shot<6||c.line>HEIGHT+90)return;
    Scene streets;
    if(directed)streets=*directed;
    addSkyline(streets);
    Rig g=rig;g.under=true;g.lamp=0;g.gate=0;g.dir={0,1,0};g.key={};
    g.zenith=V{.004f,.020f,.030f};g.ground=V{.006f,.120f,.055f}*c.city;g.city=c.city;g.song=c.flash;g.neon=c.neon;
    g.fire=.9f*ss(130,60,c.ride+92)*(.86f+.14f*sinf(7.1f*c.now)*sinf(3.3f*c.now));           // the fuel burns out, and drifts away
    // The bathysphere is drawn with the lighthouse, but its light falls on the city too.
    if(c.shot==6){const Dive& d=dive;g.spot=d.glow()*(3.4f*(1-g.arrival));g.beam=d.beam;g.at=d.head+Dive::CITY;}
    const float lift=1.45f;                // the wide needs more light to read
    g.city*=lift;
    Murk murk{1/1250.f,c.city*lift*1.30f,c.now,1080.f,c.flash};
    murk.day=day;murk.lights();
    fore.assign(img.size(),0);hid.assign(img.size(),0);
    const float close=c.whales.empty()?0:c.whales[0].among,among=c.whales.size()>1?c.whales[1].among:0;
    const int least=citySamples,most=3*least;
    int first=max(0,int((c.line-24)*s));
    vector<int> surface(w,0);
    for(int i=0;i<w;i++)surface[i]=max(0,int(lap((i+.5f)*px)*s)-1);
    g.pixelAngle=px/c.town.F;
    const bool bubbles=g.bubblePower>0 && g.dockTime>62 && g.arrival>.1f;
    vector<float> dockDepth(bubbles?img.size():0);
    vector<V> lamps(img.size());
    // The end of the streets, for every lens: pale water above the roofs, and a green glow down between them. Left dark,
    // the gaps between the roofs hang there like towers upside down.
    const float dawn=g.waterDepth>0?ss(335,530,c.town.eye.y)*ss(60,330,c.town.eye.z)*ss(900,650,c.town.eye.z):0;
    auto mist=[&](V d){return mix(V{.105f,.285f,.285f}*ss(.55f,.05f,d.y),V{.10f,.46f,.37f},expf(-sq((d.y+.27f)/.13f)));};
    for(int j=first;j<h;j++)for(int i=0;i<w;i++){
        if(j<surface[i]||(!hidden.empty()&&hidden[size_t(j)*w+i]))continue;
        V light;
        uint32_t cell=hash32(i*73856093u^j*19349663u);
        float jitter=rnd(cell+c.tick*7717u),reach=0,shaftReach=0,through;
        int spp=0;float low=1e9f,high=0;const size_t n_=size_t(j)*w+i;
        // As many looks as it takes: three times as many where the first ones do not agree, on the edges of names, ribs and windows.
        for(int k=0;k<least||(k<most&&high-low>.16f);k++){spp++;
            float jx=fract(rnd(cell)+.7548777f*(k+1)),jy=fract(rnd(cell+7)+.5698403f*(k+1));
            V d=c.town.ray((i+jx)*px,(j+jy)*px);Hit hit;
            if(!streets.nearest(c.town.eye,d,hit)){reach+=3600;shaftReach+=3600;light+=mist(d)*(.92f*dawn);continue;}
            // The mountain is drawn after the city, as part of the coast. What stands well
            // south of it, Hephaestus most of all, is in front of it. The calf goes behind that
            // too, and behind every name in neon, so that they shine before its dark side. Its mother
            // swims close to the lens, in front of all that stands further off than she is.
            const Mesh* m=streets.all[hit.inst].mesh;const bool name=m>=sights().word&&m<sights().word+4;
            if(c.town.eye.z+d.z*hit.t>close)fore[n_]+=1;
            if(name||c.town.eye.z+d.z*hit.t>among)hid[n_]+=1;
            Shader sh{streets,g,cell+k*977u,0};
            V col;
            float opaque=hit.t;
            if(!animalHit||!animalHit(m,hit,d,col))col=sh.shade(c.town.eye,d,hit,1,&opaque);
            shaftReach+=opaque;
            col*=expf(-hit.t*murk.sigma*.85f);
            // Long sightlines lose warm detail first. Keep the near glass clear.
            if(g.waterDepth>0){
                const float path=max(0.f,hit.t-110)*g.waterDepth;
                // The near towers stand dark, one row behind another, before the glow.
                const float scatter=dawn*.92f*(1-expf(-sq(max(0.f,path-280)/600)));
                col=mix(col*(1-.6f*dawn),mist(d),scatter);
                col=col*V{expf(-path*.00068f),expf(-path*.00019f),expf(-path*.00008f)};
            }
            if(!(abs(col.x+col.y+col.z)<1e9f))col={};              // one sample that is no number would black out all the glow round it
            float peak=max({col.x,col.y,col.z});col*=min(1.f,5/(peak+1e-5f));
            light+=col;reach+=hit.t;const float seen=sqrtf(min(1.f,luma(col)));low=min(low,seen);high=max(high,seen);
        }
        fore[n_]/=spp;hid[n_]/=spp;
        const V d=c.town.ray((i+.5f)*px,(j+.5f)*px);
        if(bubbles)dockDepth[j*w+i]=shaftReach*dot(d,c.town.fwd)/spp;
        lamps[size_t(j)*w+i]=light/spp;pix(i,j)=light/spp+murk.along(c.town.eye,d,reach/spp,through,jitter);
        if(g.waterDepth>0){
            // Integrate a vertical shaft of scattered light behind the gallery.
            // Stop at the first opaque surface to keep the bridge in silhouette.
            const V delta=V{-285,0,-300}-c.town.eye;
            const float h2=max(.001f,d.x*d.x+d.z*d.z);
            const float along=min(shaftReach/spp,max(0.f,(delta.x*d.x+delta.z*d.z)/h2));
            const float radial=sq(delta.x-along*d.x)+sq(delta.z-along*d.z);
            const float height=c.town.eye.y+along*d.y;
            const float shaft=expf(-radial/5200)*ss(85,235,along)*ss(680,290,along)
                *ss(110,390,height)*g.waterDepth;
            pix(i,j)+=V{.06f,.24f,.22f}*(shaft*g.galleryLight);
            float haze=1-expf(-max(0.f,reach/spp-130)*.0007f*g.waterDepth);
            pix(i,j)+=mix(V{.009f,.064f,.085f},V{.029f,.18f,.185f},ss(900,650,c.town.eye.z))*(haze*day*ss(-.8f,.14f,d.y)*(1-.6f*ss(335,530,c.town.eye.y)));
        }
    }
    // Air from seven vents along each jamb, in gulps: plumes that widen as they rise, a mist of small ones and few
    // large, which are flat and wobble. Keep their paths fixed in world space, and test each pixel against the
    // visible opaque surface.
    if(bubbles){
        const float t=g.dockTime, strength=g.bubblePower*ss(62,65,t);
        for(int i=0;i<6000;i++){
            uint32_t seed=hash32(27391u+i);
            const float draw=rnd(seed+1),gulp=rnd(seed+2);const int vent=i%14,own=9001+17*vent;
            float radius=draw<.80f?.035f+.075f*draw:draw<.965f?.10f+1.1f*(draw-.80f):.28f+9.f*(draw-.965f);
            float phase=fract(gulp+.75f*sinf(TAU*(5*gulp+rnd(own)))/(TAU*5)+t*(3+Bubble::speed(2*radius))/94.f);        // the curtain draws the water up a little
            float y=-58+94*phase;
            const V sway=Bubble::sway(2*radius,t,seed+7);
            const float round=TAU*rnd(seed+3),wide=(.35f+.062f*94*phase)*sqrtf(-2*logf(max(1e-3f,rnd(seed+4))))*(radius<.11f?1.f:.6f);
            float x=(vent%2?1:-1)*(14+2.6f*(vent/2)+1.2f*rnd(own+1)+1.5f*sinf(y*.10f+6*rnd(own+2)+.6f*t))+wide*cosf(round)+sway.x;
            float z=-146+34*rnd(own+3)+1.1f*cosf(.13f*y+.7f*t+vent)+wide*sinf(round)+sway.z;
            V point=Dive::CITY+Entrance::place(x,y,z);
            V local=c.town.local(point-c.town.eye);
            if(local.z<4)continue;
            P center=c.town.project(point)*s;
            float r=c.town.F*s*radius/local.z, bound=1.25f*r+1;
            const float flat=1+.75f*ss(.14f,.45f,radius),tilt=.35f*ss(.14f,.4f,radius)*sinf(7*t+6*rnd(seed+8));
            float fade=strength*ss(0,.09f,phase)*ss(1,.85f,phase)*ss(4,15,local.z);
            for(int j=max(first,int(center.y-bound));j<=min(h-1,int(center.y+bound));j++)
                for(int k=max(0,int(center.x-bound));k<=min(w-1,int(center.x+bound));k++){
                    if(j<surface[k] || local.z>dockDepth[j*w+k])continue;
                    float dx=k+.5f-center.x,dy=j+.5f-center.y;
                    dy=(dy+tilt*dx)*flat;
                    float dist=sqrtf(dx*dx+dy*dy);
                    float edge=bell((dist-r)/max(.56f,.17f*r));
                    float glint=bell((dx+.32f*r)/max(.6f,.28f*r))*bell((dy+.66f*r)/max(.6f,.24f*r));
                    float alpha=clamp(fade*min(1.f,r*r));
                    V& bg=pix(k,j);
                    bg=bg*(1-.19f*alpha*ss(r+.45f,r-.45f,dist))
                       +V{.60f,.92f,.90f}*(alpha*(.52f*edge*(.22f+.78f*ss(.35f*r,-.9f*r,dy))+1.5f*glint));
                }
        }
    }
    // Forward scattering: each lamp blooms into the water around it.
    Pyramid soft;soft.build(lamps,w,h,s,8);
    // Keep short-range highlights from filling in shadow detail.
    float scatter = 1-.7f*g.arrival;
    if(g.sculptureLight>0){
        const V delta=c.town.eye-World::COLOSSUS-V{0,352,0};
        scatter*=1-.78f*ss(380,160,sqrtf(dot(delta,delta)))*clamp(g.sculptureLight);
    }
    for(int j=first;j<h;j++)for(int i=0;i<w;i++){
        if(j<surface[i])continue;
        float x=(i+.5f)*px,y=(j+.5f)*px;
        V halo=soft.tap(3,x,y)*.26f+soft.tap(4,x,y)*.28f+soft.tap(5,x,y)*.30f+soft.tap(6,x,y)*.34f+soft.tap(7,x,y)*.28f;
        pix(i,j)+=halo*scatter;
    }
    // Last light from the surface.
    const P source={c.lamp.x+140,c.line-760};const float y0=c.line;
    box(0,y0-20,WIDTH,HEIGHT,[&](V& p,float x,float y){
        if(y*s<surface[std::clamp(int(x*s),0,w-1)])return;
        float fall=ss(330,10,y-y0);
        float r=shafts(x,y,source,c.now,1.5f);
        p+=V{.010f,.058f,.072f}*(r*fall*.95f*day);
        p+=V{.12f,.066f,.022f}*(r*fall*bell((x-c.lamp.x)/260)*(.12f+.6f*c.flash));
    });
}

// Marine snow with depth: near flakes are large, soft and quick.
void Plate::snow(int count,float light){
    RNG r{9031u+97u*c.shot};
    float drift=c.shot==4?120*c.u:c.shot==6?60*(c.now-36)/28.5f:60*c.u;
    for(int i=0;i<count;i++){
        float z=r(.35f,3.2f),x=r(-200,2200),y=r(-100,980),a=r(),b=r();
        float near=1/z;
        x+=-drift*near+14*sinf(c.now*(.3f+.5f*a)+i)*near;
        y+=((c.shot==6?c.now-36:c.local)*9+8*sinf(c.now*(.25f+.4f*b)+i*2.1f))*near;
        x=fract((x+200)/2400)*2400-200;y=fract((y+100)/1080)*1080-100;
        if(c.shot==6&&y<c.line+10)continue;
        float radius=near>1.9f?2.2f*near:.55f+.45f*near;
        float alpha=light*(near>1.9f?.035f:.17f)*(.3f+.7f*b);
        V tint=mix(V{.35f,.72f,.80f},V{.30f,1,.70f},c.glow*ss(200,816,y));
        if(near>1.9f)glow({x,y},radius*3,radius*3,tint*(alpha*1.9f));
        else disc({x,y},radius,radius,tint,alpha,true);
    }
}

// A shoal: every fish follows the same curved path with its own lag, so turns
// ripple through the group as a flash of flanks.
float Plate::lap(float x)const{
    float swell=ocean.ready()?(ocean.height({x*.22f+cam.eye.x,c.now*9},3)-ocean.rolling({x*.22f+cam.eye.x,c.now*9}).z)*1.3f:0;
    // The sign lets go of the sea, and the ring reaches the lens.
    return c.line+swell+4.5f*sinf(x*.0052f+c.now*1.35f)+2.2f*sinf(x*.0131f-c.now*2.1f);
}

// The split: air above, water below, and a bright lip of water on the port.
void Plate::meniscus(){
    if(c.shot!=6||c.line>HEIGHT+60)return;
    vector<float> edge(w);
    for(int i=0;i<w;i++)edge[i]=lap((i+.5f)*px);
    box(0,c.line-60,WIDTH,c.line+150,[&](V& p,float x,float y){
        float e=edge[std::clamp(int(x*s),0,w-1)],d=y-e;
        if(d>=0){
            // Underside of the surface, foreshortened to a glowing band.
            float n=field.f(x*1.2f+c.now*16,d*9+c.now*5)+.6f*field.f(x*3.4f-c.now*22,d*23);
            float band=expf(-d/30)*(.55f+.75f*clamp(n+.4f));
            p+=V{.026f,.115f,.120f}*(band*.62f);
            p+=V{.30f,.17f,.06f}*(band*bell((x-c.lamp.x)/150)*(.10f+.55f*c.flash+.35f*c.power));
            p*=.42f+.58f*ss(0,5.5f,d);
        }else{
            // Thin wedge of near water climbing the glass.
            p=mix(p,p*V{.42f,.56f,.60f}+V{.006f,.017f,.020f},ss(-15,-1,d));
        }
        float lip=expf(-sq((d+1.4f)/1.15f));
        float spark=.35f+.65f*ss(-.2f,.6f,field.f(x*1.7f+c.now*20,31));
        p+=V{.30f,.46f,.50f}*(lip*spark*.62f);
        p*=1-.62f*expf(-sq((d-2.2f)/1.7f));
    });
}
