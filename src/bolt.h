#pragma once
#include "plate.h"
#include <map>
// A lightning channel, as a path alone. It comes down from (0,0) to (0,1), with x across,
// in the same measure. It has a kink at every scale, and forks that fork again.
struct Bolt {
    // `from` and `to` say how far the channel has come down when it gets here: 1 is its foot.
    // `wide` and `hot` are shares of the trunk's breadth and light.
    struct Step {P a,b;float from,to,wide,hot;bool trunk;};
    vector<Step> step;
    P down;                                                  // where the ground is, for one that comes at a slant
    Bolt(uint32_t seed,int forks,float bow=0,float slant=0):down{sinf(slant),cosf(slant)}{
        RNG r{seed};
        const float whole=grow({0,0},{0,1},bow,0,1,1,0,forks,r);
        for(Step& q:step){q.from/=whole;q.to/=whole;}
    }
    // Each half of a stretch is thrown off its line by about the same share of its length.
    static void kink(vector<P>& at,P a,P b,int depth,RNG& r){
        if(!depth){at.push_back(b);return;}
        const P d=b-a;const float along=r(.36f,.64f),off=r(-.21f,.21f);
        const P m=a+d*along+P{d.y,-d.x}*off;
        kink(at,a,m,depth-1,r);kink(at,m,b,depth-1,r);
    }
    float grow(P a,P b,float bow,float from,float wide,float hot,int order,int forks,RNG& r){
        const P d=b-a;const float L=len(d);vector<P> at={a};vector<float> when={from};
        auto guide=[&](float f){return a+d*f+P{d.y,-d.x}*(4*bow*f*(1-f));};
        const int depth=std::clamp(int(ceilf(log2f(L/.018f))),0,6);
        for(int i=0;i<4;i++)kink(at,guide(i*.25f),guide(i*.25f+.25f),depth,r);
        const int n=int(at.size())-1;
        for(int i=0;i<n;i++){
            when.push_back(when[i]+len(at[i+1]-at[i]));
            const float left=order?1-(i+.5f)/n:1,glint=r(.75f,1.25f);      // a fork runs out to nothing, the trunk does not
            step.push_back({at[i],at[i+1],when[i],when[i+1],wide*(.35f+.65f*left),hot*glint*(order?.12f+.88f*left:1),!order});
        }
        for(int k=0;k<forks;k++){
            const float f=mix(.05f,.86f,(k+r())/forks),turn=r(.30f,.95f),side=r(-1,1),size=L*r(.15f,.46f)*(1.12f-.62f*f),curl=r(-.09f,.09f);
            const int i=int(f*n);
            const P way=unit(rot(unit(at[min(n,i+n/12+1)]-at[i]),side<0?-turn:turn)+down*.40f);
            grow(at[i],at[i]+way*size,curl,when[i],wide*.50f,hot*.40f,order+1,order<2?3-order:0,r);
        }
        return when[n];
    }
    static P unit(P p){return p/(len(p)+1e-9f);}
    // How broad and how bright it is where step `i` begins: between that step and the one before, if they hang together.
    Step begins(size_t i)const{Step z=step[i];if(i&&step[i-1].b.x==z.a.x&&step[i-1].b.y==z.a.y){z.wide=.5f*(z.wide+step[i-1].wide);z.hot=.5f*(z.hot+step[i-1].hot);}return z;}
    Step ends(size_t i)const{Step z=step[i];if(i+1<step.size()&&step[i+1].a.x==z.b.x&&step[i+1].a.y==z.b.y){z.wide=.5f*(z.wide+step[i+1].wide);z.hot=.5f*(z.hot+step[i+1].hot);}return z;}
};
// Where each strike stands: the cloud it comes from and its foot. x lies on the clouds, y
// is counted up from the horizon. The nearest is counted from the lamp instead, in the statue's own measure: it
// comes in from the left, and its last leap is to the edge of her wing.
struct Stand {P top,foot;float wide,hot,soft;int forks;float bow;uint32_t seed;};
inline constexpr Stand STAND[STRIKES]={
    {{1400,530},{1290,-6},3.0f,26,0,9,.05f,41},
    {{440,860},{265,-6},3.2f,17,10,4,-.04f,17},
    {{1590,860},{1690,-6},4.2f,28,3,9,.05f,23},
    {{-293,-334},{-19.4f,0},3.7f,60,0,12,-.15f,8},
    {{1052,222},{1004,-6},1.7f,15,0,6,.05f,12},
    {{300,176},{326,-6},1.6f,13,0,6,-.05f,5},
    {{1500,140},{1730,86},9,16,0,5,.05f,31},                  // it stays in the cloud, right of the smoke, and runs along it
    {{1216,92},{1202,-6},1.2f,7,0,4,.04f,19}};
