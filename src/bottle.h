#pragma once
#include "abyss.h"
#include "cetacean.h"
#include "title.h"
#include "lighthouse.h"
#include "sky.h"
#include "seamount.h"
#include "sea.h"
#include "weather.h"
// The last shot. The whole world of the film stands in one corked bottle: the
// tower, the sea around it and the city under it, each traced where it stands,
// through real glass and real water. The desk it stands on is ashore. The first
// sea is out in the dark behind the window, and this is the second. For the shape
// of the bottle, and the lengths, see flask.h.
inline const Flask GLASS{};
// The cap: dark, in steps, reeded round its foot.
inline float cap(V p){
    const float r=sqrtf(p.x*p.x+p.z*p.z);
    auto drum=[&](float R,float lo,float hi){return edge(r-R,max(lo-p.y,p.y-hi),.10f);};
    const float a=drum(2.55f-.035f*(1+cosf(atan2f(p.x,p.z)*32)),Flask::CAP,Flask::CAP+.8f)*.93f;
    return min(min(a,drum(2.25f,Flask::CAP+.5f,Flask::CAP+1.35f)),min(drum(1.85f,Flask::CAP+.5f,Flask::CAP+1.85f),drum(1.3f,Flask::CAP+.5f,FOOT+TALL)));
}
// The plinth it stands on: three low steps of black lacquer.
inline constexpr Tier STEP[3]={{6.75f,5.85f,1.1f,DESK-1,FOOT-1,0,0,.10f},{6.25f,5.35f,1.0f,DESK-1,FOOT-.5f,0,0,.10f},{5.75f,4.85f,.9f,DESK-1,FOOT,0,0,.10f}};
inline float plinth(V p){return min(min(STEP[0].at(p,0),STEP[1].at(p,0)),STEP[2].at(p,0));}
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
    for(int k=int(c.whales.size())-1;k>=0;k--)whale(c.whales[k]);   // behind the rock and the bathysphere, and the near one before the far one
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
    // Whales, drawn as the film draws them and hung as cards in the water.
    struct Card {Pyramid ink,shape;P at;};
    Card card[2];
    const float away,clear,veil;                                  // the room come up; the colour of the glass; how far its night hides the room
    const Hoist rig;const Sign::Light word;const float fine;      // the sign over the water: how it hangs, its light, and how small it is seen
    const float thin;                                             // a pixel, on the glass
    Bottle(Plate& p):c(p.c),t(p.c.t),L(p.c.pull),KT(L.KT),KC(L.KC),T(L.kept),C(L.town),GL(mix(1.f,1.5f,L.glass)),WA(mix(1.f,1.333f,L.water)),beyond(outside(p.cache)),
        away(L.shown),clear(L.glass),veil(mix(1.f,.42f,away)),rig(c.late),
        word(Hoist::night(c,L.moon-L.eye,P{L.moon.x-L.sign.x,L.moon.y}/L.KS-P{0,Hoist::lift(c.late)-Hoist::LOW*L.hung},Hoist::lift(c.late)-Hoist::LOW*L.hung)),
        fine(max(0.f,log2f(3*(L.eye.z-L.sign.z)/(L.F*L.KS*p.s))-.35f)),thin((L.eye.z-Flask::DEEP)/(L.F*p.s)){
        const World& W=world();const float yaw=L.yaw;
        auto put=[&](const Mesh& m,V at={},float turn=0){const float s=sinf(yaw),k=cosf(yaw);coast.all.push_back(Instance::turned(m,{at.x*k+at.z*s,at.y,at.z*k-at.x*s},yaw+turn));};
        const V e=L.eye-T;
        put(W.tower);put(W.rock);put(W.lens,{},(c.t-6.75f)/.75f*PI/3+atan2f(e.x,e.z)*ss(44,46,L.clock)-yaw);
        put(W.doorL,World::GATE+V{-31,0,World::GATE_Z-9});put(W.doorR,World::GATE+V{31,0,World::GATE_Z-9});
        // The bathysphere from the lighthouse lies at its berth in the station by now.
        put(W.line);put(sights().gauge);put(sights().mouth);
        // Whole buildings only, and the tall ranks of the skyline along the back wall
        // and the sides. Their feet go down into the silt, so they stop short of the surface.
        streets.all.push_back(Instance::turned(kept().city));streets.all.push_back(Instance::turned(seamount()));
        auto rank=[&](float x,float z,float drop,float turn){streets.all.push_back(Instance::turned(kept().spire,V{x/Kept::CITY+Kept::MIDDLE.x,-drop,z/Kept::CITY+Kept::MIDDLE.y},turn));};
        rank(3.9f,-2.75f,150,0);rank(.75f,-3.45f,90,1.9f);rank(2.6f,-3.4f,230,3.6f);rank(-.55f,-3.5f,190,.8f);rank(4.45f,-1.5f,330,2.6f);
        sights().put(streets.all,c.t,mix(1.f,Sights::GROWN,ss(45.7f,48.6f,L.clock)));
        Rig& g=night;g.seconds=t;g.lamp=c.power;g.gate=1;g.berth=c.berth;std::copy(c.arch,c.arch+5,g.arch);g.city=1;g.dry=true;g.dir=norm(V{.62f,.60f,.35f});g.key=V{.40f,.55f,.66f}*1.8f;g.zenith={.030f,.055f,.075f};g.skyline={.085f,.140f,.165f};g.ground={.010f,.050f,.045f};
        Rig& u=deep;u=g;u.under=true;u.lamp=0;u.dir=norm(V{.25f,.95f,.30f});u.key=V{.16f,.62f,.72f}*1.5f;u.zenith=V{.030f,.150f,.180f};u.ground=V{.016f,.420f,.230f};
        Rig& k=city;k.under=true;k.dir={0,1,0};k.key={};k.zenith=V{.006f,.030f,.040f};k.ground=V{.006f,.120f,.055f};k.city=1.9f;k.seconds=t;
        murk=Murk{1.f/1500,1.45f,t,680.f,0};murk.lights();
        // The lamps end at the brink of the shelf. Below it only the trenches glow.
        murk.brink=30;murk.deep[0]={{1130,-1080,120},300,2.1f,{.04f,.42f,1.15f}};murk.deep[1]={{-655,-1120,170},190,2.4f,{.03f,.36f,.92f}};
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
    static constexpr float WEST=.042f;                        // how far round to the right the moon's path lies
    // The window looks along the south shore of Long Island, close to Jones Beach
    // (40°35'N 73°30'W). `a` is to the right and `e` up, both by the direction
    // they are seen in: 1 is as far off as they are wide. The eye is 9 m above
    // the sand, so what is at `e` on the ground is 9/-e metres away.
    static float surfline(float a){return -.0095f-.105f*powf(clamp((.262f-a)/.262f),1.7f);}
    // The water tower of 1930, by its height: a brick shaft with long slits on a foot
    // of stone, and a pointed copper roof. It is floodlit. Returns how much of it covers.
    static float tower(P p,V& ink,float edge){
        const float x=abs(p.x);if(x>.16f||p.y<-.1f||p.y>1.06f)return 0;
        const float shaft=min(.066f-x,min(p.y+.05f,.80f-p.y)),foot=min(.092f-x,min(p.y+.05f,.13f-p.y)),head=min(.074f-x,min(p.y-.79f,.845f-p.y));
        const float roof=min((.985f-p.y)*.50f-x,p.y-.84f),pin=min(.0045f-x,min(p.y-.97f,1.04f-p.y));
        const float in=max({shaft,foot,head,roof,pin});
        const float rise=.55f+.9f*expf(-max(0.f,p.y-.1f)/.30f),side=.72f+.28f*ss(-.06f,.06f,-p.x);
        const float slit=max(ss(.0125f+edge*.5f,.0125f-edge*.5f,x),ss(.0085f+edge*.5f,.0085f-edge*.5f,abs(x-.034f)))*ss(.17f,.19f,p.y)*ss(.755f,.735f,p.y);
        ink=V{.235f,.128f,.068f}*(rise*side)*(1-.72f*slit);
        ink=mix(ink,V{.29f,.225f,.145f}*(rise*side),max(ss(-edge,edge,foot),ss(-edge,edge,head)));
        ink=mix(ink,V{.052f,.105f,.088f}*side,ss(-edge,edge,roof));
        if(p.y>.80f&&p.y<.836f&&fract(x/.021f)<.5f&&x<.063f)ink=ink*.45f;                             // louvres under the eaves
        return ss(-edge,edge,in);
    }
    V beach(float a,float e,V sea,float soft)const{
        V view=sea;const float edge=.0011f+soft*.0009f,rim=surfline(a);
        if(e<-.004f){
            // Breakers come in along the curve of the shore, closer together the farther off they are.
            const float out=(e-rim)/-e,along=a*9/-e*.35f,ragged=.055f*field.n(along*1.7f,t*.35f)+.03f*field.n(along*6,t*.6f+9);
            for(int k=0;k<4;k++){
                const float at=.70f*fract((k-t*.13f)/4)+ragged,near=1-at/.72f,fat=(.012f+.05f*near*near)*(.7f+.6f*field.n(along*2.3f+k*7,3));
                view=mix(view,V{.42f,.53f,.56f},clamp(.75f*ss(0,.12f,1-at)*ss(.70f,.52f,at)*ss(-fat,0,out-at)*ss(fat*.55f,0,out-at)*ss(-.30f,.25f,field.n(along*3.1f+k*13,t*.5f)+.28f)));
            }
            const float wash=.045f*sinf(t*.8f)+ragged*.6f;                                              // how far up the sand the last one runs
            const float land=ss(edge/-e,-edge/-e,out-wash);
            V sand=V{.108f,.120f,.114f}*(.92f+.10f*field.f(a*900/(1-e*30),e*5200)+.05f*field.n(a*1500,e*5200)-.30f*ss(-.05f,-.12f,e));
            sand=mix(sand,view*.55f+V{.010f,.014f,.015f},.85f*ss(-.42f,-.05f,out-wash));               // wet, it still holds the sky
            view=mix(view,sand,land);view+=V{.30f,.37f,.39f}*(.55f*expf(-sq((out-wash)/.022f)));
        }
        // The headland, low and dark, and what stands on it.
        const float low=-.0088f+.0052f*ss(.205f,.262f,a)+.0022f*field.n(a*85,4)*ss(.20f,.25f,a);
        view=mix(view,V{.013f,.020f,.021f},ss(-edge,edge,low-e)*ss(-edge,edge,e-rim+.0012f)*ss(.196f,.212f,a));
        constexpr float HIGH=.088f;const P foot={.252f,-.0105f};V ink;
        const float in=tower({(a-foot.x)/HIGH,(e-foot.y)/HIGH},ink,edge/HIGH);
        view+=V{.055f,.030f,.013f}*expf(-sq((a-foot.x)/.022f)-sq((e-foot.y-.018f)/.032f));view=mix(view,ink,in);
        // The boardwalk keeps to the curve, well above the tide, with a lamp every sixty paces.
        auto walk=[](float x){return surfline(x)*1.30f-.0052f;};
        if(a>.085f){
            const float g=walk(a),wide=.05f*-g+.0006f,on=ss(edge,-edge,abs(e-g)-wide);
            view=mix(view,V{.040f,.037f,.032f}*(.8f+.35f*field.n(a*2600,3)),.9f*on);
            view=mix(view,V{.012f,.015f,.016f},.75f*ss(edge,0,abs(e-g+wide+.0005f)));                      // its shadow
        }
        for(int k=0;k<11;k++){
            const float x=.100f+.0172f*k-.00026f*k*k,g=walk(x),up=g-.40f*g,r=.0009f+soft*.0007f+.014f*-g;
            view=mix(view,V{.012f,.015f,.016f},.8f*ss(r,.3f*r,abs(a-x)*1.6f)*ss(-edge,edge,min(e-g,up-e)));
            const float q=sq(a-x)+sq(e-up),pool=sq((a-x)/(.010f+.14f*-g))+sq((e-g)/(.0010f+.055f*-g));
            view+=V{1,.60f,.26f}*(1.10f*expf(-q/sq(r))+.050f*expf(-q/sq(.0070f))+.075f*expf(-pool));
        }
        // Dunes under the window, and the grass on them leaning off the wind.
        const float gust=.35f+.12f*sinf(t*.9f+a*30)+.10f*sinf(t*2.3f+a*71);
        for(int k=2;k>=0;k--){
            const float crest=-.112f+.013f*k+.034f*ss(.02f+.03f*k,.32f,a)+.009f*field.n(a*(11+4*k)+k*9,2),high=.019f-.004f*k;
            if(e>crest+high*1.1f)continue;
            const float v=clamp((e-crest)/high),dens=(330.f+110*k),lean=gust*high*v*v,x=(a+lean*(.7f+.9f*field.n(a*210,k)))*dens,id=floorf(x),mid=fract(x)-.5f-.34f*sinf(id*12.9f)*(1-.6f*v);
            const float tall=(.35f+.65f*fract(sinf(id*78.233f)*43758.5f))*ss(-.35f,.30f,field.n(a*40+k*5,7)+.12f);
            const float x2=x*1.83f+17,id2=floorf(x2),tall2=tall*(.45f+.7f*fract(sinf(id2*41.7f)*9631.7f)),mid2=fract(x2)-.5f-.34f*sinf(id2*7.1f);
            const float blade=e<crest?1.f:max(ss(.36f,.08f,abs(mid)+.30f*v/max(.05f,tall))*ss(0,.10f,tall-v),.8f*ss(.40f,.10f,abs(mid2)+.30f*v/max(.05f,tall2))*ss(0,.10f,tall2-v));
            const V hue=mix(V{.015f,.021f,.021f},V{.043f,.056f,.055f},e<crest?.62f*ss(-.034f,0,e-crest)*(.75f+.35f*field.f(a*420+k*50,e*900)):.40f+.5f*v);
            view=mix(view,hue,blade);
        }
        return view;
    }
    // The room is ashore: a plain window with its curtains drawn back, and the night over the sea.
    V window(V o,V d,float soft)const{
        const float z=-62;if(d.z>=-1e-4f)return room(d);const float s=(z-o.z)/d.z;const V p=o+d*s;
        const float X=p.x-26,Y=p.y,HALF=32,LOW=-10,TOP=26.5f,edge=.12f+soft*.07f;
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
            view=beyond.far.at(1284+(a-WEST)*k+stir,beyond.level-e*k,7+soft*9)*.95f;view*=1/(1+2.6f*luma(view));
            const float up=ss(48.25f,48.85f,c.close)*ss(50.25f,49.45f,c.close);
            if(up>0){
                constexpr float AT=.097f+WEST,SEA=-.0125f,TALL=.031f;const float down=1-1.02f*up;       // how much of them is still under
                const P q={(a-AT)/TALL,(e-SEA)/TALL};
                const float shape=flukes({q.x-.12f*down*q.y,q.y+down})*ss(-.05f,.05f,q.y+.10f*field.n(a*900+t*2,t*3));view=mix(view,V{.0045f,.0085f,.011f},.95f*shape*(soft<4?1.f:.6f));
                view+=V{.17f,.23f,.26f}*(up*expf(-sq(q.y/.05f)-sq(q.x/.40f))*(.5f+.5f*field.n(a*700-t,e*2000+t*2)));
            }
            view=beach(a,e,view,soft);
        }
        // Three rows of panes, so the horizon runs clear through the middle one.
        const float across=(2*HALF)/5,high=(TOP-LOW)/3,mx=abs(fract((X+HALF)/across+.5f)-.5f)*across,my=abs(fract((Y-LOW)/high+.5f)-.5f)*high;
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
    float shadowed(V p,V to)const{                        // soft shadow of the bottle and its plinth from the lamp
        const V d=norm(to-p);const float A=d.x*d.x+d.z*d.z,near=-(p.x*d.x+p.z*d.z)/A;
        if(near<-12||sq(p.x+d.x*near)+sq(p.z+d.z*near)>sq(11))return 1;
        float solid=1,glass=1;
        for(float s=.3f;s<56&&p.y+d.y*s<21.5f;){
            const V q=p+d*s;const float a=min(plinth(q),cap(q)),b=Flask::outer(q),soft=.25f+.085f*s;
            solid=min(solid,ss(-1,1,a/soft));glass=min(glass,mix(.42f,1.f,ss(-1.4f,1,b/soft)));s+=max(.45f,.7f*min(abs(a),abs(b)));
        }
        return solid*glass;
    }
    V desk(V p,V d,int depth)const{
        const V n=norm(V{.006f*fbm3(p*.8f,3),1,.006f*fbm3(p*.8f+V{9,0,3},3)});
        const V base=wood({p.x,0,p.z},3);const float r=12+1.5f*max(0.f,STEP[0].at({p.x,DESK,p.z},0));       // how far from the plinth, counted from 12
        const V l=lampAt-p;const float l2=dot(l,l);
        V light=V{1,.60f,.29f}*(2900.f/l2*max(0.f,l.y/sqrtf(l2))*shadowed(p,lampAt))+V{.012f,.020f,.024f};
        light+=V{.040f,.30f,.17f}*(1.5f*expf(-max(0.f,r-12)/9))+V{.36f,.22f,.085f}*(.55f*expf(-(sq(p.x-5)+sq(p.z-10))/26));     // light thrown out through the sea
        light*=ss(11.6f,14.5f,r)*.75f+.25f;
        // Flat panes let the lamp through straight. Its cut corners are lenses, and
        // each rib draws a bright line on the far side, away from the lamp.
        const float u=p.x*.832f-p.z*.555f,v=p.x*.555f+p.z*.832f;float comb=0;
        for(float o:{-4.9f,-4.4f,-3.9f,3.5f,4.0f,4.5f})comb+=bell((v-o*(1+.014f*(u-7))+.16f*fbm3(V{u*.4f,o,3},2))/(.07f+.020f*max(0.f,u-5)))/(1+.05f*max(0.f,u-5));
        const float through=ss(6.5f,8.5f,u)*ss(26,10,u);
        light+=V{.62f,.58f,.30f}*(through*(.55f*comb+.10f*ss(4.8f,3.2f,abs(v))));
        V c=base*light;
        const float f=.035f+.55f*powf(1-max(0.f,-dot(d,n)),5);
        if(depth<2){const V m=d-n*(2*dot(d,n));c+=look(p+V{0,.01f,0},m,depth+1,2.5f)*(f*1.5f);}
        return c;
    }
    // ---- inside the bottle
    float swell(P p,V& n)const{
        auto h=[&](P q){return .026f*field.n(q.x*1.9f+t,q.y*2.3f)+.014f*field.n(q.x*5.4f-t,q.y*6.1f+4)+.005f*field.n(q.x*15.5f,q.y*17.5f+t*2);};
        const float e=.025f,a=h(p);n=norm(V{(a-h({p.x+e,p.y}))/e,1,(a-h({p.x,p.y+e}))/e});return a;
    }
    // The path the moon lays on the water: long towards the lens, narrow across it.
    V moonlit(V p,V d,V wave)const{
        const V h=norm(norm(L.moon-p)-d);const P plan=norm(V{L.moon.x-L.eye.x,L.moon.z-L.eye.z,0}).xy();
        const P s={-h.x/h.y-wave.x/wave.y,-h.z/h.y-wave.z/wave.y};const float along=s.x*plan.x+s.y*plan.y,over=s.x*plan.y-s.y*plan.x;
        const float grain=ss(-.5f,.9f,field.n(p.x*19+t*1.3f,p.z*10)+.6f*field.n(p.x*43,p.z*23-t*2.1f));
        return V{.80f,.92f,1}*(.55f*expf(-sq(along/.75f)-sq(over/.16f))*(.25f+1.3f*grain));
    }
    V fogged(V o,V d,float far,V behind,uint32_t seed,float thin)const{   // cloud, moonlight and the beam in the air under the cork
        const int N=14;const float step=far/N;V sum;float left=1;const V lamp=T;
        const V beam=norm(V{sinf(c.turn),-.02f,cosf(c.turn)});
        for(int i=0;i<N;i++){
            const V p=o+d*((i+rnd(seed+i))*step);
            const float deck=ss(5.2f,8.8f,p.y)*ss(14.4f,11.6f,p.y);
            const float n=deck>0?fbm3(V{p.x*.75f+3,p.y*1.2f-1,p.z*.75f},4)+.42f*fbm3(p*2.4f+V{4,0,7},3):0;
            const float rho=deck*ss(.02f,.55f,n+.16f)*1.05f+.012f+.040f*expf(-max(0.f,p.y)/.45f);
            const V toMoon=L.moon-p,toLamp=lamp-p;const float m2=dot(toMoon,toMoon),l2=dot(toLamp,toLamp);
            V in=V{.34f,.58f,.70f}*(.10f+1.1f/(m2+1.0f))+V{1,.52f,.20f}*(mix(.04f,.10f,away)*c.power/(l2+.16f));
            const V q=p-lamp;for(int side:{1,-1}){const float a=dot(q,beam)*side;if(a>0){const float w=.045f+a*.085f,b=sqrtf(max(0.f,dot(q,q)-a*a));sum+=V{1,.66f,.32f}*(left*step*.26f*c.power*away*expf(-sq(b/w))*ss(0,.2f,a)/(1+a*.34f)*(side>0?1:.35f));}}
            const float k=expf(-rho*step);sum+=in*(left*(1-k)*.62f);left*=k;
        }
        return behind*mix(left,1.f,thin)+sum;
    }
    // Each hangs upright across the bottle, as deep in it as she swims.
    bool whale(V o,V d,float far,float& at,V& col,float& a)const{
        bool any=false;at=far;a=0;
        for(int i=0;i<2&&i<int(c.whales.size());i++){
            const V nose=Cut::swims(i,c.late);const float s=(nose.z-o.z)/d.z;if(!(s>0&&s<at))continue;
            const V p=o+d*s-nose;V ink;float on;
            if(drawn(card[i],c.whales[i].nose+P{p.x,-p.y}*Cut::SWIM,2,ink,on)){at=s;a=on;col=ink;any=true;}
        }
        return any;
    }
    // The sign, over the water close behind the front pane: the one that came out of the sea.
    bool letters(V o,V d,float far,float& at,V& col,int depth)const{
        if(abs(d.z)<1e-4f)return false;
        V a=(o-L.sign)*(1/L.KS);const float low=Hoist::LOW*L.hung;a.y-=Hoist::rise(clamp(a.x-d.x*a.z/d.z,-600,600),c.late)-low;
        float miss,near;const Sign& S=sign();const float s=S.trace(a,d,depth?32:56,miss,near);if(s<=0||s*L.KS>=far)return false;
        const V p=a+d*s;const float height=Hoist::lift(c.late)-low;at=s*L.KS;
        col=S.surface(p,d,fine+(depth?1.f:0.f),Hoist::lit(word,c.power,p.x,c.late),true,[&](P q){return rig.film(q);},[&](V q){return expf(-max(0.f,q.y+height)/60)*.8f;});
        return true;
    }
    // The bottle keeps its own night: a dark that pales to the sea, and stars.
    V dusk(V p,V d)const{
        const float up=clamp(p.y/14);
        V sky=mix(V{.075f,.150f,.185f},V{.006f,.018f,.036f},powf(up,.62f));
        // Weather far off, banked behind the tower and lit from the moon's side.
        const float a=atan2f(p.x,-p.z),bank=fbm3(V{a*2.6f,p.y*.62f+3,.7f},5)+.35f*fbm3(V{a*7,p.y*1.9f,4},4);
        sky=sky*(1-.45f*ss(.05f,-.45f,bank))+V{.050f,.098f,.122f}*(ss(-.10f,.55f,bank)*(.55f+.75f*expf(-sq((a-.5f)/.55f)-sq((p.y-7.5f)/4))));
        const P q={atan2f(p.x,p.z)*26,p.y*3.1f};const int i=int(floorf(q.x)),j=int(floorf(q.y));const uint32_t h=hash32(i*7919u+j*104729u+5);
        if(rnd(h)<.34f&&p.y>1.5f){const P o={i+.2f+.6f*rnd(h+1),j+.2f+.6f*rnd(h+2)};const float r=len(P{(q.x-o.x)*.165f,(q.y-o.y)*.32f})/mix(.0075f,.021f,away);sky+=V{.75f,.90f,1}*((.12f+.7f*sq(rnd(h+3)))*(.8f+.2f*sinf(t*3+rnd(h+4)*40))/(1+r*r*r*r)*ss(1.5f,4,p.y));}
        (void)d;return sky;
    }
    V inside(V o,V d,bool wet,uint32_t seed,int depth=0)const{
        V n;const float wall=GLASS.hit(o,d,true,-1,1e-3f,n);float far=wall>0?wall:60;
        bool floor=false;if(d.y<0){const float s=(FLOOR-o.y)/d.y;if(s>0&&s<far){far=s;floor=true;}}
        if(o.y>CORKED-.01f)return corked(o,d,norm(V{o.x,0,o.z}))*(.72f-.34f*bell((o.y-CORKED-.1f)/.3f));   // the cork fills the neck
        if(d.y>0){const float s=(CORKED-o.y)/d.y;if(s<far)return corked(o+d*s,d,{0,-1,0})*.55f+V{.010f,.022f,.024f};}
        float sea=1e9f;V wave={0,1,0};
        if((d.y<0)!=wet&&abs(d.y)>1e-5f){float s=-o.y/d.y;V p=o+d*max(s,0.f);const float h=swell({p.x,p.z},wave);s=(h-o.y)/d.y;if(s>1e-3f&&s<far)sea=s;}
        const float end=min(far,sea);
        // the tower and its rock, in its own frame
        const V to=(o-T)/KT;Hit h;h.t=end/KT;const bool tower=coast.nearest(to,d,h);
        if(!wet){
            V back;float at=end,s;
            if(letters(o,d,tower?h.t*KT:end,s,back,depth))at=s;
            else if(tower){Shader sh{coast,night,seed};back=sh.shade(to,d,h);const float pk=max({back.x,back.y,back.z});back*=min(1.f,14/(pk+1e-5f));at=h.t*KT;}
            else if(sea<far){
                const V p=o+d*sea;const float c=-dot(d,wave),f=fresnel(c,1,1.333f);V r=d-wave*(2*dot(d,wave)),in;
                V up=depth<2?inside(p+V{0,.004f,0},r.y<.01f?norm(V{r.x,.01f,r.z}):r,false,seed+91,depth+2):V{.05f,.10f,.12f};
                V down;if(refract(d,wave,1/1.333f,in))down=inside(p-V{0,.004f,0},in,true,seed+37,depth+1);
                back=up*f+down*(1-f);
                const float lx=p.x-T.x,lz=p.z-T.z,rock=sqrtf(lx*lx+lz*lz);back+=V{.42f,.52f,.55f}*(.38f*ss(1.55f,1.05f,rock+.18f*field.n(p.x*7,p.z*7+t))*ss(-.2f,.5f,field.n(p.x*14,p.z*14)));
                back+=moonlit(p,d,wave);
                at=sea;
            }else{const V p=o+d*far;back=out(p,d,n,1.f,seed,depth);back=mix(back,dusk(p,d),veil);}
            // the moon hangs in the clouds
            bool face=false;const V m=L.moon-o;const float b=dot(m,d),q=dot(m,m)-b*b,R=L.disc;
            if(b>0&&b<at&&q<R*R){const V p=(o+d*(b-sqrtf(R*R-q))-L.moon)*(.76f/R);const float crater=.80f+.42f*fbm3(p*2.1f+V{2,5,1},4);back=V{.86f,.95f,1.0f}*(1.25f*crater);face=true;}
            else if(b>0)back+=V{.30f,.50f,.60f}*(.20f/(1+max(0.f,q-R*R)*6))*ss(at,at-1,min(b,at-.0f)-1);
            const V l=T-o;const float lb=dot(l,d);if(lb>0&&lb<at+.7f){const float q2=dot(l,l)-lb*lb;back+=V{1,.60f,.25f}*(c.power*away*(.0056f/(q2+.0036f)+.0032f/(q2+.08f)));}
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
        float a;V col;float w;if(whale(o,d,at,w,col,a)){                   // she hides what is behind her
            a=min(1.f,a*1.15f);back=mix(back,col*3.f+V{.004f,.030f,.024f},a);at=min(at,w);}
        const V glow=murk.along(co,d,at/KC,through,rnd(seed+3));
        // light combed down through the ripples
        const V mid=o+d*(at*.5f);const float comb=ss(-.1f,.9f,field.f(mid.x*120+mid.y*28,mid.z*92+t*9))*ss(-3.2f,-.2f,mid.y);
        return back*through+glow+V{.020f,.085f,.095f}*(comb*.8f*(1-expf(-at*.34f)));
    }
    // From the inner wall out into the room, through the thickness of the glass.
    V out(V p,V d,V n,float from,uint32_t seed,int depth)const{
        V g;                                                              // n points outward; the ray goes with it
        const float c=dot(d,n),f=fresnel(c,from,GL);
        if(!refract(d,n*-1,from/GL,g))return V{.004f,.02f,.016f};
        V m,q;const float s=GLASS.hit(p,g,false,-1,1e-3f,m);if(s<=0)return V{.01f,.02f,.02f};
        const V e=p+g*s;
        if(!refract(g,m*-1,GL,q)){                                       // held inside by the wall: once round, dimmer. Flat sides would
            if(depth<2)return inside(p-n*.02f,norm(d-n*(2*dot(d,n))),from>1.1f,seed+17,depth+2)*(abs(n.x)>.4f?.13f:.8f);      // show it all twice, so they keep more of it back
            return from>1.1f?V{.004f,.055f,.036f}:V{.02f,.035f,.045f};
        }
        return around(e,q,14)*((1-f)*.94f);
    }
    // ---- gold
    // Leaf on the glass: what the lamp and the dark room leave on it.
    V gilt(V p,V d,V n)const{
        const V l=lampAt-p;const float l2=dot(l,l);const V u=l/sqrtf(l2),r=d-n*(2*dot(d,n));
        return V{1,.68f,.29f}*(V{1,.66f,.36f}*(2900.f/l2*(.30f*max(0.f,dot(n,u))+1.2f*powf(max(0.f,dot(r,u)),7)))+room(r)*.7f+V{.034f,.038f,.038f});}
    float stroke(float d,float half)const{return clamp((half-abs(d))/(1.4f*thin)+.5f)*min(1.f,2*half/thin);}
    // A double line round the front pane, its corners taken back in steps.
    float frame(V p)const{
        const float X=Flask::BODY.side(p.y)-Flask::BODY.cut-.17f,x=abs(p.x),y=abs(p.y-.45f);float d=1e9f;
        for(int i=0;i<3;i++)d=min(d,max(x-X+.36f*i,y-9.25f+.36f*(2-i)));
        return max(stroke(d,.034f),stroke(d+.14f,.015f));
    }
    // The band on the neck, unrolled: dark, a double line along either edge, and in front
    // the owner's badge in gold: a ring of points, a ring of zigzags, scales, and across it
    // a plate with the word over a small skyline. x runs round the neck, y up from its middle.
    bool label(P q,float& leaf)const{
        constexpr float HALF=1.42f,R0=1.10f;const float edge=abs(q.y)-HALF;leaf=0;if(edge>=0)return false;
        leaf=max(stroke(edge+.05f,.026f),stroke(edge+.12f,.010f));
        leaf=max(leaf,badge(q/R0,thin/R0));return true;
    }
    // By the radius of its outer line. `px` is a pixel.
    static float badge(P q,float px){
        auto line=[&](float d,float half){return clamp((half-abs(d))/(1.4f*px)+.5f)*min(1.f,2*half/px);};
        auto fill=[&](float d){return clamp(-d/px+.5f);};
        const float x=abs(q.x),R=len(q),a=atan2f(q.x,q.y);if(R>1.35f)return 0;
        // The plate: its long edges bow a little above, and come to a point below.
        constexpr float W=1.14f;const float high=.29f+.075f*(1-sq(x/W)),low=-.30f-.125f*(1-x/W),plate=max(x-W,max(q.y-high,low-q.y));
        if(plate<0){
            float ink=max(line(plate+.018f,.009f),line(plate+.070f,.021f));if(plate>-.10f)return ink;
            // Rays from behind the skyline, and none of them across the letters.
            const P o={q.x,q.y+.20f};const float ro=len(o),ao=atan2f(o.x,o.y),step=PI/9,off=(ao-step*roundf(ao/step))*ro;
            const float word=letters(q,px);
            const float clearing=ss(.10f,.13f,max(abs(q.x)-.97f,abs(q.y-.052f)-.150f)+.12f);
            ink=line(off,.0075f)*ss(.16f,.20f,ro)*clearing;
            // The skyline: towers with round and square tops.
            static constexpr float T[][4]={{-.62f,.055f,.115f,1},{-.50f,.040f,.150f,0},{-.41f,.034f,.085f,0},{-.25f,.036f,.150f,0},{-.17f,.026f,.175f,1},{-.06f,.022f,.130f,1},{.03f,.034f,.085f,0},{.12f,.032f,.165f,0},{.19f,.024f,.120f,0},{.32f,.050f,.095f,1},{.52f,.115f,.155f,1}};
            for(const auto& k:T){const float w=abs(q.x-k[0])-k[1],top=k[3]>0?len(P{q.x-k[0],max(0.f,q.y+.245f-(k[2]-k[1]))})-k[1]:q.y+.245f-k[2];
                const float d=max(max(w,top),-.245f-q.y);ink=max(ink,k[1]>.1f?max(line(d+.012f,.010f),max(line(d+.045f,.010f),fill(d+.075f))):fill(d));}
            return max(ink,word);
        }
        if(plate<.045f)return line(plate-.030f,.009f);
        if(R>1.03f){                                                    // the points, pushed out where the plate is
            const float step=TAU/22,k=roundf(a/step)*step,r=1.115f+.12f*ss(.45f,.10f,abs(cosf(k)));const P p={r*sinf(k),r*cosf(k)};return fill(len(q-p)-.036f);}
        if(R>.965f)return line(R-1,.009f);
        if(R>.93f)return line(R-.945f,.012f);
        if(R>.70f){                                                     // zigzags: a V and a smaller one in it, over fine rings
            const float step=TAU/24,u=(a/step-floorf(a/step+.5f))*2,v=(R-.71f)/.21f,arm=(abs(u)-v)*.10f;       // it opens outward
            float ink=max(line(arm,.018f),arm<-.030f?line(arm+.050f,.010f):0.f);
            if(arm>.02f)ink=max(ink,line(fract((R-.70f)/.052f)*.052f-.026f,.008f));
            return ink;}
        if(R>.655f)return line(R-.675f,.020f);
        // Scales, row over row.
        float ink=0;constexpr float wide=.26f,rise=.115f;
        for(int k=0;k<4;k++){const float row=floorf((q.y+2)/rise)-k,x0=q.x-(int(row)%2?wide/2:0.f),cx=x0-wide*roundf(x0/wide),r=len(P{cx,q.y+2-row*rise});
            if(r<wide/2+.004f){ink=max({line(r-.125f,.010f),line(r-.085f,.009f),line(r-.045f,.009f)});break;}}
        return ink;
    }
    // BIOSHOCK, in round grotesque capitals.
    static float letters(P q,float px){
        q.y-=.052f;if(abs(q.y)>.16f||abs(q.x)>1.0f)return 0;
        constexpr float H=.125f,T=.026f;float d=1e9f;                       // half the height; half a stroke
        auto bar=[&](float x0,float y0,float x1,float y1){const P u={x1-x0,y1-y0},v={q.x-x0,q.y-y0};const float k=clamp((u.x*v.x+u.y*v.y)/(u.x*u.x+u.y*u.y));d=min(d,len(P{v.x-u.x*k,v.y-u.y*k})-T);};
        auto ring=[&](float x,float y,float r,float open=0){const P v={q.x-x,q.y-y};const float a=abs(atan2f(v.y,v.x));if(a>=open)d=min(d,abs(len(v)-r)-T);
            else d=min(d,len(P{v.x-r*cosf(open),abs(v.y)-r*sinf(open)})-T);};
        auto bow=[&](float x,float y,float r,float side){const P v={(q.x-x)*side,q.y-y};if(v.x>0)d=min(d,abs(len(v)-r)-T);};
        const float h=H-T;
        bar(-.915f,-h,-.915f,h);bar(-.915f,h,-.84f,h);bar(-.915f,.004f,-.83f,.004f);bar(-.915f,-h,-.83f,-h);bow(-.84f,(h+.004f)/2,(h-.004f)/2,1);bow(-.83f,(.004f-h)/2,(h+.004f)/2,1);      // B
        bar(-.70f,-h,-.70f,h);ring(-.50f,0,h+.012f);                                                                                                                                      // I O
        {const float r=h/2;bow(-.245f,r,r,-1);bow(-.245f,-r,r,1);bar(-.245f,h,-.20f,h);bar(-.245f,-h,-.30f,-h);bar(-.248f,0,-.242f,0);}                                                    // S
        bar(-.105f,-h,-.105f,h);bar(.045f,-h,.045f,h);bar(-.105f,0,.045f,0);ring(.245f,0,h+.012f);ring(.535f,0,h+.012f,.85f);                                                              // H O C
        bar(.735f,-h,.735f,h);bar(.735f,-.01f,.875f,h);bar(.775f,.02f,.885f,-h);                                                                                                           // K
        return clamp(-d/px+.5f);
    }
    // ---- the glass itself
    // A ray that has not gone straight through a wall: round in the thick glass of the
    // steps, the ribs and the foot, until it finds a way out or the sea.
    V thick(V at,V d,uint32_t seed,int depth)const{
        V tone={1,1,1},lit;
        for(int k=0;k<5;k++){
            V m,z;const float a=GLASS.hit(at,d,true,1,1e-3f,m),b=GLASS.hit(at,d,false,-1,1e-3f,z,a>0?a:1e9f),s=b>0?b:a;if(s<=0)break;
            // Thick glass over a lit city fills with its light, most of all the foot.
            const V mid=at+d*(s*.5f);lit+=tone*V{.012f,.120f,.070f}*((1-expf(-.05f*s))*ss(-3,FLOOR,mid.y)*(.25f+.75f*ss(FOOT-.3f,FLOOR,mid.y)+.25f*field.n(mid.x*.9f,mid.y*1.6f+mid.z*.4f))*clear);
            at+=d*s;tone=tone*smoke(s);V go;
            if(b>0){
                if(refract(d,z*-1,GL,go)){
                    if(at.y<FOOT+.25f&&go.y<0)return lit+tone*V{.010f,.052f,.034f};
                    return lit+tone*(depth<1?look(at,go,depth+1,10):around(at,go,10));
                }
                d=norm(d-z*(2*dot(d,z)));continue;
            }
            const bool wet=at.y<0;
            if(m.y<-.8f&&wet)return lit+tone*bed(at);
            if(refract(d,m,GL/(wet?WA:1.f),go))return lit+tone*(k<2&&depth<2?inside(at,go,wet,seed+k,depth+1):wet?V{.008f,.075f,.050f}:V{.020f,.040f,.050f});
            d=norm(d-m*(2*dot(d,m)));
        }
        return lit+tone*V{.008f,.034f,.032f};
    }
    V smoke(float s)const{const float a=max(0.f,s-WALL)*clear;return{expf(-.13f*a),expf(-.085f*a),expf(-.09f*a)};}
    // What comes down through the floor from the streets: brightest under the great bell.
    V bed(V p)const{
        const P q=P{p.x,p.z}-P{(World::HEART.x-Kept::MIDDLE.x)*KC,(World::HEART.y-Kept::MIDDLE.y)*KC};
        return V{.012f,.150f,.088f}*(.55f+.5f*field.n(p.x*1.7f,p.z*1.7f))+V{.62f,.50f,.24f}*expf(-dot(q,q)/6);}
    V bottle(V p,V d,V n,uint32_t seed,P off,int depth)const{              // p on the outer wall, looking in
        float leaf=0;
        if(p.y>14.6f&&label({atan2f(p.x,p.z)*Flask::NECK,p.y-Flask::BAND},leaf)){
            const V r=d-n*(2*dot(d,n));const float l2=dot(lampAt-p,lampAt-p);
            return mix(V{.0045f,.0065f,.0095f}*(.6f+2900.f/l2*max(0.f,dot(n,norm(lampAt-p))))+room(r)*.035f,gilt(p,d,n),leaf);
        }
        if(p.z>Flask::DEEP-1&&n.z>.9f&&p.y<10.3f)leaf=frame(p);
        const V gold=leaf>0?gilt(p,d,n)*leaf:V{};if(leaf>.97f)return gold;
        const float c=-dot(d,n),f=fresnel(c,1,GL);
        const V r=d-n*(2*dot(d,n));V col=around(p,r,6)*f+room(r)*(f*.6f*mix(.25f,1.f,away));
        V g;refract(d,n,1/GL,g);
        V m,z;const float s=GLASS.hit(p,g,true,1,1e-3f,m),s2=GLASS.hit(p,g,false,-1,1e-3f,z,s>0?s:1e9f);
        if(s<0||s2>0||(m.y<-.8f&&p.y<0))return (col+thick(p,g,seed,depth)*(1-f))*(1-leaf)+gold;
        const V q=p+g*s;const bool wet=q.y<0;V in;
        if(!refract(g,m,GL/(wet?WA:1.f),in))return (col+thick(p,g,seed,depth)*(1-f))*(1-leaf)+gold;
        const float f2=fresnel(-dot(g,m),GL,wet?WA:1.f);
        const float real=live&&off.x>-1e8f?L.traced:1;
        V body=real>0?inside(q,in,wet,seed)*real:V{};
        if(real<1){
            // The sea of the last frame, met about where the tower stands, and down
            // among the roofs where the names do, or they would show twice.
            const float far=GLASS.hit(q,in,true,-1,1e-3f,z),run=min(in.z,-1e-3f);float s=(T.z-q.z)/run;
            if(wet){const V e=q+in*max(s,0.f)-C;s+=((C.z+KC*mix(mix(-60.f,-430.f,ss(-100,480,e.x/KC)),-240.f,ss(750,980,e.x/KC)))-T.z)/run*ss(700,430,e.y/KC);}
            s=min(s,far>0?far:1e9f);const V a=q+in*max(s,0.f)-L.eye;
            body+=live->at(L.centre.x-L.F*a.x/a.z+off.x,L.centre.y+L.F*a.y/a.z+off.y,0)*(1-real);
        }
        // Clear in front, a little smoky where it is thick and along the cut corners.
        const float corner=ss(.25f,.5f,abs(n.x))*ss(.98f,.85f,abs(n.x))*clear;
        body=body*mix(V{1,1,1},V{.92f,.97f,.96f},clear)*smoke(s)*(1-.22f*corner)*(1-f2);
        // the skin of the water climbs the glass
        const float skin=bell((q.y+.015f)/.036f);body=mix(body,V{.10f,.16f,.17f}+V{.10f,.13f,.13f}*(.5f+.5f*field.n(q.x*2,q.z*2)),.75f*skin*clear);
        body=mix(body,body*.35f,bell((q.y+.11f)/.04f)*.8f*clear);
        // breath and drops of condensation under the shoulder
        const float mist=ss(.05f,.65f,fbm3(V{p.x*.6f,p.y*.5f,p.z*.6f},4)+.16f)*ss(6.4f,10.6f,p.y)*ss(16,12.6f,p.y);
        body=mix(body,V{.040f,.060f,.070f},mist*.14f*away);
        return (col+body*(1-f))*(1-leaf)+gold;
    }
    V corked(V p,V d,V n)const{
        const float g=fbm3(p*1.9f,4),k=ss(.18f,.42f,fbm3(p*4.2f+V{3,1,2},3));
        return turned(p,d,n,mix(V{.36f,.215f,.115f}*(1+.7f*g),V{.10f,.05f,.025f},k*.7f),.12f,12);
    }
    V turned(V p,V d,V n,V base,float gloss,float power)const{             // plinth, cork and cap: plain lit solids
        const V l=lampAt-p;const float l2=dot(l,l);const V u=l/sqrtf(l2);
        V c=base*(V{1,.60f,.29f}*(2900.f/l2*max(0.f,dot(n,u)))+V{.30f,.52f,.60f}*(.10f*max(0.f,dot(n,norm(V{.8f,.5f,.3f}))))+V{.016f,.022f,.026f});
        if(p.y<-9)c+=V{.004f,.030f,.017f}*(ss(FOOT-2,FOOT,p.y)*max(0.f,.25f+n.y));
        c*=.35f+.65f*ss(DESK-.2f,DESK+1.6f,p.y);
        const V r=d-n*(2*dot(d,n));const float f=.04f+.9f*powf(1-max(0.f,-dot(d,n)),5);
        return c+(room(r)+V{1,.62f,.3f}*(.8f*powf(max(0.f,dot(r,u)),power)))*(f*gloss);
    }
    V look(V o,V d,int depth,float soft,P off={-1e9f,0})const{
        const uint32_t seed=hash32(uint32_t(int(o.x*4096))^uint32_t(int(d.x*1e7f))*31u^uint32_t(int(d.y*1e7f))*131u);
        float best=1e9f;int what=0;V n,m;
        float s=GLASS.hit(o,d,false,1,1e-3f,m);if(s>0){best=s;what=1;n=m;}
        // The plinth and the cap, each looked for only by rays that come near it.
        auto solid=[&](auto& f,V lo,V hi,int is){
            float a=1e-3f,b=best;for(auto [q,e,l,h]:{std::array{o.x,d.x,lo.x,hi.x},std::array{o.y,d.y,lo.y,hi.y},std::array{o.z,d.z,lo.z,hi.z}}){
                if(abs(e)<1e-7f){if(q<l||q>h)b=-1;continue;}const float u=(l-q)/e,v=(h-q)/e;a=max(a,min(u,v));b=min(b,max(u,v));}
            if(b>a&&(s=walk(f,o,d,1,a,b+.01f,m))>0&&s<best){best=s;what=is;n=m;}};
        solid(plinth,{-STEP[0].w-.1f,DESK-.01f,-STEP[0].d-.1f},{STEP[0].w+.1f,FOOT+.01f,STEP[0].d+.1f},2);solid(cap,{-2.6f,Flask::CAP-.05f,-2.6f},{2.6f,FOOT+TALL+.05f,2.6f},3);
        if(d.y<0){s=(DESK-o.y)/d.y;const V p=o+d*s;if(s>0&&s<best&&p.z>-58)return desk(p,d,depth);}
        const V p=o+d*best;
        if(what==1)return bottle(p,d,n,seed,off,depth);
        if(what==2)return mix(turned(p,d,n,wood({p.x*1.2f,p.y,p.z*1.2f+p.y*.6f},41)*V{.20f,.17f,.19f},1.5f,90),gilt(p,d,n),n.y<.5f?stroke(p.y-FOOT+.75f,.045f):0.f);
        if(what==3)return mix(turned(p,d,n,V{.013f,.010f,.010f},1.3f,50),gilt(p,d,n),n.y<.5f?max(stroke(p.y-Flask::CAP-.86f,.04f),stroke(p.y-Flask::CAP-1.42f,.035f)):0.f);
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
