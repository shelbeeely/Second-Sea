#pragma once
#include "bolt.h"
#include "scatter.h"
// A perspective ocean. Near the lens each ray marches the displaced surface;
// farther out the filtered tile supplies mean slope and roughness. Reflections
// read a blurred copy of the sky, and trace the lighthouse itself.
void Plate::water(){
    if(!ocean.ready()||c.size<=0)return;
    const float level=c.horizon,F=cam.F,H=c.height();
    const float bottom=c.shot==6?min(Canvas::bottom(),c.line+44):Canvas::bottom();
    if(level>=bottom&&!close())return;                  // a part of the picture may have no sea in it, but it has its haze
    V top=air.at(960,20,400)*.75f;
    // The haze has the light of the sky low in the middle. A bolt that comes down just there does not light it from end to end.
    haze=mix(air.at(960,level-14,90),calm,min(1.f,struckBy*25));
    V sunDir;float sunlight=0;
    if(c.radius>0){sunDir=cam.ray(c.sun.x,c.sun.y);sunlight=(1-c.cover)*(c.gale>0?1-c.cover:1);}      // not before the sun itself is out
    Rig mirror=rig;mirror.haze=haze;
    // In the trough the crests stand over the horizon.
    const float crest=max(15.f,ocean.crest),high=max(H,6.f);const bool low=H<crest;
    // How near the water may be before the lens: Jack has it at his chin.
    const float first=clamp(.35f*(cam.eye.y-SEA-ocean.height({cam.eye.x,cam.eye.z},3)),.4f,5.f);const int finer=int(7.9f*logf(5/first));
    deep.assign(img.size(),1e9f);below.body.assign(img.size(),V{});below.clear.assign(img.size(),0);below.w=w;below.h=h;below.s=s;below.ox=ox;below.level=level+oy;below.cam=cam;
    int j0=std::clamp(int(((low?level-(crest-H)*F/120:level)+oy)*s),0,h),j1=min(h,int((bottom+oy)*s)+1);
    const float facing=.22f+.78f*sq(clamp(cosf(c.turn)*.5f+.5f)),lit=.26f+.10f*rig.key.y+.35f*c.clear*sunlight;
    froth=(air.at(960,level*.6f,500)*1.15f+rig.key*.30f)*(.8f+.4f*lit);
    // Three samples a pixel: crests are grazing-angle edges and shimmer at one.
    const int spp=3;
    vector<V> far(w);
    for(int i=0;i<w;i++)far[i]=mix(air.at((i+.5f)*px-ox,level-9,46),haze,.25f);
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
    // `under` is the light that comes out of the water, `clear` how much of what lies in it gets out with it.
    auto sample=[&](int i,int j,int pass,float& at_,V& under,float& clear)->V{
        float x=(i+fract(.7548777f*(pass+.5f)))*px-ox,y=(j+(pass+.5f)/spp)*px-oy,v=low?y-level:max(.30f,y-level);
        V ray=cam.right*((x-960)/F)+V{0,-v/F,0}+cam.fwd;
        float depth=v>0?H*F/v:26000;
        if(depth>26000||depth<=0)depth=26000;
        float side=depth/F*px;
        // March the crests where they are large enough to hide one another.
        if(depth<5200||low){
            float a=(H-crest)*F/v,b=(H+crest)*F/v;
            if(low){a=first;b=v>.3f?min(6000.f,b):v<-.3f?min(6000.f,(H-crest)*F/v):6000;}
            float prev=a,gap=0,z=a,before=a,wide=1e9f;bool hit=false,begun=false;
            // Before a low lens the steps grow with the way, but never beyond what the shortest roller needs: longer ones strode over
            // its crests, one row of the picture here and the next one there.
            const int n=low?112+2*finer:depth<1500?16:14;const float each=(b-a)/n,grow=low?powf(b/a,1.f/n)-1:0;
            const auto next=[&](float z){return low?z+min(z*grow,38+.010f*z):z+each;};
            const Ocean::Foot foot(low?max(2.f,b/n*.05f):max(side*2,(b-a)/n*.35f));
            // Nothing can be hit above the highest crest.
            while(z<b&&cam.eye.y+ray.y*next(z)-SEA>ocean.crest)z=next(z);
            const auto above=[&](float z){const V e=cam.eye+ray*z;return e.y-SEA-ocean.height({e.x,e.z},foot);};
            for(;;z=min(b,next(z))){
                float over=above(z);
                // A look that only grazes a crest came down to it and went up again between two steps: ask at its lowest too.
                if(low&&over>=0&&gap<wide&&gap<over&&gap<.06f*(z-before)){
                    const float l=prev-before,r=z-prev,p0=(wide-gap)/l,p1=(over-gap)/r,m=prev+clamp(.5f*(p0*r-p1*l)/(p0+p1),-.9f*l,.9f*r),g=above(m);
                    if(g<0){if(m<prev){prev=before;gap=wide;}z=m;over=g;}
                }
                if(over<0){
                    // Where it goes in, to a tenth of a step. By the steps alone a far crest had edges like a stair.
                    depth=z;
                    if(begun){float from=prev,g0=gap,to=z,g1=over;for(int t=0;t<3;t++){const float m=mix(from,to,g0/(g0-g1)),g=above(m);depth=m;if(g<0){to=m;g1=g;}else{from=m;g0=g;}}}
                    hit=true;break;}
                before=prev;wide=begun?gap:1e9f;prev=z;gap=over;begun=true;if(z>=b*.9999f)break;
            }
            if(!hit){if(low&&v<=.3f){at_=1e9f;return{};}if(low)depth=max(b,min(26000.f,high*F/v));else depth=b;}
        }
        at_=depth;side=depth/F*px;const float along=depth*depth/(F*high)*px/spp*1.4f;
        V p=cam.eye+ray*depth;P at={p.x,p.z};
        // Five taps along the long axis of the pixel footprint. Each keeps its own slope: a lamp shines in the one that faces it and not in the next.
        constexpr int TAPS=5;P tilt[TAPS];float rough[TAPS];
        Ocean::Wave W;P back={cam.fwd.x,cam.fwd.z};Ocean::Blend foot(max(side*1.1f,along*.24f));
        // The ripples are read finer than the pixel. A handful of them catch the lamp and the others do not, and so the sea glitters.
        foot.level[2]=max(0,foot.level[2]-2);
        const V great=along<30?ocean.rolling(at):V{};const float drops=c.rain*Patter::gust(at,Chop::WIND,c.now);const Patter::Slope struck_=Patter::on(at,c.now,drops,side);
        for(int k=0;k<TAPS;k++){
            const P u=at+back*(along*.2f*(k-2));auto q=ocean.small(u,foot);const V r=along<30?great:ocean.rolling(u);q.x+=r.x;q.z+=r.y;q.h+=r.z;
            const auto t=side<.2f&&along>.12f&&k!=2?Patter::on(u,c.now,drops,side):struck_;q.x+=t.x;q.z+=t.z;q.s+=t.s;
            tilt[k]={q.x,q.z};rough[k]=q.s;W.x+=q.x/TAPS;W.z+=q.z/TAPS;W.h+=q.h/TAPS;W.s+=(q.s+q.x*q.x+q.z*q.z)/TAPS;
        }
        W.s=max(0.f,W.s-W.x*W.x-W.z*W.z);const float lifts=ocean.heaves(at).z;W.h-=lifts;     // that one is no thinner than the water round it
        // The fuel. It lies thick and smooth on the small waves, in rainbows where it is thinnest.
        Fuel::Film oil{};for(const Blaze& b:blazes){const auto f=b.film(at);if(f.thick+f.under>oil.thick+oil.under)oil=f;}
        const float slick=ss(.03f,.7f,oil.thick);W.s*=1-.6f*slick;
        // Right before the eyes: ripples a hand wide and less, and a ring for every drop of the rain.
        const float close=ss(.16f,.02f,side)*(1-.8f*slick);
        if(close>0){
            const P q=rot(at,1.9f)*1.25f+P{c.now*3.4f,-c.now*2.2f},r=rot(at,.35f)*3.4f+P{-c.now*4.6f,c.now*3.1f};
            const F8 chop=Noise::n8(F8{q.x,q.y+17,r.x,r.y+29,q.x*.5f,q.y*.5f+7},F8{q.y,q.x,r.y,r.x,q.y*.5f,q.x*.5f});
            W.x+=close*.045f*chop[2];W.z+=close*.045f*chop[3];
        }
        // Round him the water climbs a little way up, and ripples run out.
        P off;const float skirt_=skirt.edge.empty()?1e9f:skirt.off(at,off);
        if(skirt_<Skirt::REACH){
            const float runs=.15f*expf(-skirt_/5)*ss(0,.5f,skirt_)*sinf(2.3f*skirt_-8*c.now)*(.7f+.6f*field.f(at.x*4,at.y*4)),climbs=-.7f*expf(-skirt_/.14f);
            const P t=off*(runs+climbs);W.x+=t.x;W.z+=t.y;for(P& q:tilt)q=q+t;
        }
        float foam=0;
        const bool near=depth<9000;               // farther out, foam fades to nothing
        const float rise=ocean.swell(at)-lifts,crisp=W.h-.62f*rise;            // the foam is on the small waves, and more of it on the backs of the great ones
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
                // Far off a pixel holds many small waves, and what they show of the tower is as rough as they are.
                const float many=ss(1.5f,15,along);V sum;float got=0;const int rays=c.shot==6?3+int(5*many):1;
                for(int k=0;k<rays;k++){
                    uint32_t seed=hash32(i*83492791u^j*73856093u^uint32_t(c.tick)*19349663u)+k*977+pass*7001;
                    float a=TAU*rnd(seed),r=mix(.30f,1.f,many)*sigma*sqrtf(-2*logf(max(1e-4f,rnd(seed+1))));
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
        V body=mix(V{.0014f,.0052f,.0075f},V{.0050f,.0230f,.0260f},ss(-9,17,W.h));
        // The light of the sky in a thin crest, from all sides, is there either way.
        body+=V{.007f,.036f,.036f}*(ss(3,16,W.h)*ss(.0f,.30f,W.x*cam.fwd.x+W.z*cam.fwd.z));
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
        V out=body*(1-fresnel)+sky*fresnel;clear=1-fresnel;
        // Analytic glitter for the lamp and the sun.
        auto glitter=[&](V to){
            V half=norm(to+eye);if(half.y<.05f)return 0.f;
            const float sx=-half.x/half.y,sz=-half.z/half.y;float sum=0;
            for(int k=0;k<TAPS;k++){const float s2=rough[k]*(1-.6f*slick)+.0020f,e=(sq(sx-tilt[k].x)+sq(sz-tilt[k].y))/(2*s2);if(e<20)sum+=expf(-e)/s2;}
            float fr=.02f+.98f*powf(1-clamp(dot(to,half)),5);
            return fr*sum/(TAPS*TAU)/(4*max(.06f,cosv)*sq(sq(half.y)));
        };
        V lamp=p*-1;float d2=dot(lamp,lamp);const float d0=d2;
        out+=V{1,.54f,.19f}*(min(60.f,2.6f*glitter(lamp/sqrtf(d2)))*c.power*facing*230000/(d2+130000));
        if(sunlight>0)out+=mix(V{.80f,.92f,1},V{1.f,.93f,.80f},c.day)*(sunlight*min(40.f,glitter(sunDir))*.15f);
        if(near){
        const float gale=max(c.gale,c.wind),calms=.8f*slick;          // oil keeps the small ones from breaking
        // Along the wind and across it: what has broken is drawn out into streaks.
        const P w={dot(at,Chop::WIND)-c.now*3,at.y*Chop::WIND.x-at.x*Chop::WIND.y};
        const P u=w+P{5,5}*swirl[0];
        const F8 v=Noise::n8(F8{u.x*.055f,u.x*.15f,u.x*.41f,u.x*1.1f,w.x*.007f,w.x*.018f,u.x*2.9f,w.x*.03f},F8{u.y*.10f,u.y*.24f,u.y*.55f,u.y*1.2f,w.y*.060f,w.y*.17f,u.y*3.1f,w.y*.05f+40});
        // Foam is lace: threads where bubbles are pushed together, with holes of all sizes between them.
        auto thread=[](float x){return 1-min(1.f,2.1f*fabsf(x));};
        const float fine=ss(1.6f,.2f,side),web=.34f*thread(v[0])+.32f*thread(v[1])+.20f*thread(v[2])+fine*(.12f*thread(v[3])+.10f*close*thread(v[6]))+.09f*(1-fine);
        const float streak=ss(.30f,.95f,.6f*thread(v[4])+.5f*thread(v[5]));
        // It breaks where the wind sea folds, and most of all on the backs of the great ones; it lies on the water for a while after.
        const float top=ss(2.5f,10,crisp+2*v[7]),fresh=ocean.broken(at,foot)*(1-calms);
        foam+=min(.78f,fresh*(.45f+.55f*top)*gale+.52f*ss(8.6f-2.4f*gale,15.5f-3.2f*gale,crisp+2.4f*swirl[0]+1.5f*v[1])*(1-calms)+.40f*gale*streak*(.35f+.65f*top)*(1-calms));
        const float lace=swirl[0]+.55f*swirl[1]-calms;
        const bool mapped=World::imported();
        const float radius=len(at);
        const float edge=mapped&&radius<250?world().offshore(at):radius-96;
        if(radius<250){
            float reef=mapped?-5.f-3*max(0.f,edge):World::reef(at)-SEA,wash=reef+(W.h-PILE*ocean.shoal(at).z)*1.4f+15*field.f(at.x*1.6f,at.y*1.6f+c.now*14);
            foam+=ss(-58,-8,wash+20*lace)*ss(-.35f,.45f,lace+.004f*wash)*.85f*ss(250,150,radius);
            foam+=.5f*expf(-sq((edge-8-12*lace-5*sinf(c.now*1.7f+at.x*.03f))/9))*ss(-.2f,.5f,lace);
        }
        // Surf working at the foot of the tower.
        float ax=abs(at.x),az=abs(at.y),wall=mapped?edge:max(max(ax,az)-World::TERRACE-3,(ax+az-2*World::TERRACE)*.707f-1);
        if(wall<60)foam+=1.05f*ss(17+30*lace+5*sinf(c.now*1.7f+(at.x+at.y)*.045f)+.8f*(W.h-PILE*ocean.shoal(at).z),1,wall)*ss(-.75f,.25f,lace);
        if(skirt_<Skirt::REACH)foam+=(.75f*expf(-sq(skirt_/1.1f))+.42f*expf(-skirt_/4.f))*ss(-.35f,.35f,lace);
        if(!skirt.wake.empty())foam+=.95f*skirt.churned(at)*ss(-.30f,.40f,lace);
        foam=clamp(foam);
        if(Scatter::on){
            // The air that a breaker has beaten into the water shows round its foam and for some time after, turquoise. Elsewhere the sea is as dark as the night.
            const float cloud=field.f(at.x*.55f+c.now*2.2f,at.y*.55f-c.now*1.3f),surf=ss(70,2,wall+26*cloud);
            const float beaten=max(0.f,.55f+.6f*cloud+.5f*(web-.5f))*(3.2f*surf*surf+1.1f*fresh*gale)+2.2f*foam*foam+(skirt_<Skirt::REACH?.35f*expf(-skirt_/4):0.f);
            const float lamp2=c.power*230000/(d0+130000);
            out+=(froth+V{1,.54f,.19f}*(.16f*lamp2*(.35f+.65f*facing)))*Scatter::milk(beaten)*((1-fresnel)*.85f*(1-.55f*close)*clamp(1+close*4.5f*(W.x*.6f+W.z*.4f),.25f,2.2f));       // near by the ripples shade it
        }
        // Its lumps shade one another.
        V white2=froth*(.55f+.75f*web+1.1f*(W.x*.5f+W.z*.35f));white2+=fires*(.13f*(.4f+.9f*web));
        const float cover=ss(1-foam,1.42f-foam,web+.05f)*ss(0,.06f,foam);
        out=mix(out,V{max(0.f,white2.x),max(0.f,white2.y),max(0.f,white2.z)},cover*.92f*ss(9000,900,depth));clear*=1-cover*.92f;
        }
        if(oil.lit>.02f)out=mix(out,V{2.6f,.62f,.06f}*(.7f+.5f*swirl[0]),.85f*oil.lit);                             // it burns down here first
        float fog=1-expf(-depth/mix(15000.f,8200.f,c.gale));
        clear*=(1-fog)*(1-.8f*slick);under=body*clear;
        return mix(out,far[i],fog);
    };
    for(int j=j0;j<j1;j++)for(int i=0;i<w;i++){
        V sum,under;float far=1e9f,clear=0;for(int k=0;k<spp;k++){float z,f=0;V u;const V q=sample(i,j,k,z,u,f);sum+=z<1e8f?q:pix(i,j);far=min(far,z);under+=u;clear+=f;}
        pix(i,j)=sum/spp;deep[j*w+i]=far;below.body[j*w+i]=under/spp;below.clear[j*w+i]=clear/spp;
    }
}