inline const Bolt& bolt(int k){
    static const vector<Bolt> all=[]{
        vector<Bolt> v;
        for(const Stand& q:STAND){const bool up=q.top.y>q.foot.y;const P d={q.foot.x-q.top.x,up?q.top.y-q.foot.y:q.foot.y-q.top.y};v.emplace_back(q.seed,q.forks,q.bow,atan2f(-d.x,d.y));}
        return v;}();
    return all[k];
}
void Plate::span(int k,P& top,P& foot)const{
    const Stand& q=STAND[k];
    auto at=[&](P p){return k==3?c.lamp+p*c.size:P{p.x-c.skyX-c.local*5,c.horizon-p.y};};
    top=at(q.top);foot=at(q.foot);
}
// Where the lens is in the air of volume.h, in metres.
inline V Plate::aloft()const{return V{cam.eye.x,cam.eye.y-SEA,cam.eye.z}*.1f;}
// A bolt leaves the cloud where that hangs, some 640 metres up, so how high it looks tells how far off it is.
inline float Plate::afar(P top)const{return clamp(640/max(.02f,cam.ray(top.x,top.y).y),500.f,9000.f);}
// Lays a channel on `lit`, from `top` along `d`. `on` says of a step how bright it is and how much of it is there. It is one line of
// light and not a row of pieces: where two meet the brighter counts, and from near it has its kinks as well.
template<class On> void Plate::spark(const Bolt& bolt,P top,P d,float wide,vector<float>& lit,On on){
    lit.assign(img.size(),0);const P side={d.y,-d.x},o={ox,oy};vector<P> way;
    for(size_t k=0;k<bolt.step.size();k++){
        const Bolt::Step& z=bolt.step[k];const P how=on(z);if(how.x<=0||how.y<=0)continue;
        const P a=(top+side*z.a.x+d*z.a.y+o)*s,b=(top+side*z.b.x+d*z.b.y+o)*s;
        const Bolt::Step one=bolt.begins(k),two=bolt.ends(k);const float most=max(one.wide,two.wide)*wide*s*.5f,far=2.2f*max(most,.5f)+1;
        if(max(a.x,b.x)<-far-9||min(a.x,b.x)>w+far+9||max(a.y,b.y)<-far-9||min(a.y,b.y)>h+far+9)continue;
        way.assign(1,a);RNG r{uint32_t(k)*977u+5};Bolt::kink(way,a,b,std::clamp(int(ceilf(log2f(len(b-a)/5))),0,5),r);
        const int n=int(way.size())-1;
        for(int q=0;q<n;q++){
            const float f=(q+.5f)/n;if(f>how.y)break;
            const float R=max(.5f,mix(one.wide,two.wide,f)*wide*s*.5f),light=how.x*mix(one.hot,two.hot,f)*min(1.f,2*mix(one.wide,two.wide,f)*wide*s*.5f);
            const P u=way[q],e=way[q+1]-u;const float inv=1/(dot(e,e)+1e-9f),m=1.7f*R+1;      // white hot to its edge
            for(int j=max(0,int(min(u.y,u.y+e.y)-m)),J=min(h,int(max(u.y,u.y+e.y)+m)+1);j<J;j++)
                for(int i=max(0,int(min(u.x,u.x+e.x)-m)),I=min(w,int(max(u.x,u.x+e.x)+m)+1);i<I;i++){
                    const P v=P{i+.5f,j+.5f}-u;const P off=v-e*clamp(dot(v,e)*inv);float& l=lit[size_t(j)*w+i];l=max(l,light*expf(-.69f*sq(dot(off,off)/(R*R))));}
        }
    }
}
// The channel of strike k and nothing else, for cloud, lens and air to do as they will with.
// It is never drawn thinner than a pixel, but dimmer instead, so it is as bright at any size.
void Plate::channel(int k){
    P top,foot;span(k,top,foot);const P d=foot-top,side={d.y,-d.x};const Stand& q=STAND[k];
    // While it comes down it is faint, but for its tips. Then all of it flashes at once, the
    // forks go out before the trunk does, and it is dark before the light it threw has faded.
    const float x=c.beat-STORM[k].at,f=flare(k,c.beat),come=x<0?1+x/FALL:1e9f,trunk=x<0?f:powf(f,1.6f),twig=trunk*mix(.2f,1.f,ss(.11f,.05f,x));
    vector<V> lit(img.size());vector<float> line;const V eye=aloft();const float far=afar(top);
    spark(bolt(k),top,d,q.wide*(k==3?c.size/8.85f:1),line,[&](const Bolt::Step& z)->P{
        const float part=min(1.f,(come-z.from)/(z.to-z.from+1e-9f));if(part<=0)return {};    // not there yet
        float on=x<0?max(f,.14f+.5f*ss(come-.12f,come,z.to)):z.trunk?trunk:twig;
        if(k!=3){const P m=top+side*(.5f*(z.a.x+z.b.x))+d*(.5f*(z.a.y+z.b.y));on*=cloud.clear(eye,cam.ray(m.x,min(m.y,c.horizon-1)),far,c.now);if(on<.002f)return {};}      // the cloud hides where it comes from
        return{q.hot*on,part};
    });
    for(size_t n=0;n<lit.size();n++)lit[n]=V{1,1,1}*line[n];
    stack(arc,lit,9);
    // What cloud and rain make of it: a glow in three widths, worked out on a coarse grid,
    // the same for every size of picture.
    constexpr int W=WIDTH/8,H=HEIGHT/8,N=28;vector<V> soft(W*H);
    for(int j=0;j<H;j++)for(int i=0;i<W;i++)for(const P wide:{P{26,.20f},P{85,.40f},P{270,.75f}}){
        const float l=arc.depth(wide.x*.5f);float sum=0,all=0;
        for(int n=0;n<N;n++){const float q=powf((n+.5f)/N,.7f),a=n*2.39996f,share=q*expf(-2.5f*q*q);all+=share;sum+=share*arc.blend(i*8+4+1.7f*wide.x*q*cosf(a),j*8+4+1.7f*wide.x*q*sinf(a),l).x;}
        soft[j*W+i]+=V{.70f,.52f,.95f}*((k==3?.36f:1.f)*wide.y*sum/all);
    }
    halo.build(soft,W,H,1/8.f,1);
}
// The big one comes forward. It stands before sky and statue, and where it meets the
// bronze it burns.
void Plate::hits(){
    if(arc.level.empty())return;
    box(0,0,WIDTH,HEIGHT,[&](V& p,float x,float y){p+=V{1,.84f,1}*arc.tap(0,x,y).x;});
    P top,foot;span(3,top,foot);const float f=flare(3,c.beat),k=c.size;
    glow(foot,3.4f*k,3.4f*k,V{.95f,.82f,1}*(15*f));
    glow(foot,20*k,20*k,V{.70f,.54f,.98f}*(1.1f*f));
    arc={};
}
// A bolt of the painting, into the sky behind everything. `x0` is where its x is counted from.
void Plate::fork(const Fork& f,float t,float level,float x0){
    const float on=burns(f,t);if(on<=.004f)return;
    const P top={x0+f.top.x,level-f.top.y},foot={x0+f.foot.x,level-f.foot.y},d=foot-top,side={d.y,-d.x};
    blaze=norm(cam.ray((top.x+foot.x)*.5f,min(level-6,(top.y+foot.y)*.5f)));
    static std::map<const Fork*,Bolt> made;const Bolt* path;                 // by the bolt itself: two of them may have one seed
    #pragma omp critical(forks)
    path=&made.try_emplace(&f,f.seed,f.forks,f.bow,atan2f(f.top.x-f.foot.x,f.top.y-f.foot.y)).first->second;
    const float come=1+(t-f.at)/.04f,far=afar(top);const V eye=aloft();
    vector<float> lit;
    spark(*path,top,d,f.wide*1.5f,lit,[&](const Bolt::Step& z)->P{
        if(z.from>come)return {};
        const P a=top+side*z.a.x+d*z.a.y,b=top+side*z.b.x+d*z.b.y,m=mix(a,b,.5f);
        const float along=dot(m-top,d)/dot(d,d);                               // it comes out of the cloud, and is a glow in there before it is a line
        const float seen=on*mix(.015f,1.f,ss(-.02f,.24f,along))*cloud.clear(eye,cam.ray(m.x,min(m.y,level-1)),far,c.now);if(seen<.002f)return {};
        if(z.trunk)glow(m,34,34,V{.62f,.36f,.72f}*(.075f*max(seen,.45f*on*ss(-.02f,.10f,along))));
        return{6*seen,1};
    });
    for(size_t n=0;n<lit.size();n++)img[n]+=V{1.f,.78f,1.f}*lit[n];
    glow(mix(top,foot,.55f),260,.62f*len(d),V{.60f,.42f,.70f}*(.07f*on*f.power));
}
// The wide shot stands under the same storm.
void Plate::tempest(){
    if(c.shot!=6||c.t<36||c.gale<=0)return;
    for(const Fork& f:WILD)if(const float on=f.power*burns(f,c.now);on>.004f){
        struckBy=on;struck={c.lamp.x+f.foot.x,c.horizon-f.foot.y};
        V sum;int n=0;
        for(int j=max(0,int((c.horizon-104+oy)*s));j<min(h,int((c.horizon+oy)*s));j++)for(int i=max(0,column(870));i<min(w,column(1050));i++){sum+=img[size_t(j)*w+i];n++;}
        if(n)calm=sum/float(n);
        calm=agreed(calm);
        fork(f,c.now,c.horizon,c.lamp.x);
    }
}
