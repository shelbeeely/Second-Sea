#pragma once
#include "abyss.h"
#include "cetacean.h"
#include "title.h"
#include "lighthouse.h"
#include "sky.h"
#include "sea.h"
#include "weather.h"
// The last shot. The whole world of the film stands in one corked bottle: the
// tower, the sea around it and the city under it, each traced where it stands,
// through real glass and real water. The desk it stands on is ashore. The first
// sea is out in the dark behind the window, and this is the second. Lengths here are centimetres, the bottle
// stands on the y axis and its sea lies at y = 0.
struct Lathe {                                          // a turned solid: radius by height
    static constexpr int N=2048;
    vector<P> at,table;vector<float> bend;float lo,hi,wide=0,steep=0,k;   // table: radius and slope at even heights
    // A natural cubic through the points, so the glass has no creases to split
    // an image on. x is the height, y the radius.
    explicit Lathe(vector<P> p):at(p),bend(p.size()),lo(p.front().x),hi(p.back().x){
        const int n=int(at.size());vector<float> u(n);
        for(int i=1;i+1<n;i++){
            const float g=(at[i].x-at[i-1].x)/(at[i+1].x-at[i-1].x),q=g*bend[i-1]+2;bend[i]=(g-1)/q;
            u[i]=(6*((at[i+1].y-at[i].y)/(at[i+1].x-at[i].x)-(at[i].y-at[i-1].y)/(at[i].x-at[i-1].x))/(at[i+1].x-at[i-1].x)-g*u[i-1])/q;
        }
        for(int i=n-2;i>=0;i--)bend[i]=i?bend[i]*bend[i+1]+u[i]:0;
        for(P q:at)wide=max(wide,q.y);
        table.resize(N+2);k=N/(hi-lo);
        for(int i=0;i<N+2;i++){float s;const float R=spline(lo+i/k,s);table[i]={R,s};steep=max(steep,abs(s));}
    }
    float r(float y,float& slope)const{
        const float x=clamp((y-lo)*k,0.f,float(N));const int i=int(x);const P q=table[i]*(1-(x-i))+table[i+1]*(x-i);slope=q.y;return q.x;}
    float spline(float y,float& slope)const{
        y=clamp(y,lo,hi);size_t i=1;while(i+1<at.size()&&at[i].x<y)i++;
        const P a=at[i-1],b=at[i];const float h=b.x-a.x,p=(b.x-y)/h,q=1-p;
        slope=(b.y-a.y)/h+h/6*((3*q*q-1)*bend[i]-(3*p*p-1)*bend[i-1]);
        return p*a.y+q*b.y+h*h/6*((p*p*p-p)*bend[i-1]+(q*q*q-q)*bend[i]);
    }
    // First crossing of the wall, `in` below its surface, from either side.
    float hit(V o,V d,float in,float from,V& n)const{
        const float A=d.x*d.x+d.z*d.z,B=o.x*d.x+o.z*d.z,C=o.x*o.x+o.z*o.z-sq(wide-in+.2f),D=B*B-A*C;if(D<=0)return -1;
        float a=(-B-sqrtf(D))/A,b=(-B+sqrtf(D))/A;
        if(abs(d.y)>1e-6f){float u=(lo-o.y)/d.y,v=(hi-o.y)/d.y;a=max(a,min(u,v));b=min(b,max(u,v));}
        a=max(a,from);if(b<=a)return -1;
        auto f=[&](float t){const V p=o+d*t;float s;const float R=r(p.y,s);return sqrtf(p.x*p.x+p.z*p.z)-R+in*sqrtf(1+s*s);};
        auto root=[&](float x,float y,bool out){
            for(int k=0;k<12;k++){const float m=(x+y)/2;((f(m)>0)==out?x:y)=m;}
            const float t=(x+y)/2;const V p=o+d*t;float s;r(p.y,s);const float l=sqrtf(p.x*p.x+p.z*p.z)+1e-6f;n=norm(V{p.x/l,-s,p.z/l});return t;
        };
        const int N=36;float t0=a,f0=f(a),t1=a,f1=f0;
        for(int i=1;i<=N;i++){
            const float t2=mix(a,b,i/float(N)),f2=f(t2);
            // A graze can come and go inside one step. Look for it where the gap closes and opens again.
            if((f1>0)==(f2>0)&&(f0>0)==(f1>0)&&i>1&&abs(f1)<=abs(f0)&&abs(f1)<=abs(f2)&&abs(f1)<.6f){
                float x=t0,y=t2;for(int k=0;k<14;k++){const float u=mix(x,y,.382f),v=mix(x,y,.618f);if(abs(f(u))<abs(f(v))&&(f(u)>0)==(f1>0))y=v;else x=u;}
                const float m=(x+y)/2;if((f(m)>0)!=(f0>0))return root(t0,m,f0>0);
            }
            if((f1>0)!=(f2>0))return root(t1,t2,f1>0);
            t0=t1;f0=f1;t1=t2;f1=f2;
        }
        return -1;
    }
};
inline const Lathe GLASS({{-9.2f,7.0f},{-8.9f,7.9f},{-8.2f,8.55f},{-6,8.95f},{-2,9.1f},{2,9.1f},{5,8.85f},{7.2f,8.05f},{9.0f,6.6f},{10.4f,5.05f},{11.6f,4.15f},{12.8f,3.85f},{15.0f,3.8f},{15.35f,4.0f},{15.7f,4.25f},{16.1f,4.25f},{16.4f,4.0f}});
inline const Lathe STAND({{-13.0f,11.9f},{-12.6f,12.2f},{-12.0f,12.2f},{-11.6f,11.7f},{-11.35f,11.0f},{-11.0f,10.75f},{-10.6f,11.0f},{-10.1f,11.2f},{-9.6f,10.9f},{-9.3f,10.3f}});
inline const Lathe CORK({{12.9f,3.35f},{14.0f,3.39f},{15.0f,3.42f},{16.4f,3.62f},{18.6f,3.88f},{18.95f,3.75f}});
constexpr float WALL=.36f,FLOOR=-8.75f,DESK=-13;
inline bool refract(V d,V n,float eta,V& out){           // n faces the ray; eta is from over to
    const float c=-dot(d,n),k=1-eta*eta*(1-c*c);if(k<0)return false;out=norm(d*eta+n*(eta*c-sqrtf(k)));return true;}
