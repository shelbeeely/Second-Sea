#pragma once
#include "crash.h"
// Between the wreck and the bathysphere: he swims to the lighthouse and climbs its steps. There is one swim, in the
// lighthouse's own frame, and each camera has its own place in it: his eyes, close behind him, or outside and drawing away.
namespace Swim {
constexpr float FROM=25.5f,TO=36,LANDS=5.7f;                           // on the clock of the story; the last in seconds of the swim
inline bool on(const Cut& c){return c.shot==6&&c.t>=FROM-.001f&&c.t<TO;}
// In from the south to the foot of the western flight, up it to the landing with the four lamps, and about to the
// door, which looks east. It is quicker than a man goes: the swell carries him in, and he has reason to run.
// director/act_jack.py has the same way and puts his hands and boots on it: change both, and pack him again.
struct Key {float s;V at;};
constexpr Key WAY[]={{-2.6f,{-14,-375,246}},{0,{-3,-375,190}},{3.f,{11,-375,126}},{LANDS,{25,-369.4f,68}},{8.f,{54,-350.3f,38}},{8.68f,{64,-347.8f,22}},{9.22f,{64,-342.1f,8}},{9.62f,{63.6f,-342.1f,1.2f}},{10.1f,{56.6f,-342.1f,-1.6f}},{11.6f,{56.5f,-342.1f,-2.4f}}};
inline V way(float s){
    constexpr int N=sizeof WAY/sizeof*WAY;int k=1;while(k<N-3&&s>WAY[k+1].s)k++;
    const Key &a=WAY[k],&b=WAY[k+1];const float d=b.s-a.s,u=clamp((s-a.s)/d);
    const V in=(b.at-WAY[k-1].at)*(d/(b.s-WAY[k-1].s)),out=(WAY[k+2].at-a.at)*(d/(WAY[k+2].s-a.s));
    return a.at*((1+2*u)*sq(1-u))+in*(u*sq(1-u))+b.at*(u*u*(3-2*u))+out*(u*u*(u-1));
}
// Which way he faces, smoothed over so much time.
inline V ahead(float s,float over){V d=way(min(10.1f,s+over))-way(min(10.f,s-over));d.y=0;d=norm(d);return norm(mix(d,V{-1,0,-.05f},ss(9.55f,10.f,s)));}
inline float upright(float s){return ss(LANDS-.5f,LANDS+.9f,s);}
constexpr float STROKE=2.1f,STEP=.43f,FIRST=5.92f,CLIP=-.3f;           // seconds for both arms, from boot to boot, his first foothold, and where the clip begins
struct Man {V hip,up,fwd,side;float water;Jack::Look look;
    V rig(V d)const{return {-dot(d,side),dot(d,up),dot(d,fwd)};}        // a direction, from his pelvis
    V out(V d)const{return side*-d.x+up*d.y+fwd*d.z;}
};
// What he looks at: the lamps over the steps, down at his hands on the stone and his boots on it, up again, down at the
// landing with his shadows on it, and at the door.
inline V gaze(float s){
    const float down=5-3*sinf(2*TAU*s/STROKE)*(1-upright(s))+32*ss(5.05f,5.55f,s)*ss(6.35f,5.95f,s)+65*ss(5.90f,6.35f,s)*ss(7.50f,7.02f,s)+8*ss(7.02f,7.50f,s)*ss(9.1f,8.6f,s)
        +60*ss(8.98f,9.30f,s)*ss(10.02f,9.70f,s);
    const V flat=ahead(min(s+.12f,10.4f),.4f);const float a=down*PI/180;
    return norm(flat*cosf(a)-V{0,sinf(a),0});
}
inline Man man(const Plate& p,float s){
    const float stands=upright(s),swing=sinf(TAU*s/STROKE);const V at=way(s),flat=ahead(s,.35f);Man m;
    m.water=SEA+p.ocean.height({at.x,at.z},9);
    const float lean=mix(1.28f+.04f*swing,mix(.34f,.10f,ss(8.3f,9.3f,s)),stands),roll=.16f*swing*(1-stands);
    m.side=norm(cross(flat,V{0,1,0}));                                 // to his right
    m.up=norm(V{0,cosf(lean),0}+flat*sinf(lean)+m.side*roll);m.fwd=norm(cross(m.up,m.side));m.side=norm(cross(m.fwd,m.up));
    const float moving=ss(LANDS+.2f,LANDS+.8f,s)*ss(10.1f,9.6f,s),afloat=mix(m.water,float(SEA),ss(LANDS-.9f,LANDS-.2f,s))-1.25f+.25f*sinf(2*TAU*s/STROKE);
    const float afoot=at.y+8.55f+.28f*ss(9.5f,10.1f,s)+.22f*moving*sinf(TAU*((s-FIRST)/STEP-.30f));
    m.hip={at.x,mix(afloat,afoot,ss(LANDS-.35f,LANDS+.6f,s)),at.z};
    m.look={m.rig(gaze(s)),.86f};
    return m;
}
inline Man man(const Plate& p){return man(p,p.c.t-FROM);}
// His own lens is on the bone of his head. It has the weight and the roll of it, taken over a fifth of a second,
// as the ear and the eye do for a man, or one would be sick; and his eyes turn towards what he looks at.
struct Lens {V eye,fwd,up,right;};
inline Lens eyes(const Plate& p,float s){
    Lens l{};float all=0;V up;
    for(int k=-3;k<=3;k++){
        const float w=expf(-.5f*sq(k/1.6f)),at=clamp(s+.034f*k,CLIP,10.55f);const Man m=man(p,at);
        const auto e=Jack::rig().eyes(Jack::Motion::Travel,at-CLIP,m.look);
        l.eye+=(m.hip+m.out(e.at))*w;l.fwd+=norm(m.out(e.ahead)*.45f+gaze(at)*.55f)*w;up+=norm(m.out(e.up)*.35f+V{0,.65f,0}-gaze(at)*(.65f*gaze(at).y))*w;all+=w;
    }
    l.eye=l.eye/all;l.fwd=norm(l.fwd);l.right=norm(cross(l.fwd,up));l.up=cross(l.right,l.fwd);return l;
}
// Put the lens there. It stays level, as everywhere; `row` is where the horizon stands.
inline void look(Plate& p,V eye,float yaw,float lens,float row){
    Cut& c=p.c;const V fwd={-sinf(yaw),0,-cosf(yaw)},right={cosf(yaw),0,-sinf(yaw)};
    c.turn+=c.yaw-yaw;                                                 // the beams stay where they are when he turns
    c.yaw=yaw;c.lens=lens;c.size=lens/max(20.f,-dot(eye,fwd));c.horizon=row;c.line=1500;
    c.lamp={960-dot(eye,right)*c.size,row+eye.y*c.size};c.moonrise();
    p.ocean.crest-=1.15f*p.ocean.roll*Ocean::HIGH;                     // toss() adds it again
    p.cam=c.view();p.toss(mix(.42f,1.8f,c.gale));p.ocean.calm=max(p.ocean.calm,.35f);
    p.set=Scene{};p.rig=Rig{};p.stage();
}
// He is in the traced world, for the shadows he throws on the steps and the landing. Every camera has them.
inline void cast(Plate& p){                                             // and the water knows where he stands in it
    const float s=p.c.t-FROM;const Man m=man(p,s);p.jack=Mesh{};Builder b(p.jack);
    b.O=m.hip;b.X=m.side*-1;b.Y=m.up;b.Z=m.fwd;
    Jack::rig().draw(b,Jack::Motion::Travel,s-CLIP,Jack::View::Body,m.look);p.jack.build();
    Instance i;i.mesh=&p.jack;i.shade=true;p.set.all.push_back(i);p.rig.him=&p.jack;
    if(s<LANDS+1.2f){
        p.ocean.lap={{m.hip.x,m.hip.z},.55f*(1-upright(s)),p.c.now};p.ocean.crest+=.8f;
        p.skirt.add(p.jack,p.ocean,[](V v){return v;});
        for(float ago=0;ago<Skirt::LASTS;ago+=.12f){const V q=way(s-ago);p.skirt.wake.push_back({{q.x,q.z},ago});}
    }
}
inline void frame(Plate& p){
    const float s=p.c.t-FROM,stands=upright(s);
    if(p.pov==Plate::WIDE){cast(p);return;}                            // its way out is in cut.h, for it goes on into the descent
    for(int k=0;k<2;k++){                                              // twice, for the sea near the lens lies as the lens does
        const Man m=man(p);
        const V back=ahead(s-.35f,.8f);
        V e=m.hip-back*mix(60.f,46.f,stands)+m.side*mix(9.f,4.f,stands);e.y=max(SEA+p.ocean.height({e.x,e.z},9)+13,m.hip.y+12);look(p,e,atan2f(-back.x,-back.z)+.05f,1150,430);
    }
    cast(p);
}
// With his own eyes. The sky, the sea and the rain are made for a level lens, so they are drawn wide and level and then
// turned with his head. Where he looks steeply down that would be soft: the stone is traced again as he sees it.
struct Own {
    static constexpr float LENS=800;
    Plate& p;const int w,h;const float s,px,oy,half;
    Lens lens;View view;float row=0,wide=0,steep=0;
    explicit Own(Plate& p):p(p),w(p.w),h(p.h),s(p.s),px(p.px),oy(p.oy),half(HEIGHT*.5f+p.oy){
        const float t=p.c.t-FROM;
        for(int k=0;k<2;k++){
            lens=eyes(p,t);view.eye=lens.eye;view.fwd=lens.fwd;view.up=lens.up;view.right=lens.right;view.F=LENS;view.center={960,408};
            // The part of the level picture he sees, down to where it would be stretched to nothing.
            float x=.2f,top=-.10f,low=.2f;const V flat=norm(V{lens.fwd.x,0,lens.fwd.z}),right=norm(cross(flat,V{0,1,0}));
            for(int i=0;i<=16;i++)for(int j=0;j<=8;j++){
                const V d=view.ray(120*i,408+half*(j/4.f-1));const float a=max(.36f,dot(d,flat));
                x=max(x,fabsf(dot(d,right))/a);top=min(top,-d.y/a);low=max(low,-d.y/a);
            }
            low=min(low,2.2f);x=min(x,2.6f);
            wide=min(952/x,(2*half-16)/(low-top));row=8-oy-top*wide;
            if(!k){const float more=clamp(LENS/wide,1.f,1.7f);size(int(w*more+.5f),0);}
            look(p,lens.eye,atan2f(-flat.x,-flat.z),wide,row);
        }
        steep=ss(.22f,.42f,-lens.fwd.y);
        cast(p);
    }
    void size(int width,int height){p.w=width;p.h=height?height:int(width*float(h)/w+.5f);p.s=width/float(WIDTH);p.px=1/p.s;p.oy=(p.h*p.px-HEIGHT)*.5f;p.img.assign(size_t(p.w)*p.h,V{});}
    // The level picture, turned: over the old one, or added to it.
    void turn(const vector<V>& level,int lw,int lh,float ls,float loy,bool add){
        auto at=[&](V d)->V{
            const V l=p.cam.local(d);const float a=max(.30f,l.z);
            const float x=clamp((960+wide*l.x/a)*ls-.5f,0,lw-1.01f),y=clamp((row-wide*l.y/a+loy)*ls-.5f,0,lh-1.01f);
            const int i=int(x),j=int(y);const float u=x-i,v=y-j;const V* q=&level[size_t(j)*lw+i];
            return mix(mix(q[0],q[1],u),mix(q[lw],q[lw+1],u),v)*(add?ss(.34f,.60f,l.z):1.f);
        };
        p.box(0,0,WIDTH,HEIGHT,[&](V& o,float x,float y){
            V c;for(P k:{P{-.25f,-.25f},P{.25f,-.25f},P{-.25f,.25f},P{.25f,.25f}})c+=at(view.ray(x+k.x*p.px,y+k.y*p.px))*.25f;
            if(add)o+=c;else o=c;
        });
    }
    void draw(){
        p.scene();p.birds();p.spray();p.aglow(true);p.shaft(true);p.glare();
        vector<V> level;level.swap(p.img);const vector<float> deep=p.deep;const int lw=p.w,lh=p.h;const float ls=p.s,loy=p.oy;
        size(w,h);turn(level,lw,lh,ls,loy,false);
        if(steep>0){
            const vector<V> was=p.img;const View c=p.cam;
            p.trace(p.set,view,p.rig,0,0,WIDTH,HEIGHT,8,[&](V q,float,float){
                const V l=c.local(q-c.eye);const float a=max(1.f,l.z);const int i=std::clamp(int((960+wide*l.x/a)*ls),0,lw-1),j=std::clamp(int((row-wide*l.y/a+loy)*ls),0,lh-1);
                const float dry=q.y-SEA-p.ocean.height({q.x,q.z},4);                       // what is under water is there already, seen through it
                return dry>-1&&(deep.empty()||deep[size_t(j)*lw+i]>=l.z-25||dry>3);},1.7f);           // his eyes have got used to the lamps
            for(size_t i=0;i<was.size();i++)p.img[i]=mix(was[i],p.img[i],steep);
        }
        p.him(view);
        // The rain is only light, so it can be laid over the rest.
        vector<V> dry;dry.swap(p.img);size(lw,lh);p.rain();p.driven(p.c.now,min(1.f,p.squall),p.c.lamp,HEIGHT);
        level.swap(p.img);p.w=w;p.h=h;p.s=s;p.px=px;p.oy=oy;p.img.swap(dry);turn(level,lw,lh,ls,loy,true);
    }
};
}
// The white water he makes, and the man himself. With his own eyes he is drawn later, as he sees himself: see Own.
void Plate::swimmer(){
    if(!Swim::on(c)||c.size<=0)return;
    const float s=c.t-Swim::FROM,wet=1-Swim::upright(s);
    // What his hands throw up: drops, each as long as it flies while the shutter is open. The foam is in the water.
    if(wet>.05f){
        const V along=Swim::ahead(s,.35f);
        for(uint32_t i=0;i<150;i++){
            RNG r{i*7919+1907};const float life=.6f,born=s-fract(s/life+r())*life,age=s-born,arm=i%2?1.f:-1.f;if(born<0)continue;
            // Only where a hand goes in: not all the time.
            const float beat=fract(born/Swim::STROKE+.25f*arm);if(beat>.30f)continue;
            const V was=Swim::way(born),side=norm(cross(along,V{0,1,0})),out=along*r(-6.f,9.f)+side*(arm*r(-3.f,10.f))+V{0,r(5.f,19.f),0};
            const V from=was+along*r(8.f,12.f)+side*(arm*r(3.f,5.5f));const auto at=[&](float t){return V{from.x+out.x*t,SEA+ocean.height({from.x,from.z},5)+out.y*t-49*t*t,from.z+out.z*t};};
            const V q=at(age),b=at(max(0.f,age-.02f));const float far=dot(q-cam.eye,cam.fwd);if(far<9||q.y<SEA+ocean.height({q.x,q.z},5))continue;
            const float wide=r(.05f,.16f)*cam.F/far;line(cam.project(q),cam.project(b),max(.9f,wide),V{.30f,.38f,.41f}*(.55f+3*squall),.75f*min(1.f,wide/.9f)*wet*(1-age/life),true,.8f);
        }
    }
    if(pov!=JACK)him(cam);
}
// The mesh of the frame, by the light of the storm, the lamp, the wreck and the four lamps on the landing.
void Plate::him(const View& view){
    const float s=c.t-Swim::FROM;const Swim::Man man=Swim::man(*this);
    Mesh own;const bool mine=pov==JACK;
    if(mine){Builder b(own);b.O=man.hip;b.X=man.side*-1;b.Y=man.up;b.Z=man.fwd;Jack::rig().draw(b,Jack::Motion::Travel,s-Swim::CLIP,Jack::View::Own,man.look);own.build();}
    const Mesh& m=mine?own:jack;
    const P mid=view.project(man.hip+man.up*2);const float far=dot(man.hip-view.eye,view.fwd),r=17*view.F/max(20.f,far);
    const V lampward=norm(V{58,-325,0}-man.hip);
    Shader light{set,rig,1};const bool swims=s<Swim::LANDS+1.2f;
    box(mine?0:mid.x-r,mine?0:mid.y-r,mine?WIDTH:mid.x+r,mine?HEIGHT:mid.y+r,[&](V& out,float x,float y){
        V sum,below_;float cover=0;constexpr int N=6;Shader local=light;local.seed=hash32(uint32_t(x*8)*73856093u^uint32_t(y*8)*19349663u^uint32_t(c.tick)*83492791u);
        for(int k=0;k<N;k++){
            const float jx=(fract(.7548777f*(k+1))-.5f)*px,jy=(fract(.5698403f*(k+1))-.5f)*px;V d=view.ray(x+jx,y+jy),from=view.eye;Hit h;Dip w;
            // In the water the look goes on as the wave bends it, and meets what of him is under it.
            bool hit=m.cast<false>(from,d,h);const bool wet=swims&&dip(from,d,px/view.F,w)&&(!hit||h.t>w.t);
            if(wet){from=w.at;d=w.way;h=Hit{};h.t=60;hit=Scatter::on&&m.cast<false>(from,d,h);}
            if(!hit)continue;
            const V q=from+d*h.t;const float film=swims?ss(1.8f,.1f,q.y-SEA-ocean.height({q.x,q.z},3)):0;      // it has just run off him there
            const Mesh::Skin& t=m.skin[h.tri];V n=norm(t.n[0]*(1-h.u-h.v)+t.n[1]*h.u+t.n[2]*h.v);
            const V flat=norm(cross(m.face[h.tri].e,m.face[h.tri].f));const V off=dot(flat,d)>0?flat*-1:flat;
            const float rim=sq(1-fabsf(dot(n,d))),glow=max(0.f,dot(n,lampward)),sky=.5f+.5f*n.y;
            const auto worn=Jack::Rig::dress(t,h.u,h.v,h.t*px/view.F);const V paint=worn.ink;
            V col=paint*(V{.12f,.215f,.29f}*(.25f+sky*(.8f+4*squall))+V{2.4f,1.86f,.90f}*(.10f*glow+.22f*rim*max(0.f,.3f-n.z)))+V{.30f,.42f,.50f}*(rim*(.05f+1.6f*squall));
            col+=local.landing(q+off*.10f,n)*paint;if(rig.fires)col+=rig.fires->on(q,n)*paint;
            if(wet){below_+=lift(w,col,q);continue;}
            if(worn.shine>.05f)col+=local.lamps(q+off*.10f,d-n*(2*dot(n,d)),.16f)*(worn.shine*(.05f+.6f*rim));        // wet skin and leather
            cover++;sum+=col*(1-.45f*film)+V{.30f,.42f,.50f}*(film*(.03f+.5f*squall)*(.25f+rim)*(.5f+field.f(q.x*6,q.z*6)));
        }
        out+=below_/N;out={max(0.f,out.x),max(0.f,out.y),max(0.f,out.z)};
        if(cover>0)out=mix(out,sum/cover,cover/N);
    });
}
