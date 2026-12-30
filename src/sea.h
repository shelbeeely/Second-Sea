#pragma once
#include "bolt.h"
#include "scatter.h"
// A perspective ocean. Near the lens each ray marches the displaced surface;
// farther out the filtered tile supplies mean slope and roughness. Reflections
// read a blurred copy of the sky, and trace the lighthouse itself.
void Plate::water(){
    if(!ocean.ready()||c.size<=0)return;
    const float level=c.horizon,F=cam.F,H=c.height();
    const float bottom=c.shot==6?min(float(HEIGHT),c.line+44):HEIGHT;
    if(level>=bottom)return;
    V top=air.at(960,20,400)*.75f;
    // The haze has the light of the sky low in the middle. A bolt that comes down just there does not light it from end to end.
    haze=mix(air.at(960,level-14,90),calm,min(1.f,struckBy*25));
    V sunDir;float sunlight=0;
    if(c.radius>0){sunDir=cam.ray(c.sun.x,c.sun.y);sunlight=(1-c.cover)*(c.gale>0?1-c.cover:1);}      // not before the sun itself is out
    Rig mirror=rig;mirror.haze=haze;
    // In the trough the crests stand over the horizon.
    const float crest=max(15.f,ocean.crest),high=max(H,6.f);const bool low=H<crest;
    deep.assign(img.size(),1e9f);
    int j0=std::clamp(int((low?level-(crest-H)*F/120:level)*s),0,h),j1=min(h,int(bottom*s)+1);
    const float facing=.22f+.78f*sq(clamp(cosf(c.turn)*.5f+.5f)),lit=.26f+.10f*rig.key.y+.35f*c.clear*sunlight;
    const V froth=(air.at(960,level*.6f,500)*1.15f+rig.key*.30f)*(.8f+.4f*lit);
    // Three samples a pixel: crests are grazing-angle edges and shimmer at one.
    const int spp=3;
    vector<V> far(w);
    for(int i=0;i<w;i++)far[i]=mix(air.at((i+.5f)*px,level-9,46),haze,.25f);
    // With Scatter: light that has gone into the back of a wave and comes out of its face, or
    // out of the thin top of it. Along the eye's way into the water, at three depths, what the sea there
    // turns towards the eye. `to` points at the light, `light` is how much of it there is.
    V strike;if(squall>.01f&&striking(c.beat)>=0){P top,foot;span(striking(c.beat),top,foot);strike=cam.ray((top.x+foot.x)*.5f,min(level-6,(top.y+foot.y)*.5f));strike=norm(strike);}
    if(blaze.y>0)strike=blaze;
    auto through=[&](V p,V n,V in,V to,V light,float side)->V{
        constexpr float M=Ocean::LIFT;                                // world units in a metre
        const V eye=Scatter::bend(in,n);V sum;
        // Most of the sea throws next to nothing of it this way. A look at still water tells, with room for a slope.
        if(to.y<=-.3f||luma(light)*Scatter::aside(min(1.f,dot(Scatter::bend(to*-1,{0,1,0})*-1,eye)+.25f),0)*5<8e-4f)return {};
        const Ocean::Foot foot(max(side*2,3.f));const Ocean::Blend slope(max(side*2,3.f));
        for(const P step:{P{.30f,.65f},P{1.2f,1.35f},P{3.4f,3.4f}}){      // how far in, and how long a stretch that stands for, in metres
            const V q=p+eye*(step.x*M);V top={0,1,0},way;float up=0;
            for(int k=0;k<2;k++){
                way=Scatter::bend(to*-1,top)*-1;                      // back towards the light, as it runs under water
                const float rise=max(.15f,way.y);up=max(0.f,up);
                for(int m=0;m<2-k;m++){const V e=q+way*up;up=max(0.f,up+(SEA+ocean.height({e.x,e.z},foot)-e.y)/rise*.8f);}
                const V e=q+way*up;const auto w=ocean.at({e.x,e.z},slope);top=norm(V{-w.x,1,-w.z});
            }
            const float k=dot(top,to);if(k<=0)continue;               // the light does not see where it would have to go in
            const float far=step.x+up/M;const V left={expf(-far*Scatter::TAKEN.x),expf(-far*Scatter::TAKEN.y),expf(-far*Scatter::TAKEN.z)};
            sum+=light*left*(k*Scatter::into(k)/max(.3f,dot(top,way))*Scatter::aside(dot(way,eye),up*way.y/M)*step.y);
        }
        return sum*.557f;                                             // it spreads as it leaves the water
    };
    V inner;bool lit_=false;
    auto sample=[&](int i,int j,int pass,float& at_)->V{
        float x=(i+fract(.7548777f*(pass+.5f)))*px,y=(j+(pass+.5f)/spp)*px,v=low?y-level:max(.30f,y-level);
        V ray=cam.right*((x-960)/F)+V{0,-v/F,0}+cam.fwd;
        float depth=v>0?H*F/v:26000;
        if(depth>26000||depth<=0)depth=26000;
        float side=depth/F*px;
        // March the crests where they are large enough to hide one another.
        if(depth<5200||low){
            float a=(H-crest)*F/v,b=(H+crest)*F/v;
            if(low){a=5;b=v>.3f?min(6000.f,b):v<-.3f?min(6000.f,(H-crest)*F/v):6000;}
            float prev=a,gap=0;bool hit=false;int k=0;
            const int n=low?56:depth<1500?16:14;const float grow=low?powf(b/a,1.f/n):1;
            auto step=[&](int k){return low?a*powf(grow,k):mix(a,b,float(k)/n);};
            const Ocean::Foot foot(low?max(2.f,b/n*.05f):max(side*2,(b-a)/n*.35f));
            // Nothing can be hit above the highest crest.
            while(k<n&&cam.eye.y+ray.y*step(k+1)-SEA>ocean.crest)k++;
            for(;k<=n;k++){
                float z=step(k);V p=cam.eye+ray*z;
                float over=p.y-SEA-ocean.height({p.x,p.z},foot);
                if(over<0){depth=k?mix(prev,z,gap/(gap-over)):z;hit=true;break;}
                prev=z;gap=over;
            }
            if(!hit){if(low&&v<=.3f){at_=1e9f;return{};}if(low)depth=max(b,min(26000.f,high*F/v));else depth=b;}
        }
        at_=depth;side=depth/F*px;const float along=depth*depth/(F*high)*px/spp*1.4f;
        V p=cam.eye+ray*depth;P at={p.x,p.z};
        // Three taps along the long axis of the pixel footprint.
        Ocean::Wave W;P back={cam.fwd.x,cam.fwd.z};const Ocean::Blend foot(max(side*1.2f,along*.42f));
        for(int k=-1;k<=1;k++){
            auto q=ocean.at(at+back*(along*.33f*k),foot);
            W.x+=q.x/3;W.z+=q.z/3;W.h+=q.h/3;W.s+=(q.s+q.x*q.x+q.z*q.z)/3;
        }
        W.s=max(0.f,W.s-W.x*W.x-W.z*W.z);
        // The fuel. It lies thick and smooth on the small waves, in rainbows where it is thinnest.
        Fuel::Film oil{};for(const Blaze& b:blazes){const auto f=b.film(at);if(f.thick+f.under>oil.thick+oil.under)oil=f;}
        const float slick=ss(.03f,.7f,oil.thick);W.s*=1-.6f*slick;
        float fine=ss(2.2f,.2f,side)*(1-.75f*slick);
        if(fine>0){
            // Capillary chop below the resolution of the solver tile.
            P q=rot(at,.7f)*.42f+P{c.now*2.1f,c.now*1.2f};
            F8 chop=Noise::n8(F8{q.x,q.x*2.3f+c.now*3,q.y+31,q.y*2.3f+9},F8{q.y,q.y*2.3f,q.x,q.x*2.3f-c.now*3});
            W.x+=fine*(.050f*chop[0]+.040f*chop[1]);W.z+=fine*(.050f*chop[2]+.040f*chop[3]);
        }
        // Right before the eyes: ripples a hand wide and less, and a ring for every drop of the rain.
        const float close=ss(.16f,.02f,side)*(1-.8f*slick);
        if(close>0){
            const P q=rot(at,1.9f)*1.25f+P{c.now*3.4f,-c.now*2.2f},r=rot(at,.35f)*3.4f+P{-c.now*4.6f,c.now*3.1f};
            const F8 chop=Noise::n8(F8{q.x,q.y+17,r.x,r.y+29,q.x*.5f,q.y*.5f+7},F8{q.y,q.x,r.y,r.x,q.y*.5f,q.x*.5f});
            W.x+=close*(.085f*chop[0]+.055f*chop[2]+.07f*chop[4]);W.z+=close*(.085f*chop[1]+.055f*chop[3]+.07f*chop[5]);
            if(c.rain>0)for(int k=0;k<3;k++){
                const float cell=4.2f;const P u=(at+P{k*1.7f,k*2.9f})/cell;const uint32_t id=hash32(uint32_t(int(floorf(u.x)))*73856093u^uint32_t(int(floorf(u.y)))*19349663u^k*83492791u);
                const float life=.75f,beat=c.now/life+rnd(id);const uint32_t drop=hash32(id+uint32_t(int(floorf(beat)))*7919u);const float age=fract(beat);
                const P to={(fract(u.x)-.3f-.4f*rnd(drop))*cell,(fract(u.y)-.3f-.4f*rnd(drop+1))*cell};const float d=len(to)+1e-3f,front=age*1.25f,ring=.42f*c.rain*close*sq(1-age)*expf(-sq((d-front)/.13f))*sinf((d-front)*19);
                W.x+=ring*to.x/d;W.z+=ring*to.y/d;
            }
        }
        float foam=0;
        const bool near=depth<9000;               // farther out, foam fades to nothing
        const float rise=ocean.swell(at),crisp=W.h-.62f*rise;            // the foam is on the small waves, and more of it on the backs of the great ones
        const float swirl[2]={near?field.f(at.x*2.3f+c.now*6,at.y*2.3f+c.now*2):0,near?field.f(at.x*7.7f,at.y*7.7f+c.now*12):0};
        V n=norm(V{-W.x,1,-W.z}),eye=norm(ray)*-1;
        float sigma2=W.s+.0016f,sigma=sqrtf(sigma2);
        float cosv=dot(n,eye);
        if(cosv<.02f){n=norm(n+eye*(.04f-cosv));cosv=.02f;}
        float fresnel=.02f+.98f*powf(1-cosv,5*expf(-2.69f*sigma))/(1+22.7f*powf(sigma,1.5f));
        V mirrorRay=n*(2*dot(n,eye))-eye;
        mirrorRay.y=abs(mirrorRay.y)+.35f*sigma;mirrorRay=norm(mirrorRay);
        V l=cam.local(mirrorRay);
        V sky;
        if(l.z>.02f){
            float sx=960+F*l.x/l.z,sy=level-F*l.y/l.z;
            float blur=14+F*sigma*.55f+.1f*max(0.f,6-sy);
            // There is no sky over the top of the frame. Turned over, what is there will do; its last row alone made pillars of light.
            sky=air.at(clamp(sx,-200,WIDTH+200),clamp(sy<6?12-sy:sy,6,level-8),blur);
            sky=mix(sky,top,ss(20,-900,sy));
        }else sky=top;
        if(!blazes.empty()){
            V fires=sky;for(const Blaze& b:blazes)b.over(fires,p+V{0,1.5f,0},mirrorRay,6000,1.1f,.004f);
            // A crest between hides them from the water before it, as it does from the eye.
            if(luma(fires-sky)>.002f){float hidden=0;const float here=ocean.height(at,20);for(float s=45;s<420&&hidden<1;s*=1.6f)hidden=max(hidden,ss(1,8,ocean.height({p.x+mirrorRay.x*s,p.z+mirrorRay.z*s},max(20.f,.3f*s))-here-1.5f-mirrorRay.y*s));sky=mix(fires,sky,hidden);}
        }
        if(oil.thick>.004f&&oil.thick<.6f){const float bands=26*sqrtf(oil.thick)+2*swirl[0];sky=sky*mix(V{1,1,1},V{1+.6f*sinf(bands),1+.6f*sinf(bands+2.1f),1+.6f*sinf(bands+4.2f)},ss(.004f,.03f,oil.thick)*ss(.6f,.1f,oil.thick));}
        // The tower itself, traced from the wave facet.
        if(v>7&&depth<4200){
            float dx=mirrorRay.x,dz=mirrorRay.z,q=dx*dx+dz*dz+1e-6f;
            float f=-(p.x*dx+p.z*dz)/q;
            float miss=len(P{p.x+dx*f,p.z+dz*f});
            if(rig.reflections||(f>0&&miss<150&&(c.gale<=0||f<9000))){
                V sum;float got=0;const int rays=c.shot==6?3:1;
                for(int k=0;k<rays;k++){
                    uint32_t seed=hash32(i*83492791u^j*73856093u^uint32_t(c.tick)*19349663u)+k*977+pass*7001;
                    float a=TAU*rnd(seed),r=.30f*sigma*sqrtf(-2*logf(max(1e-4f,rnd(seed+1))));
                    V d=norm(mirrorRay+V{r*cosf(a),abs(r*sinf(a)),r*sinf(a)});
                    Hit hit;V o=p+V{0,1.5f,0};
                    if(!set.nearest(o,d,hit)||(o+d*hit.t).y<SEA)continue;
                    Shader sh{set,mirror,seed+31,0};
                    V col=sh.shade(o,d,hit,1);float peak=max({col.x,col.y,col.z});
                    sum+=sh.fog(col*min(1.f,(side<.35f?1.2f:5.f)/(peak+1e-5f)),hit.t+depth);got++;
                }
                sky=(sky*(rays-got)+sum)/rays;
            }
        }
        // Body colour, with light carried through thin crests.
        V body=mix(V{.0030f,.0105f,.0150f},V{.0085f,.0360f,.0400f},ss(-9,15,W.h));
        // The light of the sky in a thin crest, from all sides, is there either way.
        body+=V{.012f,.058f,.055f}*(ss(3,16,W.h)*ss(.0f,.30f,W.x*cam.fwd.x+W.z*cam.fwd.z));
        if(pass==0)lit_=false;
        if(Scatter::on&&depth<=5200){
            // It changes little across a pixel, and it is dear: the first sample works it out for all three.
            if(!lit_){inner={};lit_=true;
            const float d2=dot(p,p);
            inner+=through(p,n,norm(ray),p*(-1/sqrtf(d2)),V{1,.54f,.19f}*(c.power*facing*230000/(d2+130000)),side);
            for(const auto& e:embers){const V q=e.at-p;const float r2=dot(q,q);inner+=through(p,n,norm(ray),q/sqrtf(r2),e.light*(90000/(r2+20000)),side);}
            if(sunlight>0)inner+=through(p,n,norm(ray),sunDir,V{.80f,.92f,1}*(.15f*sunlight),side);
            if(strike.y>0)inner+=through(p,n,norm(ray),strike,V{.80f,.76f,1}*(9.f*squall),side);
            }
            body+=inner;
        }
        if(c.day>0)body=mix(body,V{.010f,.058f,.060f}+V{.020f,.120f,.105f}*ss(-6,14,W.h),.62f*c.day);         // rough, green-blue
        // Fuel that the crests have beaten into it: a brown milk, with the light of the fires in it.
        V fires;if(near)for(const auto& e:embers){const V q=e.at-p;fires+=e.light*(9000/(dot(q,q)+4000));}
        if(oil.under+oil.thick>.05f)body=mix(body,V{.016f,.013f,.008f}+fires*.05f,.8f*(1-expf(-.45f*(oil.under+.5f*oil.thick))));
        // Close under the lens one looks into it, and there is a city down there.
        if(c.shot==6&&v>70)body+=V{.012f,.160f,.098f}*(ss(36.2f,38.2f,c.t)*c.city*ss(70,240,v)*(.45f+.55f*expf(-sq((x-1180)/760)))*(.75f+.7f*ss(-9,15,W.h)));
        V out=body*(1-fresnel)+sky*fresnel;
        // Analytic glitter for the lamp and the sun.
        auto glitter=[&](V to){
            V half=norm(to+eye);if(half.y<.05f)return 0.f;
            float sx=-half.x/half.y-W.x,sz=-half.z/half.y-W.z;
            float s2=sigma2+.0045f,e=(sx*sx+sz*sz)/(2*s2);
            float fr=.02f+.98f*powf(1-clamp(dot(to,half)),5);
            return fr*expf(-min(40.f,e))/(TAU*s2)/(4*max(.06f,cosv)*sq(sq(half.y)));
        };
        const F8 speck=Noise::n8(F8{at.x*.33f,at.x*.9f+c.now*3.1f,at.x*.21f+c.now*.4f,at.x*.55f,at.x*1.3f},F8{at.y*.33f+c.now*2.7f,at.y*.9f,at.y*.21f,at.y*.55f-c.now*.5f,at.y*1.3f});
        float grain=ss(.35f,1.6f,1.f+speck[0]+.7f*speck[1]);
        V lamp=p*-1;float d2=dot(lamp,lamp);const float d0=d2;
        out+=V{1,.54f,.19f}*(min(9.f,glitter(lamp/sqrtf(d2)))*c.power*facing*(.25f+1.5f*grain)*230000/(d2+130000));
        if(sunlight>0)out+=mix(V{.80f,.92f,1},V{1.f,.93f,.80f},c.day)*(sunlight*min(12.f,glitter(sunDir))*.15f*(.2f+1.6f*grain));
        if(near){
        // Whitecaps on the steep, high faces and a lace of surf at the reef.
        float lace=swirl[0]+.55f*swirl[1]-.8f*slick;                   // oil keeps the small ones from breaking
        const float gale=max(c.gale,c.wind);
        foam+=.85f*ss(8.2f-2.6f*gale,14.5f-3.6f*gale,crisp+3.2f*lace)*ss(.02f,.42f,lace);
        const bool mapped=World::imported();
        const float radius=len(at);
        const float edge=mapped&&radius<250?radius-world().shore(at):radius-96;
        if(radius<250){
            float reef=mapped?-5.f-3*max(0.f,edge):World::reef(at)-SEA,wash=reef+W.h*1.4f+15*field.f(at.x*1.6f,at.y*1.6f+c.now*14);
            float r=len(at);
            foam+=ss(-58,-8,wash+20*lace)*ss(-.35f,.45f,lace+.004f*wash)*1.05f*ss(250,150,r);
            foam+=.5f*expf(-sq((edge-8-12*lace-5*sinf(c.now*1.7f+at.x*.03f))/9))*ss(-.2f,.5f,lace);
        }
        // Surf working at the foot of the tower.
        float ax=abs(at.x),az=abs(at.y),wall=mapped?edge:max(max(ax,az)-World::TERRACE-3,(ax+az-2*World::TERRACE)*.707f-1);
        if(wall<60)foam+=1.25f*ss(17+30*lace+5*sinf(c.now*1.7f+(at.x+at.y)*.045f)+.8f*W.h,1,wall)*ss(-.75f,.25f,lace);
        if(Scatter::on){
            // The air stays in the water where the foam has long gone, in clouds that drift off with the swell.
            const float cloud=field.f(at.x*.55f+c.now*2.2f,at.y*.55f-c.now*1.3f),drift=.62f+.55f*cloud+.25f*swirl[0];
            const float surf=ss(150,4,wall+34*cloud),cap=gale*ss(4.5f-2*gale,13,crisp+2.4f*cloud);
            // In streaks: between them the water is as dark as the night.
            const float streak=ss(-.25f,.55f,field.f(at.x*.13f+c.now*.5f,at.y*.13f)+.55f*field.f(at.x*.9f-c.now*1.1f,at.y*.31f+c.now*.6f)+.3f*swirl[0]);
            const float beaten=max(0.f,drift)*(mix(1.2f,7.f,streak)*surf*surf+2.6f*cap*streak)+3*clamp(foam);
            const float lamp2=c.power*230000/(d0+130000);
            out+=(froth+V{1,.54f,.19f}*(.16f*lamp2*(.35f+.65f*facing)))*Scatter::milk(beaten)*((1-fresnel)*.85f*(1-.55f*close)*clamp(1+close*4.5f*(W.x*.6f+W.z*.4f),.25f,2.2f));       // near by the ripples shade it
        }
        V white2=froth;
        // Bubbles thin the foam into lace, and its lumps shade one another.
        float web=speck[2]+.7f*speck[3]+.45f*speck[4]*ss(1.4f,.2f,side);
        if(close>0)web+=close*(.55f*field.n(at.x*4.1f+c.now,at.y*4.1f)+.40f*field.n(at.x*11.f,at.y*11.f-c.now));                 // bubbles
        float cover=clamp(foam)*ss(.55f-1.15f*clamp(foam),1.05f-1.15f*clamp(foam),web+.42f);
        white2*=.70f+.38f*web+1.1f*(W.x*.5f+W.z*.35f);white2+=fires*(.30f*(.7f+.4f*web));
        out=mix(out,V{max(0.f,white2.x),max(0.f,white2.y),max(0.f,white2.z)},cover*.90f*ss(9000,900,depth));
        }
        if(oil.lit>.02f)out=mix(out,V{2.6f,.62f,.06f}*(.7f+.5f*swirl[0]),.85f*oil.lit);                             // it burns down here first
        float fog=1-expf(-depth/mix(15000.f,8200.f,c.gale));
        return mix(out,far[i],fog);
    };
    for(int j=j0;j<j1;j++)for(int i=0;i<w;i++){
        V sum;float far=1e9f;for(int k=0;k<spp;k++){float z;const V q=sample(i,j,k,z);sum+=z<1e8f?q:pix(i,j);far=min(far,z);}
        pix(i,j)=sum/spp;deep[j*w+i]=far;
    }
}