inline float fresnel(float c,float a,float b){
    c=clamp(c);const float s=a/b*sqrtf(max(0.f,1-c*c));if(s>=1)return 1;const float t=sqrtf(1-s*s);
    const float p=(a*c-b*t)/(a*c+b*t),q=(a*t-b*c)/(a*t+b*c);return .5f*(p*p+q*q);}

void Plate::scene(){sky();mirror();shaft(false);water();lighthouse();}
// The second sea, in depth order. The last shot draws it again, held, for as
// long as it is what the glass has round it.
void Plate::split(){
    scene();birds();shaft(true);glare();
    skyline();behind.build(img,w,h,s,8);
    for(const Whale& a:c.whales)whale(a);                        // behind the rock, and behind the bathysphere
    drowned();
    shoal({1500-60*(c.t-52),c.line+330},74,90,81,V{.03f,.20f,.13f},-1);
    hoist();
    curtain();snow(800,.75f);meniscus();
}
struct Bottle {
    const Cut& c;const float t;const Pull& L;
    Scene coast,streets;Rig night,deep,city;Murk murk;
    // The tower and the city stand at two scales, as they do in the film. Both
    // settle in the first two seconds, while the lens is still close.
    const float KT,KC;const V T,C;                         // the lamp, and the middle of the city
    // What the walls bend. They come into the picture as clear as air.
    const float GL,WA;
    const Dive dive;                                       // the bathysphere
    const Pyramid* live=nullptr;                           // the last frame's sea, still running
    // What is beyond the window: the real sea on a clear night, drawn once a
    // process. The moon stays behind the cloud, and only its path is seen.
    struct Outside {Pyramid far;float level;};
    static const Outside& outside(const std::string& cache){
        static const Outside view=[&]{
            Plate p(866,960,cache);const float moon=p.c.radius;p.rig.lamp=0;p.c.city=0;p.c.radius=0;p.sky();p.mirror();p.c.radius=moon;p.water();
            Outside o;o.level=p.c.horizon;o.far.build(p.img,p.w,p.h,p.s,8);return o;}();
        return view;
    }
    const Outside& beyond;
    // Whales, drawn as the film draws them and hung as cards that swim round
    // inside the glass.
    struct Card {Pyramid ink,shape;P at;};
    Card card[2];
    const float away,clear,veil;                                  // the room come up; the colour of the glass; how far its night hides the room
    Bottle(Plate& p):c(p.c),t(p.c.t),L(p.c.pull),KT(L.KT),KC(L.KC),T(L.kept),C(L.town),GL(mix(1.f,1.5f,L.glass)),WA(mix(1.f,1.333f,L.water)),dive(p.dive.turned(L.yaw)),beyond(outside(p.cache)),
        away(L.shown),clear(L.glass),veil(mix(1.f,.42f,away)){
        const World& W=world();const float yaw=L.yaw;
        auto put=[&](const Mesh& m,V at={},float turn=0){const float s=sinf(yaw),k=cosf(yaw);coast.all.push_back(Instance::turned(m,{at.x*k+at.z*s,at.y,at.z*k-at.x*s},yaw+turn));};
        const V e=L.eye-T;
        put(W.tower);put(W.rock);put(W.lens,{},(c.t-6.75f)/.75f*PI/3+atan2f(e.x,e.z)*ss(44,46,L.clock)-yaw);
        put(W.doorL,World::GATE+V{-31,0,World::GATE_Z-9});put(W.doorR,World::GATE+V{31,0,World::GATE_Z-9});
        coast.all.push_back(dive.stand(W.pod));put(W.line);put(sights().gauge);
        streets.all.push_back(Instance::turned(town().city));
        // The tall ranks of the skyline, gathered in behind the bell. Their
        // feet go down into the silt, so they stop short of the surface.
        const float k1=Pull::KC1;
        auto rank=[&](float x,float z,float drop,float turn){streets.all.push_back(Instance::turned(town().spire,V{(x-2.3f)/k1+Pull::HEART.x,-drop,(z-.2f)/k1+Pull::HEART.y},turn));};
        rank(6.1f,-3.4f,150,0);rank(.1f,-6.0f,95,1.9f);rank(3.4f,-6.6f,210,3.6f);rank(-6.6f,1.6f,330,.8f);rank(7.4f,.6f,360,2.6f);rank(-3.6f,3.9f,470,4.4f);
        sights().put(streets.all,c.t,true);
        Rig& g=night;g.seconds=t;g.lamp=c.power;g.gate=1;g.berth=c.berth;g.city=1;g.dry=true;g.dir=norm(V{.62f,.60f,.35f});g.key=V{.40f,.55f,.66f}*1.8f;g.zenith={.030f,.055f,.075f};g.skyline={.085f,.140f,.165f};g.ground={.010f,.050f,.045f};
        Rig& u=deep;u=g;u.under=true;u.lamp=0;u.dir=norm(V{.25f,.95f,.30f});u.key=V{.16f,.62f,.72f}*1.5f;u.zenith=V{.030f,.150f,.180f};u.ground=V{.016f,.420f,.230f};
        Rig& k=city;k.under=true;k.dir={0,1,0};k.key={};k.zenith=V{.006f,.030f,.040f};k.ground=V{.006f,.120f,.055f};k.city=1.9f;k.seconds=t;
        murk={1.f/1150,1.75f,t,680.f,0};
        for(int i=0;i<2&&i<int(c.whales.size());i++){
            Rorqual a(p,c.whales[i]);a.run(-1e5f,1e5f,1);if(a.W<=0||a.H<=0)continue;
            vector<V> ink(a.ink.size()),on(a.ink.size());
            for(size_t q=0;q<on.size();q++)if(a.depth[q]>-1e5f){ink[q]=a.ink[q];on[q]={1,1,1};}
            card[i].ink.build(ink,a.W,a.H,a.S,7);card[i].shape.build(on,a.W,a.H,a.S,7);card[i].at={a.X0/a.S,a.Y0/a.S};
        }
    }
    // Colour and cover of a card at a point of the frame it was drawn in.
    bool drawn(const Card& k,P q,float blur,V& col,float& a)const{
        if(k.shape.level.empty())return false;
        q=q-k.at;const float w=k.shape.level[0].w/k.shape.s,h=k.shape.level[0].h/k.shape.s,m=1.5f*blur+2;
        if(q.x<-m||q.y<-m||q.x>w+m||q.y>h+m)return false;
        const float edge=ss(-m,0,min({q.x,q.y,w-q.x,h-q.y}));
        a=k.shape.at(q.x,q.y,blur).x*edge;if(a<.02f)return false;
        col=k.ink.at(q.x,q.y,blur)*edge/max(a,.05f);return true;
    }
    // ---- the room
    static V wood(V p,float seed){
        const V q=p+V{seed,seed*1.7f,0};const float warp=fbm3(q*.05f,4)*5;
        const float ring=.5f+.5f*sinf((q.z*1.15f+q.x*.05f+warp)*2.6f),fine=fbm3(V{q.x*.35f,q.y*3,q.z*5.5f},4);
        return mix(V{.050f,.018f,.0085f},V{.150f,.058f,.024f},clamp(.45f*ring+.35f+1.1f*fine));
    }
    // She is out there too, far off. Her flukes come up in the moon's path, stand
    // and slide under. x and y in units of their height, from the water.
    static float flukes(P p){
        const float a=abs(p.x),lobe=a/.74f;if(a>.80f||p.y<-.1f||p.y>1.2f)return 0;
        const float stem=ss(.03f,-.03f,a-.075f-.13f*sq(clamp(1-p.y/.8f)))*ss(.84f,.74f,p.y);
        const float low=.65f+.37f*powf(lobe,.9f)-.11f*sq(sq(lobe)),high=.86f+.22f*powf(lobe,.6f)-.15f*sq(sq(lobe))*lobe-.10f*expf(-sq(p.x/.06f));
        return max(stem,ss(-.05f,.05f,p.y-low)*ss(-.05f,.05f,high-p.y)*ss(1.04f,.94f,lobe));
    }
    // The room is ashore: a plain window with its curtains drawn back, and the night over the sea.
    V window(V o,V d,float soft)const{
        const float z=-62;if(d.z>=-1e-4f)return room(d);const float s=(z-o.z)/d.z;const V p=o+d*s;
        const float X=p.x-15,Y=p.y,HALF=21,LOW=-11,TOP=26,edge=.12f+soft*.07f;
        V wall=V{.0085f,.0080f,.0085f}*(.7f+.5f*ss(-40,40,p.y))+V{.046f,.026f,.011f}*expf(-(sq(p.x+62)+sq(p.y-6))/sq(46));
        wall*=.88f+.12f*ss(.10f,.42f,abs(fract(p.x/7.4f)-.5f));                       // striped paper
        // Heavy curtains, drawn back.
        const float in=abs(X)-HALF-.5f;if(in>-.5f&&in<19){
            const float fold=.5f+.5f*sinf((in*1.9f+.7f*sinf(in*.8f+X*.02f))*(1+.004f*Y)),hang=ss(-.5f,1.5f,in)*ss(18.5f,17,in);
            const float side=X<0?1.f:.55f;wall=mix(wall,V{.030f,.0085f,.0075f}*(side*(.18f+.95f*fold*fold))+V{.004f,.009f,.013f}*(fold*ss(6,0,in)),hang);}
        const float wide=HALF+2.6f-abs(X),tall=min(Y-LOW+2.6f,TOP+2.6f-Y);
        const float frame=ss(-edge,edge,min(wide,tall));if(frame<=0)return wall;
        // Painted wood, warm on the lamp's side and cold from the panes.
        const float inX=HALF-abs(X),inY=min(Y-LOW,TOP-Y),in2=min(inX,inY);
        const V wood=V{.034f,.027f,.020f}*(.55f+.45f*ss(HALF,-HALF,X))+V{.008f,.015f,.020f}*ss(-1.6f,0,in2);
        V view;
        {
            // By the direction it is seen in, so it stays as far off as it is.
            const float a=d.x/-d.z,e=d.y/-d.z,k=1875,stir=e<0?2.2f*field.n(a*260+t*.7f,e*900-t*.9f):0;
            view=beyond.far.at(1284+a*k+stir,beyond.level-e*k,7+soft*9)*.95f;view*=1/(1+2.6f*luma(view));
            const float up=ss(48.25f,48.85f,c.close)*ss(50.25f,49.45f,c.close);
            if(up>0){
                constexpr float AT=.097f,SEA=-.0125f,TALL=.031f;const float down=1-1.02f*up;       // how much of them is still under
                const P q={(a-AT)/TALL,(e-SEA)/TALL};
                const float shape=flukes({q.x-.12f*down*q.y,q.y+down})*ss(-.05f,.05f,q.y+.10f*field.n(a*900+t*2,t*3));view=mix(view,V{.0045f,.0085f,.011f},.95f*shape*(soft<4?1.f:.6f));
                view+=V{.17f,.23f,.26f}*(up*expf(-sq(q.y/.05f)-sq(q.x/.40f))*(.5f+.5f*field.n(a*700-t,e*2000+t*2)));
            }
        }
        // Three panes each way, so the horizon runs clear through the middle row.
        const float across=(2*HALF)/3,high=(TOP-LOW)/3,mx=abs(fract((X+HALF)/across+.5f)-.5f)*across,my=abs(fract((Y-LOW)/high+.5f)-.5f)*high;
        const float bar=max({ss(.6f+edge,.6f-edge,mx),ss(.6f+edge,.6f-edge,my),ss(edge,-edge,in2)});
        view=mix(view,wood*mix(.55f,1.f,ss(.5f,-.5f,in2)),bar);
        // The sill under it takes the light of the panes.
        if(Y<LOW)view+=V{.010f,.019f,.026f}*ss(LOW-2.6f,LOW,Y);
        return mix(wall,view,frame);
    }
    V room(V d)const{
        // Broad lights kept out of frame: a warm shaded lamp to the left, a cool one from the right.
        V c=V{.006f,.0075f,.009f}+V{.02f,.012f,.006f}*ss(-.4f,1,d.y);
        auto panel=[&](V at,V u,V v,V ink){
            const V n=norm(cross(u,v));const float q=dot(d,n);if(abs(q)<1e-4f)return;const float s=dot(at,n)/q;if(s<0)return;
            const V p=d*s-at;const float a=abs(dot(p,u))/dot(u,u),b=abs(dot(p,v))/dot(v,v);c+=ink*(ss(1.15f,.55f,a)*ss(1.10f,.45f,b));};
        panel({-60,mix(4.f,20.f,away),34},{2.7f,0,4.9f},{0,mix(34.f,15.f,away),0},V{1,.60f,.28f}*mix(1.f,1.7f,away));
        panel({58,30,18},{-3,0,8},{0,30,0},V{.35f,.62f,.72f}*.85f);
        return c;
    }
    V around(V o,V d,float soft)const{                    // what a ray sees that leaves the bottle
        if(d.y<-1e-4f){
            const float s=(DESK-o.y)/d.y;const V p=o+d*s;
            if(p.z>-58&&s>0)return desk(p,d,1);
        }
        V c=window(o,d,soft);return d.z<0?c:room(d);
    }
    V lampAt=V{-60,30,40};
    float shadowed(V p,V to)const{                        // soft shadow of the bottle and its stand from the lamp
        const V d=norm(to-p);const float A=d.x*d.x+d.z*d.z,s=-(p.x*d.x+p.z*d.z)/A;if(s<0)return 1;
        const V q=p+d*s;const float r=sqrtf(q.x*q.x+q.z*q.z),y=q.y;
        const float solid=ss(-1.5f,1.5f,r-12)+ss(-10,-8,y),glass=.55f+.45f*ss(-1,2.5f,r-8.6f)+ss(15,19,y)*.45f;return min(1.f,solid)*min(1.f,glass);
    }
    V desk(V p,V d,int depth)const{
        const V n=norm(V{.006f*fbm3(p*.8f,3),1,.006f*fbm3(p*.8f+V{9,0,3},3)});
        const V base=wood({p.x,0,p.z},3);const float r=sqrtf(p.x*p.x+p.z*p.z);
        const V l=lampAt-p;const float l2=dot(l,l);
        V light=V{1,.60f,.29f}*(2900.f/l2*max(0.f,l.y/sqrtf(l2))*shadowed(p,lampAt))+V{.012f,.020f,.024f};
        light+=V{.040f,.30f,.17f}*(1.5f*expf(-max(0.f,r-12)/9))+V{.36f,.22f,.085f}*(.55f*expf(-(sq(p.x-9)+sq(p.z-17))/60));     // light thrown out through the sea
        light*=ss(11.2f,14.5f,r)*.75f+.25f;
        // The full bottle is a lens. It gathers the lamp into a bright cusp on
        // the far side, away from the lamp.
        const float u=p.x*.832f-p.z*.555f,v=p.x*.555f+p.z*.832f,arm=.115f*powf(max(0.f,u-12.5f),1.25f);
        const float cusp=ss(12.4f,14,u)*ss(38,17,u)*(bell((abs(v+.5f*fbm3(V{u*.22f,1,3},2))-arm)/(.32f+.03f*u))+.30f*ss(arm+.8f,arm-.8f,abs(v)));
        light+=V{.62f,.62f,.30f}*(1.15f*cusp);
        V c=base*light;
        const float f=.035f+.55f*powf(1-max(0.f,-dot(d,n)),5);
        if(depth<2){const V m=d-n*(2*dot(d,n));c+=look(p+V{0,.01f,0},m,depth+1,2.5f)*(f*1.5f);}
        return c;
    }
    // ---- inside the bottle
    float swell(P p,V& n)const{
        auto h=[&](P q){return .055f*field.n(q.x*.9f+t,q.y*1.1f)+.03f*field.n(q.x*2.6f-t,q.y*2.9f+4)+.010f*field.n(q.x*7.5f,q.y*8.5f+t*2);};
        const float e=.05f,a=h(p);n=norm(V{(a-h({p.x+e,p.y}))/e,1,(a-h({p.x,p.y+e}))/e});return a;
    }
    // The path the moon lays on the water: long towards the lens, narrow across it.
    V moonlit(V p,V d,V wave)const{
        const V h=norm(norm(L.moon-p)-d);const P plan=norm(V{L.moon.x-L.eye.x,L.moon.z-L.eye.z,0}).xy();
        const P s={-h.x/h.y-wave.x/wave.y,-h.z/h.y-wave.z/wave.y};const float along=s.x*plan.x+s.y*plan.y,over=s.x*plan.y-s.y*plan.x;
        const float grain=ss(-.5f,.9f,field.n(p.x*9+t*1.3f,p.z*5)+.6f*field.n(p.x*21,p.z*11-t*2.1f));
        return V{.80f,.92f,1}*(.55f*expf(-sq(along/.75f)-sq(over/.16f))*(.25f+1.3f*grain));
    }
    V fogged(V o,V d,float far,V behind,uint32_t seed,float thin)const{   // cloud, moonlight and the beam in the air under the cork
        const int N=14;const float step=far/N;V sum;float left=1;const V lamp=T;
        const V beam=norm(V{sinf(c.turn),-.02f,cosf(c.turn)});
        for(int i=0;i<N;i++){
            const V p=o+d*((i+rnd(seed+i))*step);
            const float deck=ss(5.4f,8.6f,p.y)*ss(13.2f,10.f,p.y);
            const float n=deck>0?fbm3(V{p.x*.42f+3,p.y*.85f-1,p.z*.42f},4)+.42f*fbm3(p*1.5f+V{4,0,7},3):0;
            const float rho=deck*ss(.02f,.55f,n+.16f)*.62f+.006f+.022f*expf(-max(0.f,p.y)/.8f);
            const V toMoon=L.moon-p,toLamp=lamp-p;const float m2=dot(toMoon,toMoon),l2=dot(toLamp,toLamp);
            V in=V{.34f,.58f,.70f}*(.10f+3.4f/(m2+3.2f))+V{1,.52f,.20f}*(mix(.14f,.45f,away)*c.power/(l2+.8f));
            const V q=p-lamp;for(int side:{1,-1}){const float a=dot(q,beam)*side;if(a>0){const float w=.10f+a*.085f,b=sqrtf(max(0.f,dot(q,q)-a*a));sum+=V{1,.66f,.32f}*(left*step*.26f*c.power*away*expf(-sq(b/w))*ss(0,.4f,a)/(1+a*.16f)*(side>0?1:.35f));}}
            const float k=expf(-rho*step);sum+=in*(left*(1-k)*.62f);left*=k;
        }
        return behind*mix(left,1.f,thin)+sum;
    }
    // She swims round the tower, so her picture is wrapped on a drum inside the glass.
    bool whale(V o,V d,float far,float& at,V& col,float& a)const{
        struct Lane {float r,y,mid,scale;};
        // They come round the edge of the glass once it is in the picture, and
        // slow to a drift.
        const float q=c.close-46;auto late=[&](float from,float to){return sq(1-clamp((c.pull.clock-from)/(to-from)));};
        const Lane lane[2]={{6.6f,-2.75f,.24f+.085f*q-2.5f*late(44.9f,48.9f),1/132.f},{5.2f,-6.05f,-.66f+.11f*q-1.9f*late(45.4f,49.6f),1/132.f}};
        bool any=false;at=far;a=0;
        for(int i=0;i<2;i++){
            const Lane& L=lane[i];
            const float A=d.x*d.x+d.z*d.z,B=o.x*d.x+o.z*d.z,D=B*B-A*(o.x*o.x+o.z*o.z-L.r*L.r);if(D<0)continue;
            for(float s:{(-B-sqrtf(D))/A,(-B+sqrtf(D))/A}){
                if(s<=0||s>=at)continue;
                const V p=o+d*s;if(p.z<0)continue;
                V ink;float on;if(drawn(card[i],{960+(atan2f(p.x,p.z)-L.mid)*L.r/L.scale,408-(p.y-L.y)/L.scale},2,ink,on)){at=s;a=on;col=ink;any=true;}
            }
        }
        return any;
    }
    // The bottle keeps its own night: a dark that pales to the sea, and stars.
    V dusk(V p,V d)const{
        const float up=clamp(p.y/11);
        V sky=mix(V{.075f,.150f,.185f},V{.006f,.018f,.036f},powf(up,.62f));
        // Weather far off, banked behind the tower and lit from the moon's side.
        const float a=atan2f(p.x,-p.z),bank=fbm3(V{a*2.6f,p.y*.62f+3,.7f},5)+.35f*fbm3(V{a*7,p.y*1.9f,4},4);
        sky=sky*(1-.45f*ss(.05f,-.45f,bank))+V{.050f,.098f,.122f}*(ss(-.10f,.55f,bank)*(.55f+.75f*expf(-sq((a-.5f)/.55f)-sq((p.y-7.5f)/4))));
        const P q={atan2f(p.x,p.z)*26,p.y*3.1f};const int i=int(floorf(q.x)),j=int(floorf(q.y));const uint32_t h=hash32(i*7919u+j*104729u+5);
        if(rnd(h)<.34f&&p.y>1.5f){const P o={i+.2f+.6f*rnd(h+1),j+.2f+.6f*rnd(h+2)};const float r=len(P{(q.x-o.x)*.34f,(q.y-o.y)*.32f})/mix(.0075f,.021f,away);sky+=V{.75f,.90f,1}*((.12f+.7f*sq(rnd(h+3)))*(.8f+.2f*sinf(t*3+rnd(h+4)*40))/(1+r*r*r*r)*ss(1.5f,4,p.y));}
        (void)d;return sky;
    }
    V inside(V o,V d,bool wet,uint32_t seed,int depth=0)const{
        V n;const float wall=GLASS.hit(o,d,WALL,2e-3f,n);float far=wall>0?wall:60;
        bool floor=false;if(d.y<0){const float s=(FLOOR-o.y)/d.y;if(s>0&&s<far){far=s;floor=true;}}
        if(o.y+d.y*far>12.8f||o.y>12.8f){                                   // the cork fills the neck
            V m;float slope=0;const float ring=sqrtf(o.x*o.x+o.z*o.z);
            // Pressed home, it touches the glass: such a ray starts on it.
            if(o.y>12.9f&&o.y<16.4f&&ring<CORK.r(o.y,slope)+.10f)return corked(o,d,norm(V{o.x/ring,0,o.z/ring}))*(.72f-.34f*bell((o.y-13.f)/.35f));
            float s=CORK.hit(o,d,0,2e-3f,m);bool plug=s>0&&s<far;if(plug)far=s;
            if(d.y>0){s=(12.9f-o.y)/d.y;const V p=o+d*s;if(s>0&&s<=far+.05f&&p.x*p.x+p.z*p.z<sq(3.3f)){far=s;plug=true;m={0,-1,0};}}
            if(plug){const V p=o+d*far;return corked(p,d,m)*(m.y<-.9f?.55f:.74f-.30f*bell((p.y-13.f)/.35f))+V{.010f,.022f,.024f}*ss(14.2f,12.9f,p.y);}
        }
        float sea=1e9f;V wave={0,1,0};
        if((d.y<0)!=wet&&abs(d.y)>1e-5f){float s=-o.y/d.y;V p=o+d*max(s,0.f);const float h=swell({p.x,p.z},wave);s=(h-o.y)/d.y;if(s>1e-3f&&s<far)sea=s;}
        const float end=min(far,sea);
        // the tower and its rock, in its own frame
        const V to=(o-T)/KT;Hit h;h.t=end/KT;const bool tower=coast.nearest(to,d,h);
        if(!wet){
            V back;float at=end;
            if(tower){Shader sh{coast,night,seed};back=sh.shade(to,d,h);const float pk=max({back.x,back.y,back.z});back*=min(1.f,14/(pk+1e-5f));at=h.t*KT;}
            else if(sea<far){
                const V p=o+d*sea;const float c=-dot(d,wave),f=fresnel(c,1,1.333f);V r=d-wave*(2*dot(d,wave)),in;
                V up=depth<2?inside(p+V{0,.004f,0},r.y<.01f?norm(V{r.x,.01f,r.z}):r,false,seed+91,depth+2):V{.05f,.10f,.12f};
                V down;if(refract(d,wave,1/1.333f,in))down=inside(p-V{0,.004f,0},in,true,seed+37,depth+1);
                back=up*f+down*(1-f);
                const float lx=p.x-T.x,lz=p.z-T.z,rock=sqrtf(lx*lx+lz*lz);back+=V{.42f,.52f,.55f}*(.38f*ss(2.3f,1.5f,rock+.35f*field.n(p.x*3,p.z*3+t))*ss(-.2f,.5f,field.n(p.x*6,p.z*6)));
                back+=moonlit(p,d,wave);
                at=sea;
            }else{const V p=o+d*far;back=out(p,d,n,1.f,seed,depth);back=mix(back,dusk(p,d),veil);}
            // the moon hangs in the clouds
            bool face=false;const V m=L.moon-o;const float b=dot(m,d),q=dot(m,m)-b*b,R=L.disc;
            if(b>0&&b<at&&q<R*R){const V p=(o+d*(b-sqrtf(R*R-q))-L.moon)*(.76f/R);const float crater=.80f+.42f*fbm3(p*2.1f+V{2,5,1},4);back=V{.86f,.95f,1.0f}*(1.25f*crater);face=true;}
            else if(b>0)back+=V{.30f,.50f,.60f}*(.20f/(1+max(0.f,q-R*R)*1.6f))*ss(at,at-1,min(b,at-.0f)-1);
            const V l=T-o;const float lb=dot(l,d);if(lb>0&&lb<at+1.6f){const float q2=dot(l,l)-lb*lb;back+=V{1,.60f,.25f}*(c.power*away*(.034f/(q2+.022f)+.020f/(q2+.5f)));}
            return fogged(o,d,at,back,seed+500,face?.55f:0);           // no cloud puts the moon out
        }
        // under water: streets, whales, then the murk between
        const V co=(o-C)/KC;Hit s;s.t=end/KC;V back;float at=end,through;
        const bool built=streets.nearest(co,d,s);
        if(built&&(!tower||s.t*KC<h.t*KT)){
            Shader sh{streets,city,seed,1};Hit u=s;V c=sh.shade(co,d,u,1);const float pk=max({c.x,c.y,c.z});back=c*min(1.f,2.4f/(pk+1e-5f));at=s.t*KC;
        }else if(tower){Shader sh{coast,deep,seed};back=sh.shade(to,d,h);const float pk=max({back.x,back.y,back.z});back*=min(1.f,14/(pk+1e-5f));at=h.t*KT;}
        else if(sea<far){
            const V p=o+d*sea,m=wave*-1;V r;const float c=dot(d,wave),f=fresnel(c,1.333f,1);
            V mirror=d-wave*(2*dot(d,wave));V up;
            if(depth<3&&f<1&&refract(d,m,1.333f,r))up=inside(p+V{0,.004f,0},r,false,seed+53,depth+1);
            V low=depth<2?inside(p-V{0,.004f,0},mirror,true,seed+71,depth+2):V{.006f,.06f,.045f};
            back=up*(1-f)+low*f;at=sea;
        }else if(floor)back={.004f,.022f,.015f};
        else back=out(o+d*wall,d,n,WA,seed,depth);
        V lamps=dive.light(to,d,at/KT);
        float a;V col;float w;if(whale(o,d,at,w,col,a)){                   // she hides what is behind her, lamps and all
            a=min(1.f,a*1.15f);back=mix(back,col*2.1f+V{.004f,.030f,.024f},a);lamps=mix(lamps,dive.light(to,d,w/KT),a);at=min(at,w);}
        const V glow=murk.along(co,d,at/KC,through,rnd(seed+3));
        // light combed down through the ripples
        const V mid=o+d*(at*.5f);const float comb=ss(-.1f,.9f,field.f(mid.x*60+mid.y*14,mid.z*46+t*9))*ss(-5.5f,-.3f,mid.y);
        return back*through+lamps+glow+V{.020f,.085f,.095f}*(comb*.8f*(1-expf(-at*.16f)));
    }
    // From the inner wall out into the room, through the thickness of the glass.
    V out(V p,V d,V n,float from,uint32_t seed,int depth)const{
        V g;                                                              // n points outward; the ray goes with it
        const float c=dot(d,n),f=fresnel(c,from,GL);
        if(!refract(d,n*-1,from/GL,g))return V{.004f,.02f,.016f};
        V m,q;const float s=GLASS.hit(p,g,0,1e-3f,m);if(s<=0)return V{.01f,.02f,.02f};
        const V e=p+g*s;
        if(!refract(g,m*-1,GL,q)){                                       // held inside by the wall: once round, dimmer
            if(depth<2)return inside(p-n*.02f,norm(d-n*(2*dot(d,n))),from>1.1f,seed+17,depth+2)*.8f;
            return from>1.1f?V{.004f,.055f,.036f}:V{.02f,.035f,.045f};
        }
        return around(e,q,14)*((1-f)*.94f);
    }
    V bottle(V p,V d,V n,uint32_t seed,P off)const{                        // p on the outer wall, looking in
        const float c=-dot(d,n),f=fresnel(c,1,GL);
        const V r=d-n*(2*dot(d,n));V col=around(p,r,6)*f+room(r)*(f*.6f*mix(.25f,1.f,away));
        V g;refract(d,n,1/GL,g);
        V m,z;const float s=GLASS.hit(p,g,WALL,1e-3f,m),s2=GLASS.hit(p,g,0,1e-2f,z);
        const V tint=mix(V{1,1,1},V{.86f,.95f,.93f},clear);
        if(s<0||(s2>0&&s2<s)||(p+g*s).y<FLOOR){                             // only ever in the glass itself
            // The rim of the glass bends the room itself; the foot is a thick
            // slab that fills with light from the streets above it.
            const V e=p+g*(s2>0?s2:1.f);V q,far={.008f,.034f,.032f};
            if(s2>0&&refract(g,z*-1,GL,q))far=around(e,q,10);
            const float low=ss(FLOOR+1.1f,-9.1f,p.y),run=.55f+.45f*sinf(atan2f(p.x,p.z)*9+3*fbm3(p*.6f,2)),lens=bell((p.y+8.86f)/.16f);
            return col+(far*V{.66f,.86f,.80f}+V{.004f,.012f,.012f}+(V{.020f,.150f,.092f}*(.45f+run)+V{.42f,.62f,.34f}*(lens*run*.42f))*low)*(1-f);
        }
        const V q=p+g*s;const bool wet=q.y<0;V in;
        if(!refract(g,m,GL/(wet?WA:1.f),in))return col+V{.018f,.040f,.045f}*(1-f);
        const float f2=fresnel(-dot(g,m),GL,wet?WA:1.f);
        const float real=live&&off.x>-1e8f?L.traced:1;
        V body=real>0?inside(q,in,wet,seed)*real:V{};
        if(real<1){
            // The sea of the last frame, met about where the tower stands.
            // The bathysphere is nearer, so round it the picture bends to its depth
            // and it comes through the glass just where the traced one is.
            const float far=GLASS.hit(q,in,WALL,2e-3f,z),run=min(in.z,-1e-3f);const V pod=T+dive.at*KT;float s=(T.z-q.z)/run;
            if(wet){const float close=max(0.f,(pod.z-q.z)/run);const V e=q+in*close-pod;s=mix(s,close,expf(-(e.x*e.x+e.y*e.y)/sq(150*KT)));}
            s=min(s,far>0?far:1e9f);const V a=q+in*max(s,0.f)-L.eye;
            body+=live->at(L.centre.x-L.F*a.x/a.z+off.x,L.centre.y+L.F*a.y/a.z+off.y,0)*(1-real);
        }
        body=body*tint*(1-f2);
        // the skin of the water climbs the glass
        const float skin=bell((q.y+.02f)/.055f);body=mix(body,V{.10f,.16f,.17f}+V{.10f,.13f,.13f}*(.5f+.5f*field.n(q.x*2,q.z*2)),.75f*skin*clear);
        body=mix(body,body*.35f,bell((q.y+.17f)/.06f)*.8f*clear);
        // breath and drops of condensation under the shoulder
        const float ang=atan2f(p.x,p.z);const float mist=ss(.05f,.65f,fbm3(V{ang*3,p.y*.35f,2},4)+.22f)*ss(3,8,p.y)*ss(15,11,p.y);
        body=mix(body,V{.040f,.060f,.070f},mist*.16f*away);
        return col+body*(1-f);
    }
    V corked(V p,V d,V n)const{
        const float g=fbm3(p*1.9f,4),k=ss(.18f,.42f,fbm3(p*4.2f+V{3,1,2},3));
        return turned(p,d,n,mix(V{.36f,.215f,.115f}*(1+.7f*g),V{.10f,.05f,.025f},k*.7f),.12f,12);
    }
    V turned(V p,V d,V n,V base,float gloss,float power)const{             // stand and cork: plain lit solids
        const V l=lampAt-p;const float l2=dot(l,l);const V u=l/sqrtf(l2);
        V c=base*(V{1,.60f,.29f}*(2900.f/l2*max(0.f,dot(n,u)))+V{.30f,.52f,.60f}*(.10f*max(0.f,dot(n,norm(V{.8f,.5f,.3f}))))+V{.016f,.022f,.026f});
        if(p.y<-9)c+=base*V{.05f,.36f,.20f}*(1.3f*ss(-10.8f,-9.2f,p.y)*max(0.f,.3f+n.y));
        c*=.35f+.65f*ss(DESK-.2f,DESK+1.6f,p.y);
        const V r=d-n*(2*dot(d,n));const float f=.04f+.9f*powf(1-max(0.f,-dot(d,n)),5);
        return c+(room(r)+V{1,.62f,.3f}*(.8f*powf(max(0.f,dot(r,u)),power)))*(f*gloss);
    }
    V look(V o,V d,int depth,float soft,P off={-1e9f,0})const{
        const uint32_t seed=hash32(uint32_t(o.x*4096)^uint32_t(d.x*1e7f)*31u^uint32_t(d.y*1e7f)*131u);
        float best=1e9f;int what=0;V n,m;
        float s=GLASS.hit(o,d,0,1e-3f,m);if(s>0&&s<best){best=s;what=1;n=m;}
        s=STAND.hit(o,d,0,1e-3f,m);if(s>0&&s<best){best=s;what=2;n=m;}
        if(d.y<0){s=(-9.3f-o.y)/d.y;const V p=o+d*s;if(s>0&&s<best&&p.x*p.x+p.z*p.z<sq(10.3f)){best=s;what=2;n={0,1,0};}}
        s=CORK.hit(o,d,0,1e-3f,m);if(s>0&&s<best&&(what!=1||(o+d*s).y>16.2f)){best=s;what=3;n=m;}
        if(d.y<0){s=(18.95f-o.y)/d.y;const V p=o+d*s;if(s>0&&s<best&&p.x*p.x+p.z*p.z<sq(3.75f)){best=s;what=3;n={0,1,0};}}
        if(d.y<0){s=(DESK-o.y)/d.y;const V p=o+d*s;if(s>0&&s<best&&p.z>-58)return desk(p,d,depth);}
        const V p=o+d*best;
        if(what==1)return bottle(p,d,n,seed,off);
        if(what==2)return turned(p,d,n,wood({p.x*1.2f,p.y,p.z*1.2f+p.y*.6f},41)*1.15f,1.1f,60);
        if(what==3)return corked(p,d,n);
        return window(o,d,soft);
    }
};

