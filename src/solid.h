#pragma once
#include "aura.h"
#include "searchlight.h"
#include "neon.h"
#include "scatter.h"
#include "slick.h"
#include "flight.h"
#include "fuselage.h"
#include "patina.h"
#include "stone.h"
#include "model.h"
#include "jack.h"
#include "hull.h"
#include "cut.h"
#include "entrance.h"
#include "placard.h"
#include "fauna.h"
// Materials and light transport for traced geometry. One key light with a
// shadow ray, a sky dome with ambient occlusion, the lamp itself and, under
// water, light falling from the surface and rising from the city.
struct Rig {
    V dir={-.62f,.50f,.42f},key,zenith,skyline,ground,haze;
    float thin=1.f/9000,lamp=0,gate=0,berth=1,wet=1,seconds=0,story=0,city=0,song=0;
    float neon=1,mark[2]={.07f,.07f};                       // the signs, in the order they come on; the lamps on the depth plates
    float arch[5]={.8f,.8f,.8f,.8f,1};                     // the entrance: the words on its four arches; its lamps
    V spot,beam,at;                                       // the searchlight: its colour, where it points, where it is
    int reflections=0;
    float inscription[4]={1,1,1,1}; // ride-clock fade, independent of the lamp drum
    float arrival=0;
    float stationPower=1, sculptureLight=0;
    bool dockArt=false;
    const DockPrint* print=nullptr;
    float dockTime=0,bubblePower=0,pixelAngle=1/1320.f;   // how wide a pixel is, one unit before the lens
    float galleryLight=1;
    float waterDepth=0,beamPower=1,dockLight=0;
    float floorPitch=0;
    bool under=false;
    bool dry=false;                                       // no rain on the lamp glass
    const Aura* aura=nullptr;const Searchlights* beams=nullptr;float bounce=0;      // under water: the light that gets to a place, the beams that stand there, and how bright the city burns
    const Fires* fires=nullptr;                          // the fuel that burns on the water, where there is any
    float fire=0;                                         // how much of the burning fuel one sees overhead from under water
    const Mesh* him=nullptr;                              // Jack, when he is here, for the shadows of the floodlights
};
struct Shader {
    const Scene& scene;
    const Rig& g;
    uint32_t seed;
    int ambient=1;
    float r(){return rnd(++seed);}
    // What the lamps on the landing throw on a place there.
    V landing(V p,V n)const{
        if(!World::imported()||fabsf(p.x-64)>150||fabsf(p.z)>150||p.y>-190||p.y<-372)return {};
        V sum;Shader local=*this;
        for(int i=0;i<4;i++){
            V to=World::LANDING[i]-p;to.y+=(local.r()-.5f)*5;to.x+=(local.r()-.5f)*1.4f;to.z+=(local.r()-.5f)*1.4f;
            const float l2=dot(to,to),far=sqrtf(l2),c=dot(n,to)/far;if(c<=0||far<3)continue;
            const float light=90/(l2+32)*c;if(light<.004f||scene.blocked(p,to/far,far-3.4f))continue;
            sum+=V{1,.60f,.25f}*light;
        }
        return sum;
    }
    // The same four lamps as what is wet or polished gives them back: `mirror` from p, and how much that is spread.
    V lamps(V p,V mirror,float spread)const{
        if(!World::imported()||fabsf(p.x-64)>110||fabsf(p.z)>110||p.y>-190||p.y<-372)return {};
        V sum;
        for(const V& at:World::LANDING){
            const V to=at-p;const float flat_=max(1e-4f,sq(mirror.x)+sq(mirror.z)),t=(to.x*mirror.x+to.z*mirror.z)/flat_;if(t<=0)continue;
            const float wide=1.5f+spread*t,off=sqrtf(sq(to.x-mirror.x*t)+sq(to.z-mirror.z*t)),over=max(0.f,fabsf(to.y-mirror.y*t)-3.4f),glow=expf(-(sq(off)+sq(over))/sq(wide))*1.5f/wide;
            if(glow<.004f||scene.blocked(p,mirror,max(.1f,t-3.4f)))continue;
            sum+=V{1,.62f,.27f}*(3.2f*glow);
        }
        return sum;
    }
    V env(V d)const{
        if(g.under){
            float up=.5f+.5f*d.y;
            return mix(g.ground,g.zenith,ss(.15f,.95f,up))+g.key*(.6f*powf(max(0.f,d.y),6));
        }
        // Rough metal never mirrors a hard horizon.
        V c=mix(g.ground,mix(g.skyline,g.zenith,powf(max(0.f,d.y),.6f)),ss(-.16f,.13f,d.y));
        return c+g.key*(1.4f*powf(clamp(dot(d,g.dir)),14));
    }
    // What light comes to a thing in open water from there: the city, green and far below; the water it lights; and the
    // surface overhead with the storm and the fires on it. A silver fish shows nothing else.
    V sea(V p,V d)const{
        const V to=V{World::HEART.x,60,World::HEART.y}-p;const float far=sqrtf(dot(to,to)),toward=dot(d,to)/far,down=ss(.35f,-.75f,d.y),high=ss(300,790,p.y);
        V all=V{.012f,.070f,.066f}*(g.city*(.07f+.36f*down))+env(d)*.35f;
        all+=V{.050f,.40f,.29f}*(g.city*(.05f+.95f*powf(clamp(.5f+.5f*toward),5))*(.35f+.65f*down)*expf(-far/2600));
        return all+(V{.110f,.240f,.270f}*(.6f+3.f*g.song)+V{.34f,.115f,.026f}*g.fire)*(high*ss(.26f,.80f,d.y));
    }
    // And what falls on a side of it that looks to `n`: from all of the water before it.
    V bathed(V p,V n)const{return (sea(p,n)*2+sea(p,norm(n+V{0,1.2f,0}))+sea(p,norm(n+V{0,-1.2f,0})))*.25f;}
    // The eye gets used to green light, and still tells a red fish from a grey one.
    static V seen(V light,float by=.38f){return mix(light,V{1.08f,1,.86f}*luma(light),by);}
    // A layer of a jellyfish: how much of what is behind it it hides, and its own light, which is what comes through it.
    float gel(V p,V d,V n,P uv,uint32_t id,V& glow)const{
        const uint32_t part=id%Fauna::GELS;const float across=max(.10f,fabsf(dot(n,d)));V ink{.80f,.84f,.80f};float thick=.05f;
        if(part==Fauna::BELL||part==Fauna::MOON){
            const float s=uv.y,a=uv.x*TAU,ray=.5f+.5f*cosf(a*(s>.45f?32:16)),band=.5f+.5f*cosf(16*a);
            if(part==Fauna::BELL){ink=mix(mix(V{1.f,.42f,.10f},V{.86f,.40f,.19f},ss(.12f,.45f,s)),V{.80f,.70f,.58f},ss(.45f,.95f,s));thick=mix(.66f,.20f,ss(.05f,.75f,s))+.13f*powf(ray,3)*ss(.25f,.5f,s)*ss(1.f,.8f,s)+.10f*ss(.93f,1,s);
                ink=mix(ink,V{.62f,.20f,.09f},.5f*powf(band,6)*ss(.3f,.55f,s)*ss(.98f,.8f,s));}
            else{const float ring=fabsf(len(P{s*cosf(a)-.24f*(cosf(a)>0?1.f:-1.f),s*sinf(a)-.24f*(sinf(a)>0?1.f:-1.f)})-.13f);thick=.055f+.05f*powf(ray,8)*ss(.3f,.6f,s)+.42f*ss(.055f,.02f,ring)+.12f*ss(.94f,1,s);ink=mix(ink,V{.86f,.58f,.66f},ss(.06f,.02f,ring));}
            thick=1-powf(1-min(.96f,thick),.55f/across+.45f);
        }else if(part==Fauna::VEIL){thick=.16f*(1-.5f*uv.y)*min(2.f,.6f+.4f/across)+.10f*ss(.12f,.0f,min(uv.x,1-uv.x));ink=V{.86f,.78f,.76f};}
        else if(part==Fauna::ARMS){ink=mix(V{.40f,.105f,.045f},V{.74f,.40f,.24f},ss(.10f,.0f,min(uv.x,1-uv.x))+.35f*uv.y);thick=.42f*(1-.6f*uv.y)*min(2.2f,.5f+.5f/across);thick=min(.9f,thick);}
        else{ink=V{.86f,.80f,.70f};thick=.36f*(id/Fauna::GELS)/31.f*(1-.75f*uv.y)*ss(0,.03f,uv.y);}
        // Gelatine throws the light on mostly as it came, so it shines most where the city is behind it.
        V light=sea(p,d)*1.15f+sea(p,V{0,1,0})*.45f+sea(p,d*-1)*.35f+V{.004f,.012f,.012f};
        if(g.spot.y>0){const V to=g.at-p;const float l2=dot(to,to),r=sqrtf(l2),on=-dot(to,g.beam)/r;light+=g.spot*((.70f*ss(.950f,.985f,on)+.30f*ss(.35f,.98f,on)+.010f)*(.35f+.65f*sq(clamp(.5f-.5f*dot(d,to)/r)))*g.beamPower*60000/(l2+5200)*expf(-r/420));}
        glow=ink*seen(light);return clamp(thick);
    }
    // One glossy bounce. Fixed disk samples avoid sparkle between frames.
    V reflected(V from,V mirror,V flat,float power,int depth){
        if(!g.reflections||depth>=2||dot(mirror,flat)<=0)return env(mirror);
        V x=norm(cross(mirror,abs(mirror.y)>.99f?V{1,0,0}:V{0,1,0})),y=cross(mirror,x),sum{};
        for(int i=0;i<g.reflections;++i){
            float a=2.399963f*i,r=sqrtf(i/(g.reflections*(power+2.f)));
            V ray=norm(mirror+(x*cosf(a)+y*sinf(a))*r);
            Hit h;h.t=g.under?2400:6000;
            V sky=env(ray);
            if(dot(ray,flat)>0 && scene.nearest(from,ray,h)){
                Shader bounce{scene,g,seed,0};
                V light=bounce.shade(from,ray,h,2);
                float k=h.t*(g.under?.0012f:g.thin);
                V trans={expf(-k*(g.under?2.4f:1)),expf(-k),expf(-.85f*k)};
                sky+=(light-sky)*trans;
            }
            sum+=sky;
        }
        return sum/float(g.reflections);
    }
    static float beads(P p,float seconds,P& bend){
        // Rain on the glazing: static beads and a few that run.
        float hit=0;
        for(int layer=0;layer<3;layer++){
            float s=layer==0?.86f:layer==1?1.7f:3.6f;
            P q=p*s;q.x+=.37f*sinf(q.y*.9f+layer*2.1f);             // no two rows line up
            if(layer==2)q.y+=seconds*(1.2f+2.2f*rnd(int(floorf(q.x))*71+9));
            int i=int(floorf(q.x)),j=int(floorf(q.y));
            uint32_t h=hash32(i*7919+j*104729+layer*31337);
            if(rnd(h)>(layer==0?.10f:layer==1?.26f:.13f))continue;
            float rad=.16f+.26f*rnd(h+1);
            P o={i+.5f+(rnd(h+2)-.5f)*(1-2*rad),j+.5f+(rnd(h+3)-.5f)*(1-2*rad)},d=q-o;
            d.y*=.84f;float l=len(d)/rad;
            if(l<1){bend=d/rad;hit=max(hit,ss(1,.72f,l));}
        }
        return hit;
    }
    V flameColor(float x)const{return mix(V{1,.36f,.075f},V{1,.76f,.40f},clamp(x));}
    // The lens ball. Six bull's-eyes stand about its waist, each a bright centre
    // in even, unbroken rings that follow the ball. Like any Fresnel lens, one
    // throws the lamp out along its own axis, so it flares only while it faces
    // the lens. `n` is the point on the ball and `d` the ray, in the ball's own
    // turning frame; `px` is the width of a pixel there.
    V glassPanel(V n,V d,float px)const{
        const float core=.19f,step=.078f;                       // in radians from the axis
        // The eye that faces the lens has the wider reach. A point halfway between
        // two belongs to neither, so there is no seam to see.
        float own=-1e9f,next=-1e9f,rad=0;V axis;
        for(int i=0;i<6;i++){
            const float a=i*PI/3;const V e={sinf(a),0,cosf(a)};
            const float r=acosf(clamp(dot(n,e),-1.f,1.f)),s=-r-.85f*acosf(clamp(-dot(d,e),-1.f,1.f));
            if(s>own){next=own;own=s;rad=r;axis=e;}else next=max(next,s);
        }
        const float round=ss(.92f,.74f,rad)*ss(0,.16f,own-next),facing=clamp(-dot(n,d));
        const V out=norm(n*cosf(rad)-axis+V{0,1e-6f,0}),side={axis.z,0,-axis.x};
        // Where the lamp stands as this ring sees it, off the axis of the eye.
        const float x=dot(d,side)/max(.05f,-dot(d,axis)),y=.30f*d.y/max(.05f,-dot(d,axis));
        const P off={x+.11f*rad*dot(out,side),y+.11f*rad*out.y};
        const float fire=expf(-dot(off,off)/sq(.125f)),near=expf(-dot(off,off)/sq(.42f));
        // Rings: a dark riser, then a face that rounds up to the next one. They
        // soften to plain glass where a ring is only a few pixels wide.
        const float fine=ss(2.f,6.f,step*World::LENS_BALL*(.35f+.65f*facing)/px)*round;
        const float q=rad<core?rad/core:fract((rad-core)/step);
        const float face=rad<core?ss(1.f,.90f,q):ss(0,.20f,q)*ss(1,.86f,q);
        const float cut=1-fine*(1-face);
        V c=V{.17f,.070f,.022f}*(g.lamp*(.30f+.70f*facing*facing)*(.45f+.55f*cut)*(1+1.6f*near*round));
        c+=flameColor(.35f+.9f*fire)*(g.lamp*2.2f*fire*round*(.10f+.90f*cut*cut)*(rad<core?1.15f:1.f));
        // The faces lean, and catch a little of the sky.
        const V lean=norm(n+out*(fine*(rad<core?.10f*q:.05f+.26f*q)));
        c+=env(d-lean*(2*dot(d,lean)))*(.045f+.16f*fine*(rad>core)*bell((q-.80f)*9))*V{.86f,1,.94f};
        return c+V{.004f,.008f,.008f};
    }
    V bump(V n,V p,float f,float amount)const{
        V q=p*f;float e=.35f;
        const Four h=fbm3(q,q+V{e,0,0},q+V{0,e,0},q+V{0,0,e});float a=h.at[0];
        V d={h.at[1]-a,h.at[2]-a,h.at[3]-a};
        return norm(n-(d-n*dot(d,n))*(amount/e));
    }
    V shade(V o,V d,Hit h,int depth=0,float *galleryReach=nullptr){
        V glare,tint={1,1,1};
        float past=0;
        for(int pass=0,veils=0;pass<3;pass++){
            const Instance& I=scene.all[h.inst];
            const auto& s=I.mesh->skin[h.tri];
            const auto& f=I.mesh->face[h.tri];
            float w0=1-h.u-h.v;
            V n=norm(I.out(s.n[0]*w0+s.n[1]*h.u+s.n[2]*h.v));
            V flat=norm(I.out(cross(f.e,f.f)));
            if(dot(flat,d)>0)flat=flat*-1;
            if(dot(n,flat)<0)n=n*-1;
            V p=o+d*h.t,q=I.in(p);
            P uv=s.uv[0]*w0+s.uv[1]*h.u+s.uv[2]*h.v;
            Mat m=s.mat;
            if(m==ARCADE_GLASS&&pass<2){
                const float grazing=1-clamp(abs(dot(flat,d)));
                const float weight=mix(.0035f,1.f,powf(grazing,5));
                glare+=tint*reflected(p+flat*.03f,d-flat*(2*dot(d,flat)),flat,600,depth)*weight;
                tint=tint*V{.85f,.95f,.97f}*(1-weight);
                past+=h.t;o=p+d*.03f;h=Hit{};
                const bool found=scene.nearest(o,d,h);
                // Keep surface depth for reflections, but let backlight cross both panes.
                if(galleryReach) *galleryReach=found ? past+h.t : 3600.f;
                if(!found)return glare+tint*env(d);
                continue;
            }
            if(m==JELLY&&veils<40){                                   // a jellyfish is all veils, one behind another
                V glow;const float thick=gel(p,d,n,uv,s.id,glow);
                glare+=tint*glow*thick;tint*=1-thick;if(luma(tint)<.004f)return glare;
                veils++;pass--;past+=h.t;o=p+d*.004f;h=Hit{};const bool found=scene.nearest(o,d,h);if(galleryReach)*galleryReach=found?past+h.t:3600.f;
                if(!found)return glare+tint*env(d);
                continue;
            }
            // The glass of the tunnels. From afar the light on it is all one sees of it; near by one looks through, past the
            // bloom of the lamps on it, algae that have grown in from the frames, and what the pane gives back.
            if(m==TUBE&&pass<2){
                const float far=past+h.t,film=ss(130,420,far);
                if(film<1){
                    if(dot(n,d)>0)n=n*-1;
                    const float c1=min(1.f,abs(dot(n,d))),fr=.04f+.96f*powf(1-c1,5),grow=fbm3(q*.21f,4),fine=fbm3(q*1.7f,3);
                    const float edge=min(min(uv.x,1-uv.x)*2.2f,min(uv.y,1-uv.y)),weed=.80f*ss(.16f,-.02f,edge+.22f*grow+.06f*fine),dull=clamp(.07f+.16f*ss(.0f,.45f,grow+.4f*fine));
                    const float cover=max(film,1-(1-weed)*(1-dull));
                    const V glow=surface(p,q,d,n,flat,uv,m,s.id,I,far,depth);
                    glare+=tint*(glow*mix(.10f,1.f,film)*cover*(1-.8f*weed*(1-film))+V{.010f,.026f,.014f}*(g.city*weed*(1-film)*(.7f+.6f*fine)));
                    if(g.reflections&&film<.5f)glare+=tint*reflected(p+n*.03f,d-n*(2*dot(d,n)),n,300,depth)*(fr*(1-film)*(1-weed));
                    else glare+=tint*env(d-n*(2*dot(d,n)))*(fr*(1-film)*(1-weed)*.5f);
                    tint*=(1-cover)*(1-fr);past+=h.t;o=p+d*.02f;h=Hit{};
                    if(!scene.nearest(o,d,h))return glare+tint*env(d);
                    continue;
                }
            }
            if(m==PANE&&pass<2){
                n=I.out(norm(q));if(dot(n,flat)<0)n=n*-1;      // a true ball: no facets in its highlight
                float c1=min(1.f,abs(dot(n,d))),fr=.04f+.96f*powf(1-c1,5);
                if(g.reflections&&g.under)fr=mix(.0035f,1.f,powf(1-c1,5));
                glare+=tint*reflected(p+flat*.03f,d-n*(2*dot(d,n)),flat,850,depth)*(fr*.9f);
                P bend;const float drop=beads({atan2f(q.x,q.z)*World::GLOBE,q.y},g.seconds,bend);
                V side=norm(cross({0,1,0},n));
                if(drop>0&&dot(n,d)<0){
                    glare+=tint*V{.55f,.70f,.74f}*(drop*.10f*bell((bend.y-.52f)*5)*bell((bend.x+.25f)*3));
                    glare+=tint*V{1,.55f,.2f}*(drop*g.lamp*.22f*bell((bend.y+.55f)*5));
                    d=norm(d+(side*bend.x+V{0,bend.y,0})*(-.16f*drop));
                    tint*=1-.22f*drop;
                }
                // Ruby in the glass: deepest at the limb, where the path is longest.
                tint*=(1-.55f*fr);tint=tint*mix(V{1,.62f,.34f},V{.50f,.045f,.020f},powf(1-c1,1.3f));past+=h.t;
                // The lamp fills the whole ball with a coal glow, and the storm
                // leaves one hard highlight on it.
                if(pass==0){
                    glare+=V{1,.115f,.028f}*(g.lamp*(.09f+.22f*powf(c1,2.2f))+.012f);
                    const V m=d-n*(2*dot(d,n));const float hot=clamp(dot(m,norm(g.dir+V{0,.35f,0}-d*.55f)));
                    glare+=(g.key+V{.10f,.12f,.13f})*(1.6f*powf(hot,260)+.07f*powf(hot,22));
                }
                o=p+d*.02f;h=Hit{};
                if(!scene.nearest(o,d,h))return glare+tint*env(d);
                continue;
            }
            // The dome of Arcadia is clear. The light of the gardens hangs in the air under
            // it, thickest low down, and the panes show as a fine net of bars.
            if(m==CLEARDOME&&pass<2){
                const V mid={World::HEART.x,150,World::HEART.y};const float c1=min(1.f,abs(dot(n,d))),fr=.04f+.96f*powf(1-c1,5),line=clamp((past+h.t)/9000)*.5f;
                const float x=abs(fract(uv.x/15.5f)-.5f)*15.5f,y=abs(fract(uv.y/15)-.5f)*15,bar=1-ss(.35f,.9f+line*2,min(x,y));
                if(g.reflections){
                    float weight=mix(g.under?.0035f:.04f,1.f,powf(1-c1,5));
                    glare+=tint*reflected(p+flat*.03f,d-n*(2*dot(d,n)),flat,720,depth)*weight;
                }else glare+=tint*(V{.05f,.20f,.24f}*(fr*1.4f)+V{.10f,.42f,.44f}*(.05f+.22f*powf(clamp(dot(n,norm(V{-.35f,.8f,.45f}))),24)))*g.city;
                tint=tint*V{.80f,.93f,.92f}*((1-.6f*fr)*(1-.75f*bar));
                if(dot(o+d*h.t-mid,d)<0||pass==0){                   // the way through the air inside
                    const V l=p-mid;const float bq=dot(l,d),R=196,in=max(0.f,-bq+sqrtf(max(0.f,bq*bq-dot(l,l)+R*R)));const float low=expf(-max(0.f,p.y+d.y*in*.5f-150)/70);
                    if(dot(n,d)<0||dot(l,d)<0)glare+=tint*V{.10f,.74f,.66f}*(g.city*(1+.5f*g.song)*.25f*(1-expf(-in/230))*(.30f+.70f*low));
                }
                past+=h.t;o=p+d*.05f;h=Hit{};if(!scene.nearest(o,d,h))return glare+tint*env(d);
                continue;
            }
            return glare+tint*surface(p,q,d,n,flat,uv,m,s.id,I,past+h.t,depth);
        }
        return glare;
    }
    // How near a point is to the heart of the city, 0 to 1.
    static float heart(V p){return expf(-(sq(p.x-World::HEART.x)+sq(p.z-World::HEART.y))/sq(820));}
    // Street lamps wash the foot of every wall.
    V flood(V p,V flat)const{
        if(abs(flat.y)>.5f)return V{.010f,.13f,.075f}*(g.city*.08f);
        float pools=.70f+.30f*sinf((p.x+p.z)*.23f);
        // Lamps on the setbacks light the upper walls of the tall houses, or they would be lost in the dark up there.
        const V upper=V{.10f,.21f,.15f}*(g.city*ss(340,620,p.y)*(.45f+.55f*clamp(flat.z)));
        V hue=mix(V{.018f,.66f,.33f},V{.62f,.62f,.26f},powf(heart(p),5));
        return hue*(g.city*(.12f+.55f*heart(p))*pools*expf(-max(0.f,p.y)/27))+upper;
    }
    static constexpr float TORN=-60;                               // Flight::BREAK, where the cabin of the plane tore off
    // The walls and roofs of the city close to the lens: blocks and slabs, run-off, silt and moss. From afar it changes nothing.
    // What one look of a pixel covers so far away. A pattern goes over into its mean before it is finer than that, for every lens and
    // at every size of the picture. It is less than the pixel, which has several looks.
    float foot(float dist)const{return .6f*dist*g.pixelAngle;}
    void aged(V q,V flat,uint32_t id,float dist,float near_,V& base,V& emit,V& n)const{
        if(near_<=0)return;
        const bool wall=abs(flat.y)<.5f;const float a=abs(flat.x)>abs(flat.z)?q.z:q.x,up=clamp(flat.y),px=foot(dist),row=floorf(q.y/5.4f),along=a/12.5f+.5f*(int(row)&1),fx=fract(along),fy=fract(q.y/5.4f);
        const Four wear=fbm3(q*.9f,q*V{.05f,.022f,.05f}+V{3,1,7},V{q.x*.42f,q.y*.017f,q.z*.42f},V{q.x*.31f+9,q.y*.013f,q.z*.31f});const float grain=wear.at[0],run=wear.at[2];
        const float edge=wall?min(min(fy,1-fy)*5.4f,min(fx,1-fx)*12.5f):min(abs(fract(q.x/14)-.5f),abs(fract(q.z/14)-.5f))*14,gap=ss((wall?.22f:.16f)+px,.05f,edge)*ss(2.2f,.4f,px);
        const float own=wall?.84f+.32f*rnd(hash32(uint32_t(int(row))*977u+uint32_t(int(floorf(along)))*131u+id*7u)):1.f,moss=near_*ss(.02f,.40f,wear.at[3]+.45f*grain+.30f*up);
        const float f=mix(1.f,1.28f*(1-.60f*gap)*(1-(wall?.55f:.25f)*ss(-.06f,.38f,run))*(1+.75f*grain)*own,near_);
        base*=f;emit*=f;emit=mix(emit,emit*V{.55f,.95f,.45f},.65f*moss);base=mix(base,V{.040f,.070f,.030f}*(1+grain),.6f*moss);n=bump(n,q,1.7f,.10f*near_);
        const auto cut=Stone{Stone::BLOCK,px,1e3f,id}.face(q,flat);base*=cut.ink;emit*=cut.ink;n=norm(n+cut.tilt*near_);      // and from nearer still: stone.h
    }
    // Ferns and young palms against a window, seen as shadows on the glass: 1 where a frond is, softer the farther behind it
    // stands. Rows of plants, each with fronds that rise from one foot and hang over.
    static float fronds(P c,float wide,float tall,float soft,uint32_t seed){
        float shade=0;const float cell=floorf(c.x/wide);
        for(int k=-1;k<=1;k++){
            const uint32_t h=hash32(seed+uint32_t(int(cell)+k)*2654435761u);const P foot={(cell+k+.25f+.5f*rnd(h))*wide,24+tall*.55f*rnd(h+1)*(h&1)};
            const float l=tall*(.6f+.6f*rnd(h+2));
            for(int i=0;i<7;i++){
                const float a=(i-3+.7f*(rnd(hash32(h+i))-.5f))*.36f,sag=l*(.10f+.10f*abs(i-3));
                const P w=c-foot,go={sinf(a),cosf(a)},side={cosf(a),-sinf(a)};const float s=(w.x*go.x+w.y*go.y)/l;if(s<0||s>1)continue;
                const float off=w.x*side.x+w.y*side.y-(a>0?1:-1)*sag*s*s,leaflet=.35f+.65f*abs(fract(s*l*.42f+abs(off)*.30f)-.5f)*2,half=l*.17f*powf(sinf(PI*min(1.f,.08f+s*.95f)),.8f)*leaflet;
                shade=max(shade,ss(half+soft,half-soft,abs(off)));
            }
        }
        return shade;
    }
    V surface(V p,V q,V d,V n,V flat,P uv,Mat m,uint32_t id,const Instance& I,float dist,int depth){
        const bool stepped=(m==DECO_WALL||m==FACADE_GLASS)&&g.floorPitch>0;
        if(m==DECO_WALL)m=CITY;
        V base,emit;float metal=0,gloss=0,power=24;
        float up=clamp(flat.y);
        switch(m){
        case STONE:case CONCRETE:{
            if(id==786){                                               // the floor of a tunnel: small tiles, a way of green down the middle between two lines of brass, and always wet
                const float side=abs(uv.y),along=uv.x,px=foot(dist)/1.6f,wear=fbm3(q*.23f,4),fine=fbm3(q*2.1f,3);
                const bool way=side<5.2f;const float t=way?1.30f:.92f,a=along/t+(way?.5f*(int(floorf(uv.y/t))&1):0),c=uv.y/t;
                const uint32_t k=hash32(uint32_t(int(floorf(a))*7919+int(floorf(c))*104729));
                const float gap=min(.5f-abs(fract(a)-.5f),.5f-abs(fract(c)-.5f))*t,line=ss(.045f+px,.015f,gap)*ss(.35f,.08f,px);
                base=way?V{.030f,.085f,.066f}:((int(floorf(a))+int(floorf(c)))&1)?V{.30f,.28f,.215f}:V{.040f,.046f,.044f};
                if(way&&abs(side-2.2f)<.24f)base=V{.30f,.28f,.215f};
                base=base*(.78f+.40f*rnd(k)+.30f*fine);
                const float worn=ss(.05f,.5f,wear);base=mix(base,V{.060f,.064f,.046f},.55f*worn+.25f*ss(9,12,side));
                base=base*(1-.65f*line);gloss=mix(.55f,.32f,worn);power=mix(120.f,30.f,worn);
                n=norm(n+V{field.n(q.x*.9f,q.z*.9f)-.5f,0,field.n(q.x*.9f+9,q.z*.9f)-.5f}*.035f);
                if(abs(side-5.45f)<.25f){base=V{.52f,.36f,.15f}*(.8f+.4f*fine);metal=.85f;gloss=.5f;power=60;}
                break;
            }
            bool wall=abs(flat.y)<.5f;
            float a=abs(flat.x)>abs(flat.z)?q.z:q.x,y=q.y;
            float course=5.4f,row=floorf(y/course),shift=.5f*(int(row)&1);
            float block=floorf(a/12.5f+shift);
            uint32_t k=hash32(uint32_t(int(row))*977u+uint32_t(int(block))*131u+uint32_t(int(id))*7u);
            float fy=fract(y/course),fx=fract(a/12.5f+shift);
            float px=foot(dist);                    // rough footprint of a pixel
            float joint=wall?max(ss(.05f+px*.2f,0,min(fy,1-fy)),ss(.022f+px*.1f,0,min(fx,1-fx)))*ss(2.4f,.5f,px):0;
            // What one sees of it from nearer: stone.h.
            const bool ice=m==STONE&&(id==790||id==791),open_=m==STONE&&!g.under;Stone::Face cut;
            if(open_){cut=Stone{ice?Stone::ICE:Stone::BLOCK,px,wall&&!ice?min(min(fy,1-fy)*course,min(fx,1-fx)*12.5f):1e3f,k}.face(q,norm(I.dir(flat)));joint=mix(joint,cut.joint,ss(.20f,.05f,px));}
            const Four wear=fbm3(q*.9f,q*V{.05f,.022f,.05f}+V{3,1,7},V{q.x*.42f,q.y*.017f,q.z*.42f},V{q.x*.31f+9,q.y*.013f,q.z*.31f});
            float grain=wear.at[0],broad=wear.at[1],run=wear.at[2];
            base=V{.235f,.232f,.215f}*(1+.34f*(rnd(k)-.5f)+.45f*grain+.5f*broad);
            base=mix(base,V{.050f,.060f,.058f},clamp(ss(-.08f,.42f,run)*(wall?.80f:.35f)));
            // Copper wash bleeds down from the bronze, algae climbs from the sea.
            base=mix(base,V{.075f,.140f,.120f},.55f*ss(.12f,.5f,wear.at[3])*(wall?1.f:0.f));
            if(m==STONE)base=mix(base,V{.028f,.042f,.030f},ss(-342,-372,q.y+18*broad)*.9f);
            // Porch and terrace are dressed stone; the ribs and ledges that draw the tower are paler still, in long blocks.
            if(m==STONE&&id>=240&&id<=248)base*=id==248?1.5f:2.3f;
            if(m==STONE&&id>=240&&id<248)joint*=.4f;
            if(m==STONE&&(id==790||id==791)){                          // ice: blue at the broken edge, snow on top
                const float snow=id==790?ss(1.6f,4.2f,q.y+1.2f*broad)*ss(.30f,.72f,n.y+.15f*grain):ss(.12f,.62f,n.y+.35f*broad+.25f*grain),deep_=.5f+.5f*fbm3(q*.035f,3);
                base=id==790?mix(V{.13f,.27f,.32f},V{.74f,.79f,.82f},snow)*(.92f+.25f*grain):mix(mix(V{.24f,.47f,.55f},V{.58f,.70f,.75f},ss(.25f,.75f,deep_+.35f*run)),V{.86f,.90f,.93f},snow)*(.92f+.16f*grain);
                if(id==791){base=mix(base,V{.05f,.13f,.15f},.7f*ss(14,2,q.y+5*broad));gloss=.30f*(1-snow);power=40;n=bump(n,q,.55f,.22f*(1-.6f*snow));}
            }
            else base*=1-.55f*joint;
            if(m==STONE&&!g.under&&q.y<SEA+PILE+30&&wall){
                // White water runs up the wall between swells, and comes down again in threads.
                const float high=q.y-SEA-PILE,beat=field.n(a*.055f+id%5,g.seconds*.62f),lace=field.n(a*.20f,y*.24f+g.seconds*2.3f)+.6f*field.n(a*.55f,y*.6f+g.seconds*4.1f);
                const float run=3+10*max(0.f,beat+.2f)+3*lace,far=ss(250,900,dist),threads=field.n(a*1.6f+.8f*lace,y*.09f+g.seconds)+.8f*field.n(a*4.3f,y*.20f+g.seconds*2.1f);
                const float wash=ss(run+3,run-5,high)*mix(ss(.05f,.75f,threads+.45f*lace+.7f*ss(5,0,high)),.45f,far);
                base=mix(base*(1-.35f*ss(26,4,high)),V{.62f,.72f,.76f},.6f*wash);
            }
            n=bump(n,q,.85f,.10f);
            gloss=(.035f+.11f*ss(.05f,.4f,run))*g.wet;power=26;
            if(open_){base*=cut.ink;n=norm(n+I.out(cut.tilt));}
            if(open_&&!ice&&(dist<300||px<.16f)){     // close by one sees its grain, and the water that stands on it
                const float near_=max(ss(300,70,dist),ss(.16f,.0375f,px)),fine=fbm3(q*3.7f,4),pit=ss(.20f,.42f,fbm3(q*5.1f+V{7,3,1},3)),pool=ss(-.02f,.22f,fbm3(V{q.x*.20f,q.y*.05f,q.z*.20f},3)+.25f*fine)*ss(.75f,.97f,up);
                base*=mix(1.f,(1+.70f*fine)*(1-.30f*pit),near_);base*=1-.45f*pool*near_;
                n=norm(mix(bump(n,q,3.1f,.13f*near_),n,pool));gloss=mix(gloss,mix(.13f,.30f,pool),near_);power=mix(26.f,mix(40.f,420.f,pool),near_);
            }
            if(m==CONCRETE){base=V{.05f,.062f,.06f}*(1+.5f*broad);gloss=.02f;emit=flood(p,flat);
                if(id!=781)aged(q,flat,id,dist,ss(620,110,dist),base,emit,n);
            }
            if(m==CONCRETE&&id==781){base=V{.040f,.078f,.026f}*(1+.7f*broad);emit=V{.026f,.085f,.020f}*(g.city*.42f*(.35f+.65f*abs(n.z))*(.55f+.45f*broad*2));}   // weed, olive where the light of the streets comes through it
            break;}
        case BRONZE:case DOOR:{
            float age=fbm3(q*.14f+V{5,2,8},4),fine=fbm3(q*1.3f,3);
            float drip=fbm3(V{q.x*.6f,q.y*.05f,q.z*.6f},3);
            float green=clamp(ss(-.10f,.40f,age+.6f*drip+.22f*fine)*(.80f+.35f*up));
            base=mix(V{.235f,.135f,.062f},V{.070f,.165f,.140f},green*.86f);
            base*=.80f+.5f*fine;metal=mix(.86f,.22f,green);
            if(id==77){base=V{.036f,.205f,.150f}*(.8f+.6f*fine);metal=.15f;}
            if(id==905&&g.under)emit=V{.30f,.20f,.075f}*(.25f+.75f*sq(clamp(.5f+.5f*n.z)));       // the three fish, in the light of the lamps beside them
            if((id==910||id==911)&&g.under)emit=V{.060f,.205f,.190f}*((id==910?1.25f:.45f)*(.25f+.75f*sq(clamp(.5f+.6f*n.y))));   // the rails take the light from above
            if(id>900&&id<910){
                // The bathysphere is dark from years in deep water, and the last
                // light from the surface runs round its edge.
                base*=.30f;metal*=.6f;
                if(g.under)emit=V{.075f,.270f,.265f}*(powf(1-min(1.f,abs(dot(n,d))),1.9f)*(.22f+.78f*sq(clamp(.5f+.6f*n.y))));
            }
            if(id>110&&id<118)base=mix(base,V{.17f,.34f,.31f}*(1+.5f*fine),.72f);   // the pale panels of the base
            power=mix(38.f,9.f,green);gloss=.4f;
            if(id==901){
                const float see=foot(dist);float bare;const V look=I.out(Shell::out(q,see));if(dot(look,d)<.15f)n=look;
                base=Shell::colour(q,see,bare)*.80f;metal=.15f+.75f*bare;power=mix(14.f,44.f,bare);gloss=.35f;
                break;
            }
            n=bump(n,q,.55f,.09f);
            {const auto cut=Stone{Stone::CRUST,foot(dist)}.face(q,norm(I.dir(flat)));base*=cut.ink;emit*=cut.ink;metal*=clamp(cut.ink);n=norm(n+I.out(cut.tilt));}
            if(m==DOOR){base=mix(base,V{.055f,.075f,.080f},.6f);metal*=.7f;}
            break;}
        case BRASS:
            base=V{.46f,.27f,.10f}*(.86f+.35f*fbm3(q*1.7f,3));metal=.92f;power=60;gloss=.5f;
            // The entrance, in the light of its own lamps: chromium, and copper kept clean of green.
            if(id==796){base=V{.72f,.75f,.77f};metal=1;power=160;gloss=1;emit=V{.185f,.170f,.140f}*(.10f+.90f*powf(clamp(.20f+.62f*n.z+.50f*n.y),2.4f));}
            if(id==798){                                           // gilt bronze: rubbed bright where it stands out, brown behind, green where the salt runs down
                const float fine=fbm3(q*4.2f,4),run=fbm3(V{q.x*1.1f,q.y*.07f,q.z*1.1f},4),old=fbm3(q*.5f,3);
                base=mix(V{.60f,.40f,.13f}*(.8f+.4f*fbm3(q*.9f,3)),V{.17f,.105f,.045f},.75f*ss(-.12f,.30f,old+.35f*fine))*(1+.35f*fine);const float green=.7f*ss(.10f,.42f,run+.3f*old);
                base=mix(base,V{.09f,.17f,.13f},green);metal=.8f-.5f*green;power=mix(46.f,14.f,green);gloss=mix(.8f,.35f,green);n=bump(n,q,1.6f,.05f);emit=base*V{.30f,.26f,.22f}*(.12f+.88f*powf(clamp(.10f+.75f*n.z+.35f*n.y),2.f));}   // gilt, with the big lamps on it
            if(id==797){base=V{.62f,.27f,.13f}*(.8f+.4f*fbm3(q*.7f,3));metal=.85f;power=50;gloss=.7f;emit=V{.20f,.075f,.028f}*(.3f+.7f*sq(clamp(.5f+.5f*n.z)));}
            if(id==77){base=V{.60f,.185f,.060f}*(.75f+.7f*fbm3(q*.16f,3));metal=.22f;power=18;}
            if(!id&&g.under){                                      // years under water: sheets with a seam and rivets, brown where nobody polishes, green where it runs
                const float a=abs(flat.x)>abs(flat.z)?q.z:q.x,px=foot(dist),fy=fract(q.y/11)*11,seam=min(fy,11-fy),old=fbm3(q*.13f+V{2,6,1},4),run=fbm3(V{q.x*.8f,q.y*.05f,q.z*.8f},3),fine=fbm3(q*2.3f,3);
                const float green=clamp(ss(.02f,.42f,old+.7f*run+.3f*ss(2.6f,.2f,seam))),stud=ss(.30f,.18f,len(P{(fract(a/2.2f)-.5f)*2.2f,seam-.75f}))*ss(.5f,.1f,px);
                base=mix(base*mix(V{1,1,1},V{.42f,.36f,.34f},ss(-.15f,.35f,old+.4f*fine)),V{.070f,.155f,.125f}*(.8f+.5f*fine),.85f*green);
                base=base*(1-.70f*ss(.16f+px,.05f,seam))*(1+.6f*stud);metal=mix(.85f,.15f,green);gloss=mix(.45f,.10f,green);power=mix(38.f,10.f,green);n=bump(n,q,.7f,.05f);
                const auto cut=Stone{Stone::CRUST,px}.face(q,norm(I.dir(flat)));base*=cut.ink;metal*=clamp(cut.ink);n=norm(n+I.out(cut.tilt));
            }
            break;
        case IRON:case CAGE:
            if(id>=Jack::Rig::WORN&&id<=Jack::Rig::WORN+Jack::Rig::BOOTS){const auto k=Jack::Rig::dress(uv,foot(dist));base=k.ink;gloss=k.shine;power=40;break;}
            base=V{.030f,.036f,.042f}*(1+.6f*fbm3(q*.8f,3));
            base=mix(base,V{.095f,.038f,.018f},ss(.18f,.5f,fbm3(q*.35f+V{1,9,4},3))*.65f);
            metal=.35f;power=34;gloss=.20f;
            {const auto cut=Stone{Stone::CRUST,foot(dist)}.face(q,norm(I.dir(flat)));base*=cut.ink;n=norm(n+I.out(cut.tilt));}
            break;
        case HULLRED:
            base=mix(V{.30f,.030f,.022f},V{.085f,.040f,.022f},ss(-.05f,.35f,fbm3(q*.13f,4)));
            base=mix(base,V{.26f,.27f,.25f},.5f*ss(.30f,.5f,fbm3(q*.4f+V{7,0,0},3)));
            gloss=.12f;power=40;n=bump(n,q,.4f,.07f);
            break;
        case BASALT:{
            if(!id&&g.under){                                      // the front of the Welcome Center: dressed blocks, stained, with weed in the joints and barnacles
                const V top=Entrance::top(),side=Entrance::side(),ahead=Entrance::ahead();const float px=foot(dist);
                const float a=abs(dot(flat,side))>.7f?dot(q,ahead):dot(q,side),y=abs(dot(flat,top))>.7f?dot(q,abs(dot(flat,side))>.7f?top:ahead):dot(q,top);
                const float row=floorf(y/6.2f),along=a/11.f+.5f*(int(row)&1),fx=fract(along),fy=fract(y/6.2f);const uint32_t k=hash32(uint32_t(int(row))*977u+uint32_t(int(floorf(along)))*131u);
                const float gap=min(min(fx,1-fx)*11,min(fy,1-fy)*6.2f),broad=fbm3(q*.07f,4),run=fbm3(V{a*.55f,y*.035f,3.f},4),grain=fbm3(q*1.9f,4),spot=fbm3(q*.8f+V{4,1,9},3);
                const float joint=ss(.20f+px,.06f,gap)*ss(3.f,.4f,px),weed=clamp(ss(.05f,.45f,broad+.5f*run+.5f*ss(1.3f,.1f,gap)));
                base=V{.086f,.090f,.082f}*(.80f+.45f*rnd(k)+.55f*grain+.35f*broad);
                base=mix(base,V{.030f,.036f,.032f},.75f*ss(.02f,.40f,run));
                base=mix(base,V{.046f,.080f,.040f}*(1+.8f*grain),.75f*weed);
                const P c={a*3.1f+2.8f*spot,y*3.1f+2.8f*broad};const uint32_t one=hash32(uint32_t(int(floorf(c.x)))*7919u+uint32_t(int(floorf(c.y)))*104729u);
                const float r=len(P{fract(c.x)-.35f-.3f*rnd(one),fract(c.y)-.35f-.3f*rnd(one+1)}),shell=ss(.34f,.16f,r)*(1-.45f*ss(.10f,.04f,r))*ss(.12f,.34f,spot+.5f*broad+.45f*rnd(one+2)-.22f)*ss(.6f,.1f,px);      // barnacles, each with its mouth
                base=mix(base,V{.15f,.145f,.12f},.60f*shell);base=base*(1-.72f*joint);
                n=bump(n,q,.95f,.16f);n=norm(n+(gap==min(fx,1-fx)*11?side*(fx<.5f?-1.f:1.f):top*(fy<.5f?-1.f:1.f))*(.30f*ss(.7f,.15f,gap)));gloss=.10f*g.wet;power=22;
                const auto cut=Stone{Stone::ROCK,px}.face(q,flat);base*=cut.ink;n=norm(n+cut.tilt);
                break;}
            const Four rock=fbm3(V{q.x*.05f+id%97,q.y*.30f,q.z*.05f},q*.8f,q*.35f,q);float layer=rock.at[0],fine=rock.at[1];
            base=V{.034f,.038f,.042f}*(1.05f+.9f*fine+.55f*(rnd(id)-.5f));
            base*=1-.55f*ss(.20f,.34f,layer);
            base=mix(base,V{.105f,.115f,.110f},up*up*.75f*ss(-.2f,.4f,fine+.2f));
            base=mix(base,V{.018f,.030f,.016f},.7f*ss(SEA+PILE+16,SEA+PILE+2,q.y));
            if(g.under){
                // Silt and growth soften the columns into one weathered mass.
                V broad=norm(V{q.x,60,q.z-10});n=norm(mix(n,broad,.55f));
                float weed=fbm3(q*.045f,4),fur=rock.at[2];
                base=mix(base*1.6f,V{.050f,.092f,.066f}*(1+.9f*fur),ss(-.25f,.35f,weed+.5f*up));
            }  // silt and growth
            if(!g.under){const auto cut=Stone{Stone::ROCK,foot(dist)}.face(q,norm(I.dir(flat)));base*=cut.ink;n=norm(n+I.out(cut.tilt));}
            if(id==90||id==91)base=(id==90?V{.52f,.13f,.17f}:V{.56f,.46f,.37f})*(1+.6f*fine);   // coral
            gloss=.17f*g.wet;power=30;n=bump(n,q,.55f,.16f);
            break;}
        case WINDOW:{
            uint32_t k=hash32(id*331+7);
            // The hall is lit, and its light climbs the slots. The watch room
            // under the crown keeps a lamp of its own.
            const float glow=id>=2000?.62f:.50f*expf(-max(0.f,q.y-World::FOOT)/44)*(.75f+.5f*rnd(k+1))+.022f;
            if(!g.under)emit=V{1,.50f,.16f}*glow;
            base=V{.010f,.015f,.018f};metal=.0f;gloss=.55f;power=90;
            break;}
        case PORTHOLE:{
            const float l=len(P{q.x,q.y-.5f});
            emit=V{1,.62f,.26f}*(id?3.4f:2.6f)*(.35f+.65f*max(g.city,g.gate));
            float shade=fbm3(q*.55f+V{0,0,2},2);
            if(id==7){                                              // the cabin of the bathysphere: a lamp in the roof over red plush
                const float seat=ss(-1.6f,-3.2f,q.y+.5f*fbm3(V{q.x*.9f,2,5},2)),button=ss(.42f,.18f,len(P{fract(q.x*.42f)-.5f,fract(q.y*.42f)-.5f}));
                emit=mix(V{1,.50f,.17f}*(1.25f*expf(-(sq(q.x)+sq(q.y-5))/34)+.26f),V{.42f,.050f,.024f}*(.62f+.35f*button),seat)*ss(10,8.4f,l);
            }
            if(id==8)emit=V{.72f,1,.94f}*3.2f;                      // its searchlight
            if(id==1&&World::imported()&&!g.under){                 // the lamps of the lighthouse: opal glass in bronze, brightest where the tube in it is, and dark at the edge
                const bool stands=fabsf(q.x-64)<13&&fabsf(q.z)<17&&q.y<-328;const float y=stands?q.y+333.6f:0,tube=expf(-sq(y*.27f)),core=powf(clamp(abs(dot(n,d))),1.5f),px=foot(dist);
                const float bar=stands?ss(.16f+px,.07f,abs(fract(q.y/2.05f)-.5f)*2.05f):0,foot=stands?ss(-336.2f,-336.5f,q.y):0,metal_=max(foot,bar);
                emit=mix(V{1,.44f,.12f}*.42f,V{1,.70f,.34f}*2.1f,core*(.22f+.78f*tube))*((.86f+.3f*shade)*(1-metal_)*(.35f+.65f*max(g.city,g.gate)));
                base=mix(V{.10f,.08f,.05f},V{.16f,.105f,.045f}*(.7f+.8f*shade),metal_);metal=.7f*metal_;gloss=.5f;power=60;break;
            }
            if(id==9)emit=V{1,.42f,.13f}*.34f;
            if(id!=7)emit*=.72f+.5f*shade;
            base=V{.02f,.02f,.02f};gloss=.7f;power=120;
            break;}
        case PILOT:{
            bool buoy=id==0&&g.gate<=0&&!g.under;
            float blink=ss(.32f,.015f,abs(sinf(g.seconds*1.81f-.1f)));
            if(buoy)emit=V{1,.05f,.02f}*(.10f+6.5f*blink);
            else emit=(id<3?V{1,.52f,.14f}:V{1,.10f,.05f})*(4.2f*ss(.12f*(id%3),.12f*(id%3)+.2f,g.gate));
            base=V{.05f,.01f,.01f};gloss=.4f;power=60;
            break;}
        case FLAME:return flameColor(1)*(9*g.lamp+1);
        case LENS:return glassPanel(norm(q),I.dir(d),foot(dist));
        case TUNNEL:
            base=V{.17f,.16f,.135f}*(1+.5f*fbm3(q*.4f,3));gloss=.12f;power=20;
            if(g.under)emit=V{1,.54f,.19f}*(g.gate*g.berth*.55f*(.7f+.6f*fbm3(q*.3f,2)));
            break;
        case DECO_WALL:case FACADE_GLASS:case CITY:{
            // Rows of rooms round a pipe. About a third are lit, warmer toward
            // the heart; too far to resolve, they settle to their average.
            uint32_t k=hash32(id);
            P grid=roomGrid(id,stepped?g.floorPitch:0);float cw=grid.x,ch=grid.y,near=heart(p);
            float U=uv.x/cw,W=uv.y/ch;int i=int(floorf(U)),j=int(floorf(W));
            float fx=fract(U),fy=fract(W),edge=clamp(dist/2600);
            float glass=m==FACADE_GLASS?1.f:ss(.16f,.27f+edge,fx)*ss(.88f,.77f-edge*.4f,fx)*ss(.16f,.26f+edge,fy)*ss(.94f,.84f-edge*.4f,fy);
            if(stepped&&m==CITY){
                float blur=min(.15f,.014f+dist/12000);
                glass=ss(.31f+blur,.31f-blur,abs(fx-.5f)*2)*ss(.34f+blur,.34f-blur,abs(fy-.5f)*2);
            }
            uint32_t w=hash32(id*97+i*7919+j*104729);
            const float high=ss(330,600,p.y);        // the tall houses keep their lights on all the way up
            float quarter=.5f+.5f*field.n(i*.31f+id%64,j*.23f),share=(.10f+.54f*quarter)*(.56f+.66f*near+.55f*high);
            float on=rnd(w)<share?.30f+1.35f*sq(rnd(w+5)):0.f;
            if(j%8==(stepped?3:5)){on=0;glass=0;}               // string courses
            V hue=mix(V{.06f,.95f,.50f},V{.40f,1,.70f},rnd(w+1));
            if(rnd(k+4)<.22f)hue=mix(hue,V{.25f,.85f,1},.6f);
            if(rnd(w+2)<.07f+.53f*powf(near,3))hue=mix(V{1,.72f,.32f},V{1,.50f,.17f},rnd(w+6));
            if(rnd(k+8)<.07f&&rnd(w+7)<.6f)hue=V{.62f,.95f,1};            // some houses burn white
            // Amber rooms in the upper theater district, stable across camera cuts.
            if(g.waterDepth>0 && stepped && p.z<-140 && p.z>-740 && p.x>-740 && p.x<110 &&
               rnd(w+11)<.65f*ss(320,440,p.y)){
                hue=mix(V{1,.55f,.16f},V{1,.85f,.42f},rnd(w+12));
                on*=2.2f;
            }
            float flick=rnd(w+3)<.02f?(.6f+.4f*sinf(g.seconds*9+rnd(w+4)*40)):1,far=ss(2000,3800,dist);
            V wall=flood(p,flat);base=V{.046f,.060f,.056f}*(1+.6f*fbm3(q*.05f,3))*(j%8==(stepped?3:5)?1.5f:1.f);
            // Close by a window has a frame and a room behind it: a lamp somewhere, curtains, and what stands before the light.
            const float close=m==CITY?ss(430,120,dist):0.f;
            if(close>0){
                aged(q,flat,id,dist,close*(1-glass),base,wall,n);
                const P o=stepped?P{.345f,.33f}:P{.16f,.16f},room=stepped?P{.31f,.34f}:P{.72f,.78f};const float x=(fx-o.x)/room.x,y=(fy-o.y)/room.y,rim=min(min(x,1-x)*cw*room.x,min(y,1-y)*ch*room.y),px=foot(dist);
                const float frame=max(ss(.20f+px,.10f,rim),max(ss(.10f+px,.04f,abs(x-.5f)*cw*room.x),ss(.09f+px,.03f,abs(y-.60f)*ch*room.y)));
                const V t=norm(cross(V{0,1,0},n));const float c=.55f/max(.3f,abs(dot(n,d))),xx=x+dot(t,d)*c,yy=y+d.y*c;
                const float lamp=.42f+1.25f*expf(-(sq(xx-.2f-.6f*rnd(w+21))+sq(yy-.35f-.3f*rnd(w+22)))*7),fold=.5f+.5f*sinf(x*46+5*rnd(w+23)),drawn=.16f+.22f*rnd(w+24),cloth=max(ss(drawn+.03f,drawn,x),ss(1-drawn-.03f,1-drawn,x));
                const float shelf=rnd(w+25)<.6f?ss(.02f,-.02f,yy-.16f-.20f*rnd(hash32(w+int(floorf(xx*5))))):0.f;
                on*=mix(1.f,lamp*(1-cloth*(.35f+.35f*fold))*(1-.85f*shelf)*(1-.93f*frame),close);
            }
            emit=hue*(mix(on*glass*flick,share*.27f,far)*(1.75f+1.7f*near+2.6f*high)*g.city)+wall;
            // Bring close panes down from skyline exposure to reveal the transom.
            if(m==FACADE_GLASS)emit*=mix(.16f,1.f,ss(30,110,dist/I.mesh->facadeScale));
            base*=1-.6f*glass;gloss=mix(.08f,.40f,close)*glass;power=40;
            break;}
        case BEACON:{
            // The mouths of the pipes, and the lantern over the bell.
            float near=heart(p),mine=id==1?1.5f:.35f+.9f*rnd(hash32(id)+3);
            V hue=mix(V{.16f,1,.56f},V{1,.70f,.32f},id==1?1.f:clamp(1.4f*powf(near,4)));
            emit=hue*(mine*g.city*(1+.8f*g.song));break;}
        case ARCH:{
            // The way in: see entrance.h. The green light of the chamber and the ring of
            // lamps are thrown on the stone round them, and forward along the steel.
            const V to=q-Entrance::RIM;const float far=sqrtf(dot(to,to)),open=g.arch[4],wear=fbm3(q*.35f,3);
            const V thrown=V{.62f,.80f,.34f}*(open*.55f*expf(-far/46))+V{.05f,.30f,.21f}*(open*.42f*expf(-far/150));
            // Green enamel and luminous faces share the pulse and blackout of each arch.
            const V inscription{.28f,1.f,.59f};
            if(g.arrival&&id==3){
                // The last brass letters lose power as the port approaches.
                float x=dot(to,Entrance::side()),y=dot(to,Entrance::top());
                float spark=bell((g.story-57.46f)*11)*bell((x-34)/7)*bell((y-54)/8);
                base={.12f,.16f,.13f};
                emit=inscription*(.05f+2.1f*g.arch[3]*g.inscription[3])+V{.35f,.80f,1}*(12*spark);
            }
            else if(id<4){base=V{.20f,.19f,.15f};emit=inscription*(2.7f*g.arch[id]*g.inscription[id])+V{.020f,.030f,.026f};}
            else if(id<14){
                float patina=ss(.35f,.72f,wear);
                base=mix(V{.21f,.24f,.22f},V{.035f,.12f,.10f},patina);
                metal=.8f-.45f*patina;gloss=.72f-.35f*patina;power=mix(64.f,18.f,patina);
                float spill=g.arch[id-10]*g.inscription[id-10];
                emit=inscription*(.16f*spill*(.4f+.6f*abs(dot(n,d))))+thrown*.35f;}
            else if(id==14){base=V{.022f,.026f,.026f};gloss=.25f;emit=thrown*.18f;}
            else if(id==Entrance::DOOR){
                float x=abs(dot(to,Entrance::side())),y=dot(to,Entrance::top());
                float flute=.72f+.28f*sq(cosf(x*3.2f));
                float glow=bell((x-5)/6)*bell((y+36)/15);
                emit=V{.86f,1.f,.55f}*(open*flute*(1.3f+7.f*glow)*(.85f+.35f*wear));
            }
            else if(id==Entrance::TRIM){
                base=V{.42f,.24f,.07f};metal=.86f;gloss=.8f;power=55;
                float patina=ss(.43f,.78f,wear);
                base=mix(base,V{.055f,.16f,.13f},patina);
                metal-=.5f*patina;gloss-=.36f*patina;power-=36*patina;
                float glint=powf(1-clamp(abs(dot(n,d))),3.f);
                emit=mix(V{1.f,.65f,.21f},V{.11f,.35f,.24f},patina)
                     *(open*(.16f+.50f*abs(n.x)+.22f*wear+1.7f*glint));
            }
            else if(id==Entrance::SEAL_LIGHT)emit=V{.72f,1.f,.95f}*(open*3.f);
            else if(id==15){base=V{.16f,.175f,.165f}*(1+.7f*wear);emit=thrown*((.07f+.42f*abs(n.z))*(1+.8f*wear));gloss=.12f;
                {
                    // The rim is pale stone under the ring of lamps, and the gate about it catches what is left.
                    const float in=dot(to,Entrance::ahead()),r=sqrtf(max(0.f,far*far-in*in)),rim=ss(-10,-3,in)*ss(Entrance::HOLE+17,Entrance::HOLE+13.5f,r);
                    emit+=V{.50f,.80f,.86f}*(open*(.62f+.9f*wear)*(rim*(.30f+1.15f*abs(dot(n,Entrance::ahead())))+1.0f*(1-rim)*expf(-far/60)*(.25f+.75f*abs(dot(n,Entrance::ahead())))));}}
            else if(id==16){base=V{.34f,.36f,.32f};metal=.4f;gloss=.5f;emit=V{.03f,.05f,.055f}*open;}
            else if(id==23){base=V{.34f,.25f,.11f};metal=.8f;gloss=.7f;power=30;emit=V{.30f,.21f,.075f}*(open*(.30f+.45f*clamp(n.z)+.25f*wear));}
            else if(id==20){
                // Dressed stone; the wide walls are drawn into tall narrow flutes, as all Rapture's fronts are.
                const float across=dot(to,Entrance::side()),flute=abs(n.y)<.3f?ss(.18f,.46f,abs(fract(across/8.6f)-.5f)):0;
                const float row=q.y/9.2f,joint=ss(.07f,.02f,min(fract(row),1-fract(row)));base=V{.105f,.120f,.112f}*((1+.55f*wear)*(1-.45f*joint)*(.55f+.45f*flute));
                emit=thrown*(.10f+.42f*clamp(dot(n,to*(-1/(far+1e-3f)))+.25f))+V{.010f,.050f,.036f}*(g.city*(.35f+.65f*ss(-900,-1060,q.y))*(.45f+.75f*flute));
                emit*=.45f;}                                          // the fronts beside the gate stand in the dark
            else if(id==21)emit=V{.12f,.52f,.40f}*(.30f*g.city*(.6f+.4f*wear));
            else if(id==22){base=V{.30f,.22f,.10f};metal=.8f;gloss=.8f;power=40;emit=thrown*.5f+V{.10f,.075f,.025f}*g.city;}
            else if(id==25){                                      // the windows of the lounge and of the waiting room
                const float across=dot(to,Entrance::side()),bar=max(ss(.10f,.04f,min(fract(across/5.5f),1-fract(across/5.5f))),ss(.06f,.02f,min(fract(q.y/12.f),1-fract(q.y/12.f))));
                emit=V{1,.66f,.30f}*((.95f+.4f*wear)*(1-.85f*bar)*g.city);base=V{.05f,.05f,.04f};}
            else if(id<29&&id>25){                                // the lifts in the Atrium behind glass, each on its own round, with a wait at either end
                const float turn=fract(g.seconds/(11.f+3*(id-26))+.37f*(id-26)),run=ss(.06f,.46f,turn)*ss(.96f,.56f,turn),at=Entrance::RIM.y+mix(-62.f,278.f,run),floor=ss(.10f,.04f,min(fract(q.y/13.f),1-fract(q.y/13.f)));
                emit=(V{.06f,.40f,.28f}*(.55f*(1-.8f*floor))+V{1,.80f,.46f}*(2.2f*ss(6.5f,5.2f,abs(q.y-at))+.35f*expf(-sq((q.y-at)/22))))*g.city;base=V{.02f,.04f,.04f};}
            else if(id==30){
                // The end of the hall: the vault of green glass in its ribs, and under it the dim wall.
                const P u={dot(to,Entrance::side()),dot(to,Entrance::top())+12};const float r=len(u),a=atan2f(u.x,u.y);
                const float vault=ss(-1,3,u.y)*ss(56,54,r)*ss(19,21,r),rib=max(ss(.10f,.05f,min(fract(a/.392f),1-fract(a/.392f))),ss(.13f,.06f,min(fract(r/7.2f),1-fract(r/7.2f))));
                V lit=mix(V{.030f,.22f,.150f},V{.012f,.075f,.055f},ss(4,-46,u.y))*(1+.6f*wear);
                lit=mix(lit,mix(V{.12f,1.02f,.60f},V{.95f,1.05f,.28f},ss(.15f,.5f,wear+.25f*sinf(a*3)))*(1-.88f*rib),vault);
                if(u.y<-34)lit=V{.30f,.030f,.020f}*(1+.5f*wear);          // the red carpet
                emit=lit*(open*(1-.4f*ss(.4f,1,abs(n.x))));base=V{.03f,.06f,.05f};}
            else if(g.dockArt && id<34){
                const P xy={dot(to,Entrance::side())-(int(id)-32)*Entrance::AD_OFFSET,
                            dot(to,Entrance::top())+(id==32?29.f:16.f)};
                if(id==32 && g.print){
                    float incidence=max(.1f,abs(dot(d,n)));
                    V ink=g.print->sample(.5f+xy.x/22,.5f-xy.y/(22.f*4/3),
                                          dist*g.pixelAngle*768/(22*incidence));
                    float wash=bell((xy.y+12)/6)*bell(xy.x/9);
                    emit=ink*V{1.28f,1.f,.81f}*(open*(1.05f+wash)*(.93f+.17f*wear));
                    metal=.12f;gloss=.43f;power=54;
                }else emit=lockPrint(xy,id==32,wear)*(id==32?V{1.5f,.75f,.34f}:V{.78f,.77f,.68f})*open;
            }
            else if(id<34){                                      // a poster: a sun, a sea and a strip where words would be
                const P u={dot(to,Entrance::side())-(int(id)-32)*30.f,dot(to,Entrance::top())+(id==32?29.f:16.f)};const float sun=ss(4.6f,3.8f,len(u-P{0,4})),ray=ss(0,.35f,sinf(atan2f(u.x,u.y-4)*12))*ss(9,5,len(u-P{0,4}));
                if(id!=32){emit=V{.62f,.050f,.030f}*(open*(.55f+.45f*abs(sinf(u.x*.9f)))*(.7f+.6f*ss(-20,16,u.y)));break;}       // a red hanging
                V ink=mix(V{.10f,.86f,.44f},V{.72f,1,.40f},max(sun,.6f*ray));if(u.y<-4)ink=V{.05f,.36f,.27f}*(1+.5f*sinf(u.y*2.2f+sinf(u.x*.6f)));if(abs(u.y+9.5f)<1.3f)ink=V{.75f,.95f,.55f};
                emit=ink*(1.15f*open);}
            else if(id==35)emit=V{.92f,.71f,.36f}*(open*.95f);
            else if(id<40)emit=V{.86f,1,.34f}*(2.6f*open);
            else if(id==40)emit=V{.93f,1,.56f}*(4.6f*open);         // pale yellow with a breath of green
            else emit=V{1,.70f,.32f}*(1.1f+1.6f*open);
            if(g.arrival>0){
                if(id==16||id==20||id==22)emit+=V{.043f,.105f,.082f}*g.arrival;
                if(id==13){
                    // Only the recessed seals share the green dock light. The
                    // outer lettering hoop has the same material ID.
                    float depth=dot(to,Entrance::ahead());
                    if(depth<0)emit+=V{.51f,1.f,.69f}*(g.arrival*open*3.8f*expf(depth/14));
                }
                if(id==16)emit*=1-.88f*g.arrival;
                if(id==30)emit*=1-.85f*g.arrival;
                if(id>=31&&id<40)emit*=1+g.arrival*1.7f;
                if(id==40)emit=mix(emit,V{1.f,.81f,.34f}*(open*(4.8f+wear)),g.arrival);
                if(id==15||id==16){
                    float axial=dot(to,Entrance::ahead());
                    float radius=sqrtf(max(0.f,far*far-axial*axial));
                    // Spill from the inner seal across the raised bronze lip.
                    emit+=V{.48f,1.f,.65f}*(g.arrival*open*1.6f*expf(-sq((radius-39)/6)-sq((axial-5)/14)));
                }
                if(id==14||id==3){
                    float dx=dot(to,Entrance::side())-34,dy=dot(to,Entrance::top())-54;
                    emit+=V{.22f,.62f,1}*(g.arrival*1.8f*bell((g.story-57.46f)*11)*bell(dx/9)*bell(dy/11));
                }
            }
            if((id==30 || id==20 || id==16) && g.dockLight>0){
                const float x=dot(to,Entrance::side()),y=dot(to,Entrance::top());
                const float z=dot(to,Entrance::ahead());
                // Reflected light breaks across the tile joints below the coffee panel.
                const float pool=expf(-sq(x/16)-sq((y+46)/15)-sq((z+151)/60));
                const float seam=ss(.01f,.06f,abs(fract((y+z)/7)-.5f));
                emit+=V{.63f,1.f,.81f}*(pool*open*g.dockLight*(.6f+.4f*seam)*(.9f+.3f*wear));
            }
            // Approach relay controls the lamps, never visibility of the mesh.
            emit*=g.stationPower;
            break;}
        case CLEARDOME:emit=V{.05f,.30f,.28f}*g.city;break;         // seen through too many panes to matter
        case GARDEN:{
            // Lit from lamps low among the trees: bright lawns, and crowns with light under them.
            const float low=expf(-max(0.f,p.y-156)/34),leaf=.65f+.7f*fbm3(q*.11f,3);
            base=id==1?V{.05f,.045f,.03f}:V{.05f,.11f,.035f}*(1+.6f*leaf);
            emit=(id==0?V{.42f,1.15f,.50f}*(.45f+.55f*ss(-.3f,.5f,field.n(q.x*.05f,q.z*.05f))):id==1?V{.10f,.16f,.08f}:mix(V{.012f,.085f,.050f},V{.62f,1.20f,.36f},low*clamp(.60f-.55f*flat.y)))*(g.city*(1+.6f*g.song)*leaf*.95f);
            break;}
        case GLASSHOUSE:{
            if(id==4){                                             // the hall of Arcadia: tall windows, cold and bright, warmer at the foot
                const float up_=clamp((p.y-28)/100),shade=.62f+.5f*fbm3(V{p.x*.05f,p.y*.02f,p.z*.05f},3);
                emit=mix(V{.72f,.98f,.62f},V{.12f,.80f,.80f},ss(0,.55f,up_))*(g.city*(1+.7f*g.song)*shade*(1.05f-.45f*up_));base=V{.02f,.03f,.03f};gloss=.4f;power=60;
                const float near_=ss(560,190,dist);
                if(near_>0){                                       // near by there is a garden behind it, and the glass is wet and old
                    const V along=norm(cross(V{0,1,0},n));const float cut=1/max(.25f,abs(dot(n,d)));const P go={dot(along,d)*cut,d.y*cut};
                    const float grey=fbm3(q*.22f,4),fine=fbm3(q*1.4f,3),run=fbm3(V{p.x*.9f,p.y*.045f,p.z*.9f},3);
                    const P bend={1.1f*grey,.8f*fine};
                    const float first=fronds(uv+bend+go*7,17,46,.5f+.6f*max(0.f,grey),41),second=fronds(uv+bend+go*30,24,74,2.2f,97),third=fronds(uv+go*70,38,104,6,173);
                    const float haze=fbm3(V{uv.x*.03f+go.x*3,uv.y*.02f+go.y*2,2.f},3);
                    V in=emit*(.72f+.55f*haze+.35f*ss(.75f,1.f,up_));
                    in=mix(in,in*V{.38f,.50f,.42f},third);in=mix(in,in*V{.20f,.34f,.22f},second);in=mix(in,in*V{.07f,.15f,.07f},first);
                    // Panes a metre high in lead, green at the putty, streaked where the water ran down.
                    const float px=foot(dist),fx=fract(uv.x/5.15f),fy=fract((uv.y-28)/10),rim=min(min(fx,1-fx)*5.15f,min(fy,1-fy)*10),lead=ss(.16f+px,.10f,rim),weed=ss(1.9f,.1f,rim+2.2f*grey);
                    in=in*(1-.94f*lead)*(1-.55f*weed)*(.80f+.45f*run+.22f*fine)*(.86f+.28f*rnd(hash32(uint32_t(int(uv.x/5.15f)*31+int(uv.y/10)*977))));
                    emit=mix(emit,in,near_);if(lead<.5f)n=norm(n+V{fine,.6f*run,grey}*.05f);
                }
                break;}
            // Lit from the floor up, with planting and frames in silhouette.
            bool great=id==2||id==3;float a=great?11.2f:6.f,h=great?14.f:8.f;
            float fx=fract(uv.x/a),fy=fract(uv.y/h),line=clamp(dist/16000);
            float bars=ss(.03f,.09f+line,min(fx,1-fx))*ss(.03f,.09f+line,min(fy,1-fy));
            float deep=powf(abs(dot(n,d)),.8f),low=expf(-max(0.f,p.y-(great?20.f:0.f))/(great?135.f:60.f));
            float leaf=.62f+.60f*fbm3(V{p.x*.030f,p.y*.042f,p.z*.030f}+d*1.4f,3);
            V hue=great?mix(V{1,.52f,.19f},V{1,.76f,.40f},low):rnd(hash32(id))<.35f?V{.20f,.80f,.82f}:V{.16f,.92f,.50f};
            float level=great?1.95f*(1+.85f*g.song):.42f+.4f*heart(p);
            emit=hue*(g.city*level*(.30f+.85f*low)*(.30f+.70f*deep)*leaf*(.16f+.84f*bars));
            base=V{.020f,.030f,.028f};gloss=.5f;power=70;
            break;}
        case TUBE:{
            // The light of the lamps on the deck, lying on the glass behind them.
            const float seg=fract((q.x+q.z)*.040f),low=ss(1,.0f,abs(flat.y));
            emit=(V{.30f,.86f,.66f}*(.16f+.30f*low)+V{1,.74f,.40f}*(.42f*expf(-sq((seg-.5f)/.17f))*low))*(g.city*(id==4758?.03f:1.f));
            base=V{.02f,.04f,.04f};gloss=.35f;power=50;
            break;}
        case NEON:{
            if(id>=Neon::tag&&id<Neon::tag+Neon::count&&Neon::kit()){
                unsigned panel=id-Neon::tag;
                float mask;
                V rgb=Neon::kit()->panels[panel].sample(uv,mask);
                float on=ss(0,.18f,g.neon*2.1f-min(3u,panel)*.53f);
                base=rgb*.36f;metal=.42f;gloss=.58f;power=72;
                emit=(rgb*5.f+V{.24f,.18f,.12f})*(on*mask);
                break;
            }
            // Each letter catches in its turn, stutters, and holds.
            const int word=id/16%4;const float q=(g.neon*2.1f-(word*.53f+(id%16)*.022f+.05f*rnd(hash32(id))))*9;
            const float on=q<=0?0:q<1?(rnd(hash32(id*31+uint32_t(q*7)))<.35f+.55f*q?.9f:.06f):1-.035f*rnd(hash32(id*7+uint32_t(g.seconds*24)));
            // The gas of the four names, then the colours of the tubes round them.
            static const V gas[]={{1,.50f,.09f},{1,.58f,.16f},{1,.24f,.62f},{.10f,1,.56f}},tube[]={{},{.06f,.92f,.50f},{1,.52f,.10f},{1,.10f,.035f},{1,.36f,.05f},{.52f,.40f,1},{1,.84f,.62f},{1,.66f,.22f}};
            const int ink=id/64;const float lone=!ink?3.4f:ink==6?1.75f:2.3f;
            emit=(ink?tube[ink%8]:gas[word])*(lone*on*(.72f+.28f*abs(dot(n,d))));base=V{.05f,.06f,.06f};gloss=.5f;power=70;
            if(I.mesh->facadeScale>0)emit*=.62f*ss(240,175,dist/I.mesh->facadeScale);
            break;}
        case BOARD:{
            // The fronts the tubes stand on: glass lit from inside, or enamel that
            // has only the light of its own tubes. q is measured from the middle.
            const int word=id/16%4,kind=id%16;const float on=ss(0,1,(g.neon*2.1f-word*.53f)*5),wear=.82f+.36f*fbm3(q*.05f,3);
            static const V coat[]={{.10f,.012f,.010f},{.20f,.035f,.07f},{.16f,.025f,.06f},{.010f,.028f,.12f},{.11f,.13f,.14f},{.012f,.045f,.055f},{.16f,.012f,.008f}};
            const float face=.35f+.65f*ss(.3f,.8f,n.z);base=coat[kind%7]*wear;gloss=.35f;power=50;V lit;
            switch(kind){
                case 0:lit=V{1,.12f,.05f}*(.050f+.075f*expf(-sq(q.x/13)));break;
                case 1:lit=V{1,.060f,.21f}*(.42f+.70f*expf(-sq(q.x/88)-sq(q.y/19)));break;
                case 2:{const float r=len(P{q.x,q.y+30});lit=V{1,.065f,.24f}*(.16f+.62f*ss(30,112,r));break;}
                case 3:lit=V{.030f,.12f,.95f}*(.26f+.40f*expf(-sq((q.y+4)/26)));break;
                case 4:lit=V{.62f,.70f,.72f}*(.14f+.16f*ss(60,96,q.y)*ss(22,0,abs(q.x)));break;
                case 5:lit=V{.03f,.55f,.80f}*(.045f+.070f*expf(-sq(q.y/22)));break;
                default:lit=V{1,.040f,.014f}*1.35f;
            }
            emit=lit*(on*face*wear);break;}
        case GAUGE:{
            // Two plates on the rock, white enamel letters under hooded lamps.
            if(id>5){                                               // and the sign of the stop beside the lock, which is never out
                const float on=.16f+.84f*g.berth;
                if(id==8){base=V{.26f,.24f,.19f};emit=V{1,.80f,.46f}*(1.6f*on);}else if(id==6){base=V{.022f,.040f,.046f};emit=V{.040f,.062f,.056f}*on;gloss=.35f;power=50;}else emit=V{1,.74f,.38f}*(3.0f*on);
                break;}
            const float on=g.mark[id%2];
            if(id<2){base=V{.26f,.24f,.19f};emit=V{1,.84f,.54f}*(1.15f*on);}
            else if(id<4){base=V{.020f,.046f,.046f};emit=V{.050f,.082f,.066f}*(on*(.45f+1.0f*uv.y));gloss=.35f;power=50;}
            else emit=V{1,.74f,.38f}*(3.2f*on);
            break;}
        case GLOW:{
            // From 8 on they are the ones landmarks.h names.
            static const V ink[]={{1,.62f,.24f},{1,.58f,.20f},{.70f,1,.96f},{.16f,.44f,.42f},{1,.60f,.22f},{.80f,1,.98f},{1,.10f,.05f},{.26f,.46f,.44f},
                {.74f,1,.86f},{1,.64f,.26f},{1,.17f,.022f},{.95f,1,.56f},{.30f,1,.62f},{1,.12f,.05f},{1,.72f,.36f},{1,.56f,.20f}};
            static const float power_[]={3.0f,4.6f,2.6f,1,1.9f,4.0f,2.0f,.6f, 1.5f,1.7f,5.2f,4.2f,1.7f,1.7f,2.6f,.8f};
            emit=ink[id%16]*power_[id%16];
            if(id==21)emit=V{.18f,.62f,1.f}*3.6f; // blue art dealer lettering
            if(id==10)emit*=.70f+.45f*field.n(p.x*.09f+g.seconds*.7f,p.y*.09f-g.seconds*1.9f);
            if(id<2)emit*=g.city;                            // street lamps and the lantern go on with the rest
            if(id==3)emit*=.72f*(.10f+.75f*sq(clamp(.5f+.5f*n.y))+.35f*powf(1-min(1.f,abs(dot(n,d))),2))*(.35f+.65f*ss(2,42,q.y));   // by its own lamp, from above
            base=V{.03f,.04f,.04f};gloss=.3f;power=50;
            break;}
        case SKIN:
            if(id==2){                                                   // the eye: black, with a rim of gold
                base={.012f,.011f,.010f};gloss=.9f;power=90;emit=V{.50f,.34f,.10f}*(.10f*powf(1-clamp(-dot(n,d)),2.f));break;}
            {
            // Where on its own body this is: along it and round it. The spots and folds of the skin go with it.
            const bool own=uv.x>0;const float thick=uv.x<150?9.f:2.2f;const V k=own&&!id?V{thick*cosf(TAU*uv.y),uv.x,thick*sinf(TAU*uv.y)}:q;
            const float close=ss(150,35,dist);
            if(!id){
                const float old=fbm3(k*.16f,3),pulse=fbm3(V{k.x*.05f,k.y*.05f,k.z*.05f+g.seconds*.7f},2);
                base=mix(V{.23f,.060f,.055f},V{.40f,.17f,.10f},ss(-.1f,.5f,old));
                base=mix(base,V{.60f,.42f,.34f},.55f*ss(.30f,.52f,fbm3(V{k.x*.4f,k.y*.13f,k.z*.4f}+V{9,2,5},3)));             // rubbed pale
                if(close>0){
                    // Sacs of colour in the skin that draw together and open, in waves.
                    const float fine=fbm3(k*2.6f,2),spot=ss(.10f,.34f,fine+.35f*pulse),dots=ss(.18f,.40f,fbm3(k*7.f,2)+.2f*pulse);
                    base=base*(1+close*(.22f-.62f*spot-.40f*dots));
                    n=norm(mix(n,bump(n,V{k.x*1.2f,k.y*3.2f,k.z*1.2f},.8f,.055f),close));n=norm(mix(n,bump(n,k,5.5f,.030f),close));
                }
            }else if(own){                                               // a sucker: soft lip, a ring with teeth, and dark within
                const float r=(uv.x-1)*7,teeth=.5f+.5f*cosf(uv.y*TAU*26);
                base=r<2.6f?V{.50f,.30f,.23f}:r<4.3f?mix(V{.66f,.56f,.42f},V{.34f,.22f,.15f},teeth*ss(3.2f,4.2f,r)*close):mix(V{.30f,.13f,.10f},V{.12f,.045f,.040f},ss(4.6f,6.6f,r));
            }else base=V{.52f,.36f,.27f};
            // The window lights what lies across it, and the water what is over it.
            const V to=g.at-p;const float r2=dot(to,to);const V l=to/sqrtf(r2+1e-4f);
            emit=(base+V{.02f,.02f,.01f})*V{1,.56f,.24f}*(1.9f*(.30f+.70f*max(0.f,dot(n,l)))*expf(-r2/sq(38)));
            const float wet=powf(max(0.f,dot(norm(l-d),n)),70)*2.2f*expf(-r2/sq(60))+powf(max(0.f,dot(norm(V{.2f,.95f,.25f}-d),n)),46)*.34f;
            emit+=V{.42f,.62f,.60f}*(wet*(.35f+.65f*close));
            // Living skin: patches of it pale and darken, and its edges give a cold light of their own.
            emit+=(base*V{1.05f,1.05f,.95f}*(.55f+.55f*n.y*n.y*(n.y>0?1.f:-.5f)+.15f)+V{.030f,.095f,.098f}*powf(1-min(1.f,abs(dot(n,d))),1.6f))*(.55f+.45f*fbm3(V{k.x*.07f,k.y*.07f,k.z*.07f+g.seconds*.8f},3));
            }
            gloss=.55f;power=30;if(uv.x<=0)n=bump(n,q,.7f,.07f);
            break;
        case STATUE:{
            // Brown bronze, green only in the folds, floodlit from below and gold round the feet.
            const float age=fbm3(q*.11f,4),drip=fbm3(V{q.x*.5f,q.y*.04f,q.z*.5f},3),shown=g.city;
            base=id?mix(V{.30f,.20f,.10f},V{.15f,.115f,.06f},ss(0,.5f,age)):mix(V{.15f,.095f,.045f},V{.060f,.066f,.045f},ss(-.15f,.45f,age+.5f*drip));
            const V up_=norm(V{-.45f,-.62f,.64f}),fill=norm(V{.75f,-.25f,.60f}),lamp=World::COLOSSUS_LAMP-p;const float r2=dot(lamp,lamp);
            const float rake=clamp(dot(n,up_)),side=clamp(dot(n,fill)),gold=clamp(dot(n,lamp/sqrtf(r2)));
            emit=base*(V{1,.86f,.56f}*(6.5f*rake*sqrtf(rake)*expf(-max(0.f,p.y-World::PLINTH)/260))+V{.22f,.60f,.56f}*(1.5f*side*side)
                +V{1,.52f,.17f}*((id?8.f:15.f)*gold/(1+r2/2600)))*(shown*(id?1.25f:1-.55f*ss(.1f,-.35f,drip)));
            if(id && g.sculptureLight>0){
                // Cool grazing lamps on either side of the plinth pick out relief.
                base=V{.115f,.16f,.17f}*(1+.2f*age);
                const float left=clamp(dot(n,norm(V{-.87f,-.42f,.32f})));
                const float right=clamp(dot(n,norm(V{.92f,-.32f,.21f})));
                const float focus=ss(32,11,abs(p.x-World::COLOSSUS.x))*ss(41,15,abs(p.y-352));
                // Dark steel: it is black where the lamps do not strike it, and white where they do.
                const float a_=left*left*left,b_=right*right*right,rim=powf(1-clamp(-dot(n,d)),3.f);
                emit=(V{.62f,.86f,.92f}*(1.5f*a_*sqrtf(left))+V{.40f,.62f,.70f}*(1.1f*b_)+V{.05f,.10f,.11f}*(.10f+.5f*rim))*((.35f+.65f*focus)*g.sculptureLight*g.city*ss(245,325,p.y));
            }
            gloss=.3f;power=22;n=bump(n,q,.4f,id?.02f:.08f);
            break;}
        case PLATE:                                             // the skin of the airliner, dull after years
            if(id>=Crash::BARE&&id<Crash::PAINTS){
                const float k=sqrtf(dot(I.x,I.x));const auto w=Crash::patina(id,m,q,norm(I.dir(flat)),foot(dist)*k);
                base=w.ink;gloss=w.gloss;power=w.power;n=norm(n+I.out(w.tilt)/k);
                break;}      // what floats of her, and the passengers' things
            base=V{.30f,.33f,.33f}*(1+.35f*fbm3(q*.10f,3));base*=1-.30f*ss(.03f,0,min(fract(q.y/17),fract(q.x/23)));
            emit=base*V{.10f,.50f,.36f}*(g.city*.34f*(.35f+.65f*clamp(.5f+.5f*n.z)));gloss=g.under?.3f:.45f;power=g.under?30:70;               // in the rain it is wet
            // DF-0301 (flight.h), id = how far gone it is + 4 x its paint. Still bright when it comes down among the lamps of the
            // houses. Green with years at the end.
            if(id%4){
                const V flat=Flight::INK[min(id/4,5u)]*(1+.22f*fbm3(q*.10f,3));
                if(id%4==1){base=flat;
                    // The skin near by: laps and butt joints with their rivets, the sheet a little hollow between the frames, old
                    // dirt drawn out by the wind, and soot and bare metal where it tore.
                    const bool fin=q.y>22;const float px=foot(dist),x=fin?.93f*q.x-.36f*q.y:q.x,y=fin?q.y:atan2f(q.y,abs(q.z))*18.8f,near_=ss(.34f,.10f,px);
                    if(near_>0){
                        const float fx=(abs(fract(x/5.08f)-.5f))*5.08f,fy=(abs(fract(y/9.7f)-.5f))*9.7f,edge=min(2.54f-fx,4.85f-fy);
                        const bool butt=int(floorf(x/5.08f+.5f))%3==0;const float line=(butt||4.85f-fy<2.54f-fx?.62f:.16f)*ss(.09f+px,.02f,edge);
                        const float along=4.85f-fy<2.54f-fx?x:y,stud=ss(.13f,.07f,len(P{(fract(along/.62f)-.5f)*.62f,edge-.34f}))*ss(.10f,.03f,px);
                        const float wind=fbm3(V{q.x*.035f,q.y*.75f,q.z*.75f},4),spot=fbm3(q*.55f,4),tear=ss(17,1,q.x-TORN+7*spot),bare=ss(.10f,.40f,fbm3(V{q.x*.5f,q.y*2.6f,q.z*2.6f},3))*tear;
                        base=base*(1-near_*line)*(1-.40f*near_*ss(-.02f,.34f,wind))*(1-.10f*stud)*(1-.78f*near_*tear);base=mix(base,V{.30f,.32f,.33f},.45f*bare*near_);
                        const float sag=sinf(TAU*x/5.08f)*.045f*near_;n=norm(n+I.out(V{sag,0,0})+V{fbm3(q*.16f,2),fbm3(q*.16f+V{7,0,0},2),0}*(.10f*near_));if(g.under){gloss=.34f;power=44;}
                    }
                    emit=base*V{.85f,1.30f,1.25f}*(g.city*(.10f+.62f*sq(clamp(dot(n,V{.62f,.25f,.74f})))+.35f*clamp(-n.y))+1.5f*ss(230,560,p.y)*(.35f+.65f*abs(n.z)));}
                else{base=mix(flat*.30f,V{.030f,.048f,.028f},.80f*ss(-.2f,.35f,fbm3(q*.06f,4)+.35f*n.y));emit=base*V{.60f,1.15f,1.0f}*(g.city*(.14f+.75f*sq(clamp(dot(n,V{-.45f,.45f,.77f})))));}
            }
            break;
        case FISH:{
            const float px=dist*g.pixelAngle;const auto k=Fauna::look(id,uv,px,q);base=k.ink;gloss=0;power=k.power;
            // Lit from all round, as things in the water are; its mirrors show what is there where they point.
            const V r=d-n*(2*dot(d,n));const float edge=powf(1-clamp(fabsf(dot(n,d))),4);
            emit=k.ink*seen(bathed(p,n)*1.5f+(k.thin>0?bathed(p,n*-1)*(1.3f*k.thin):V{}),.20f);
            emit=emit*(1-k.mirror)+sea(p,r)*V{.92f,.97f,.95f}*(k.mirror+(1-k.mirror)*(k.shine*.30f+.55f*edge));
            if(g.spot.y>0&&k.mirror>.1f){const V to=g.at-p;const float l2=dot(to,to),l=sqrtf(l2),on=-dot(to,g.beam)/l;      // and flash in the lamp of the craft
                emit+=g.spot*((.70f*ss(.950f,.985f,on)+.30f*ss(.35f,.98f,on))*k.mirror*(1.05f*powf(clamp(dot(r,to)/l),26)+.10f*powf(clamp(dot(r,to)/l),3))*g.beamPower*150000/(l2+5200)*expf(-l/420));}
            break;}
        case SEABED:{
            base=V{.050f,.062f,.056f}*(1+fbm3(q*.03f,4));
            // Where it is steep it is the bare black rock of the ridge, in columns.
            const float steep=ss(.88f,.60f,abs(flat.y));
            if(steep>0){const float a=atan2f(q.z-Rapture::CRATER.y,q.x-Rapture::CRATER.x)*30,rib=fbm3(V{a,q.y*.012f,q.x*.01f},4),bed=fbm3(V{q.x*.006f,q.y*.055f,q.z*.006f},3);
                base=mix(base,V{.040f,.044f,.048f}*(1+1.1f*rib+.6f*bed),steep);n=bump(n,V{q.x,q.y*.22f,q.z},.075f,.30f*steep);}
            const auto cut=Stone{steep>.5f?Stone::ROCK:Stone::SAND,foot(dist)}.face(q,flat);base*=cut.ink;n=norm(n+cut.tilt);
            // The young cone has cracks in it, and there is fire in them.
            const P hot=P{q.x,q.z}-Rapture::at(Rapture::HEPHAESTUS);const float far=len(hot);
            if(far<230){
                const float a=atan2f(hot.x,hot.y),wind=.20f*field.n(far*.045f,a*1.3f+4)+.07f*field.n(far*.16f,a*3),u=(a/TAU+.5f)*17+wind*2.4f,own=abs(fract(u)-.5f)*far*TAU/17,id_=floorf(u);
                const float reach=ss(150+70*rnd(hash32(uint32_t(int(id_)+90))),110,far),heat=(.65f+.5f*field.n(far*.05f-g.seconds*.35f,id_*3));
                emit+=V{1,.20f,.028f}*(g.city*heat*reach*(3.4f*expf(-sq(own/2.1f))+.34f*expf(-own/11)));base*=1-.4f*reach;}
            // Channels of lava between the districts, crusted over, and brightest where the crust has torn.
            if(id!=2){
                const float bent=8*field.n(q.x*.05f,q.z*.05f)+4*field.n(q.x*.16f+7,q.z*.16f),own=Rapture::lava(P{q.x+bent,q.z-bent});
                if(own<70){const float torn=.45f+.75f*field.n(q.x*.09f-g.seconds*.12f,q.z*.09f+g.seconds*.05f)+.35f*field.n(q.x*.31f,q.z*.31f);
                    emit+=V{1,.20f,.028f}*(g.city*(7.5f*clamp(torn)*ss(12,3,own)+.60f*expf(-own/18)));base*=1-.5f*ss(30,8,own);}
            }
            // Lamps along the streets, pale as the water makes them, brightest round the heart. The streets run crooked, and
            // the houses stand on whatever is between.
            if(id!=2&&steep<1){
                const float bent=26*field.n(q.x*.006f,q.z*.006f),u=(q.x+.30f*q.z+bent)/86,w=(q.z-.30f*q.x-bent)/112;
                const float a=abs(fract(u)-.5f)*86,c=abs(fract(w)-.5f)*112,near=heart(p),town=ss(430,300,p.z)*ss(1500,1150,abs(p.x))*ss(60,150,len(P{p.x-322,p.z+706}));     // no street over the rocks where the tail comes to rest
                const float road=expf(-sq(a/11))*(.55f+.45f*sq(cosf(PI*w*5)))+expf(-sq(c/11))*(.55f+.45f*sq(cosf(PI*u*4))),pool=expf(-a/34)+expf(-c/34);
                const V ink=mix(V{.10f,.86f,.50f},V{.50f,1.04f,.66f},clamp(near*1.2f));
                emit+=ink*(g.city*town*(1-steep)*(.22f+.95f*near)*(.80f*road+.30f*pool));
            }
            // Lamplight along the avenue.
            emit*=cut.ink;emit+=V{.62f,.42f,.17f}*(cut.ink*g.city*.30f*expf(-sq((q.x-World::HEART.x)/46))*ss(-330,-130,q.z)*(1-steep)*(.55f+.45f*bell((fract((q.z-World::HEART.y-258)/58+.5f)-.5f)*4)));
            break;}
        case ARCADE_GLASS:case PANE:case JELLY:base=V{.02f,.03f,.03f};gloss=.5f;power=90;break;
        }
        if(dot(n,d)>0)n=norm(n-d*(1.02f*dot(n,d)));
        V eye=d*-1,from=p+flat*.03f,mirror=d-n*(2*dot(n,d));
        float facing=clamp(dot(n,eye));
        float fres=mix(.04f,1.f,powf(1-facing,5));
        V color,spec,behind;                      // behind: what falls on the other side, for a leaf that lets it through
        const bool leaf=Scatter::on&&m==CONCRETE&&id==781;
        // Ambient, one cosine-weighted probe per sample.
        float open=0;
        float reach=m==CITY||m==CONCRETE||m==SEABED?90.f:34.f;
        for(int i=0;i<ambient;i++){
            V a=hemisphere(n,r(),r());
            open+=scene.blocked(from,a,reach*(.35f+.65f*r()))?0.f:1.f;
        }
        open=ambient?open/ambient:.75f;
        V dome=env(n);
        dome=g.under?dome:mix(g.ground,mix(g.skyline,g.zenith,.5f+.4f*n.y),.5f+.5f*n.y)
              +g.key*(.10f*clamp(.5f+.5f*dot(n,g.dir)));
        color+=dome*(.18f+.82f*open);
        if(g.under&&g.beams)color+=g.beams->falls(p,n)*g.bounce;
        if(g.under&&g.aura)color+=g.aura->falls(p+n*6,n)*(g.bounce*(.25f+.75f*open));
        if(leaf){
            // No glow painted on. The streets are below, and their light comes up between the
            // stems and reaches both sides; what the leaf does with it is its own affair.
            const V street=mix(V{.018f,.66f,.33f},V{.62f,.62f,.26f},powf(heart(p),3))*(g.city*(.30f+.45f*heart(p))*(.30f+.70f*expf(-max(0.f,p.y)/110)));
            emit={};color+=street*(.5f-.5f*n.y);behind=env(n*-1)*(.18f+.82f*open)+street*(.5f+.5f*n.y);
        }
        if(!g.under&&q.y>-353&&q.y<-104&&sq(q.x)+sq(q.z)<sq(74.f)){
            // Four floodlights on the terrace wash the tower from below, and their light crosses on its faces.
            for(int k=0;k<4;k++){const V l=V{k&1?88.f:-88.f,-350,k&2?88.f:-88.f}-q;const float l2=dot(l,l);
                Hit h;h.t=sqrtf(l2);if(g.him&&dot(n,l)>0&&g.him->cast<true>(from,l/h.t,h))continue;                 // he stands before it
                color+=V{1,.60f,.24f}*(4200*clamp(dot(n,l)/sqrtf(l2))/(l2+2600));}
        }
        if(!g.under)color+=landing(from,n);
        if(!g.under&&g.fires&&!g.fires->all.empty()){
            const V lit=g.fires->on(from,n);
            if(luma(lit)>.004f){
                // Far off a whole wing is a few pixels, and one look for its shadow made them black or bright by chance.
                const int looks=depth?1:std::clamp(int(foot(dist)*9),1,6);float open_=0;
                for(int k=0;k<looks;k++){const V to=g.fires->one(from,(k+r())/looks,r(),r())-from;const float far=sqrtf(dot(to,to));if(far>600||!scene.blocked(from,to/far,far))open_+=1.f/looks;}
                color+=lit*open_;if(gloss>0&&open_>0)spec+=g.fires->gleam(from,mirror,power)*open_;}
        }
        if(g.key.x+g.key.y+g.key.z>1e-4f){
            V b,t;basis(g.dir,b,t);
            V l=norm(g.dir+(b*(r()-.5f)+t*(r()-.5f))*.16f);
            float c=clamp(dot(n,l));
            if(leaf&&dot(n,l)<0&&!scene.blocked(p-flat*.03f,l,900))behind+=g.key*-dot(n,l);
            if(c>0&&!scene.blocked(from,l,900)){
                color+=g.key*c;
                spec+=g.key*(powf(clamp(dot(mirror,l)),power)*(power+8)*.08f);
            }
        }
        if(g.lamp>0&&q.y>-90&&m!=CITY&&dot(p,p)<240*240){
            V to=p*-1;to.y+=(r()-.5f)*15;to.x+=(r()-.5f)*10;to.z+=(r()-.5f)*10;
            float l2=dot(to,to);V l=to/sqrtf(l2);float c=clamp(dot(n,l));
            if(c>0){
                float k=1500*g.lamp/(l2+500);
                float seen=scene.blocked(from,l,max(1.f,sqrtf(l2)-World::GLOBE-1.8f))?0.f:1.f;
                V w=V{1,.52f,.18f}*(k*seen);
                color+=w*(c*.55f);
                spec+=w*(.35f*powf(clamp(dot(mirror,l)),power*.6f)*(power+8)*.08f);
            }
        }
        // A soft wash from the street and a cool rim from above. Test
        // local shadowing so raised reliefs and pipe clamps read in silhouette.
        if(I.mesh->facadeScale>0&&(m==BRONZE||m==BRASS||m==IRON)){
            V l=norm(V{.48f,.81f,.35f});
            float lit=clamp(dot(n,l));
            V wash=V{.42f,.28f,.14f}*(g.city*(.3f+.7f*clamp(-n.y)));
            color+=wash;
            if(lit>0&&!scene.blocked(from,l,12)){
                V blue=V{.31f,.64f,.74f}*g.city;
                color+=blue*lit;
                spec+=blue*(powf(clamp(dot(mirror,l)),power)*.8f);
            }
        }
        const bool him=m==IRON&&id>=Jack::Rig::WORN&&id<=Jack::Rig::WORN+Jack::Rig::BOOTS;
        if(g.city>0&&(him||m==CITY||m==CONCRETE||m==SEABED||m==TUBE||m==PLATE||(m==BASALT&&g.lamp<=0&&g.key.x<=0))&&id!=1){
            // The bell is the brightest thing down here and models its neighbours.
            V to=V{World::HEART.x,170,World::HEART.y}-p;float l2=dot(to,to),c=clamp(.12f+.88f*dot(n,to)/sqrtf(l2));
            const V bell=V{1,.66f,.30f}*(g.city*(1+.85f*g.song)*8.5e5f/(l2+3e4f)*expf(-l2/sq(900)));
            if(!leaf)color+=bell*c;
            else if(const V l=to/sqrtf(l2);!scene.blocked(p+l*.05f,l,Scatter::STAND*r()+4)){color+=bell*c;behind+=bell*clamp(.12f-.88f*dot(n,l));}      // unless other leaves are in the way
        }
        if(g.city>0){
            // The vents light what stands among them, from below.
            const V to=V{Rapture::at(Rapture::HEPHAESTUS).x,Rapture::CONE-30,Rapture::at(Rapture::HEPHAESTUS).y+130}-p;const float l2=dot(to,to);
            if(l2<260*260&&id!=2){const V l=to/sqrtf(l2);const V w=V{1,.33f,.060f}*(g.city*3.4f*ss(260,60,sqrtf(l2))*(.82f+.18f*field.n(g.seconds*1.3f,q.x*.02f)));color+=w*(.25f+.75f*clamp(dot(n,l)));if(leaf)behind+=w*(.25f+.75f*clamp(-dot(n,l)));spec+=w*(powf(clamp(dot(mirror,l)),power)*(power+8)*.05f);}
        }
        if(g.spot.y>0){
            // The bathysphere's own light on whatever it comes close to: a hard beam
            // in the middle of a wide, soft pool.
            const V to=g.at-p;const float l2=dot(to,to),r=sqrtf(l2);const V l=to/r;const float c=.12f+.88f*clamp(dot(n,l));
            const float on=dot(l*-1,g.beam),cone=.70f*ss(.950f,.985f,on)+.30f*ss(.35f,.98f,on)+.010f;
            if(l2<700*700&&dot(n,l)>0&&!scene.blocked(from,l,r-6)){
                const float meter=g.waterDepth>0 ? mix(.09f,1.f,ss(70,195,r)) : 1.f;
                const V w=g.spot*(meter*g.beamPower*cone*c*150000/(l2+5200)*expf(-r/420));
                color+=w;spec+=w*(powf(clamp(dot(mirror,l)),power)*(power+8)*.05f);
            }
        }
        if(g.gate>0){
            V lamp=V{0,-300,World::GATE_Z-46}+World::GATE;
            V to=lamp-p;to.x+=(r()-.5f)*26;to.y+=(r()-.5f)*8;to.z+=(r()-.5f)*30;
            float l2=dot(to,to);
            if(l2<520*520){
                V l=to/sqrtf(l2);float c=m==TUNNEL?.35f+.65f*abs(dot(n,l)):clamp(dot(n,l));
                if(c>0&&!scene.blocked(from,l,sqrtf(l2)-2)){
                    V w=V{1,.56f,.20f}*(g.gate*g.berth*5200/(l2+260));
                    color+=w*c;spec+=w*(powf(clamp(dot(mirror,l)),power)*(power+8)*.05f);
                }
            }
        }
        V result=base*color*(1-.85f*metal)+emit;
        if(!g.under&&gloss>.03f&&m!=PORTHOLE)result+=(mix(V{.04f,.04f,.04f},base,metal)+white*(fres*.8f))*lamps(from,mirror,sqrtf(2/(power+2)))*mix(.3f,1.f,open)*min(1.f,gloss*4);
        if(leaf)result+=Scatter::LEAF*behind;
        // Wet metal and paint mirror the flames.
        if(!g.under&&g.fires&&gloss>.3f&&luma(g.fires->on(from,mirror))>.02f){const V d=norm(mirror+(V{r(),r(),r()}-V{.5f,.5f,.5f})*.09f);if(!scene.blocked(from,d,90)){const V fire=g.fires->flames(from,d);result+=(mix(V{.04f,.04f,.04f},base,metal)+white*(fres*.8f))*(fire*min(1.f,2/(luma(fire)+1e-4f)));}}
        if(metal>0||gloss>.3f){
            V e=reflected(from,mirror,flat,power,depth);
            if(!g.reflections&&depth==0&&metal>.5f){Hit h;h.t=60;if(scene.blocked(from,mirror,46))e=e*.25f+color*base*.5f;}
            V f0=mix(V{.04f,.04f,.04f},base,metal);
            result+=(f0+(white-f0)*(fres*.7f))*(e*mix(.35f,1.f,open));
            result+=spec*mix(V{.05f,.05f,.05f},base,metal)*1.6f;
        }else{
            if(g.reflections&&(m==CITY||m==FACADE_GLASS)&&gloss>0){
                float weight=mix(.0035f,1.f,powf(1-facing,5))*clamp(gloss/.08f);
                result=mix(result,reflected(from,mirror,flat,400,depth),weight);
            }else result+=env(mirror)*(fres*gloss*2.0f*mix(.3f,1.f,open));
            result+=spec*gloss*.5f;
        }
        return result;
    }
    V fog(V c,float dist)const{float k=expf(-dist*g.thin);return c*k+g.haze*(1-k);}
};