// Two samples find the edges, six more settle them.
void Plate::bottle(){
    // The sea runs on until the real one, in the glass, has taken its place.
    Pyramid sea;Bottle B(*this);
    if(c.pull.traced<1){Plate last(c.frame,w,cache,true);last.split();sea.build(last.img,w,h,s,2);B.live=&sea;}
    const View v=c.view();const float real=c.pull.traced;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        V sum;float lo=1e9f,hi=0;int n=0;const uint32_t id=hash32(i+j*w);
        for(int q=0;q<9;q++){
            if(q==3&&(hi-lo)<.05f*(hi+.02f))break;
            const float jx=fract(rnd(id)+.7548777f*(q+1)),jy=fract(rnd(id+7)+.5698403f*(q+1));
            V col=B.look(v.eye,v.ray((i+jx)*px,(j+jy)*px),0,0,{(.5f-jx)*px,(.5f-jy)*px});
            const float pk=max({col.x,col.y,col.z});
            if(!(pk<1e6f))continue;
            col*=min(1.f,mix(40.f,9.f,real)/(pk+1e-5f));sum+=col;n++;const float y=sqrtf(luma(col));lo=min(lo,y);hi=max(hi,y);
        }
        img[size_t(j)*w+i]=sum/float(max(1,n));
    }
    // Veiling glare from the lamp, by the size it is seen at.
    const float k=c.lens/(c.pull.eye.z-c.pull.kept.z)*B.KT,panel=(c.t-6.75f)/.75f,on=expf(-sq((fract(panel+.5f)-.5f)*PI/3/.13f));
    const float a=c.power*(.45f+1.5f*on)*real;
    glow(c.lamp,15+30*k,15+30*k,V{1,.68f,.34f}*(.7f*a));
    glow(c.lamp,70+150*k,60+120*k,V{1,.52f,.19f}*(.075f*a));
    glow(c.lamp,220+520*k,3+1.6f*k,V{1,.70f,.40f}*(.09f*a));
}
