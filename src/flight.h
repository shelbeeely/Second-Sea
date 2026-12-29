#pragma once
#include "landmarks.h"
// Flight DF-0301, a Boeing 707. Its tail comes down in three places, and it is the same tail in all of them: it
// floats at the surface (crash.h), it strikes a tunnel of glass beside the Welcome Center when Jack is in the city,
// and long after that it lies against the rocks below Adonis. Ten units are a metre, as everywhere.
struct Flight : Landmarks {
    // ---- the tail, x aft, y up, port side towards z ----------------------
    // Sizes are those of the 707-321B the owner sent, read off at every metre: a cabin of two arcs, taller than it is
    // wide, whose belly rises to the cone while its back stays all but level.
    static constexpr float BREAK=-60,END=126.5f;                       // where the cabin tore off, and the tip of the cone
    struct Ring {float x,top,low,half,mid;};                           // `mid` is the height at which it is widest
    static Ring hull(float x){
        static constexpr Ring k[]={{BREAK,21.8f,-21.8f,18.9f,0},{-36,21.8f,-21.4f,18.9f,0},{-16,21.8f,-20.5f,18.8f,.8f},{4,21.8f,-17.5f,18.5f,2.2f},{24,21.8f,-14.5f,18.2f,3.6f},
            {34,21.7f,-12.4f,16.9f,4.6f},{54,21.4f,-8.2f,14.3f,6.6f},{74,20.9f,-3.6f,10.2f,8.7f},{94,20.4f,1.1f,6.4f,10.8f},{114,19.7f,6,2.8f,12.6f},{123,17.8f,9.5f,1.4f,13.3f},{END,15,12,.4f,13.5f}};
        int i=1;while(i<11&&x>k[i].x)i++;
        const Ring &p=k[i-1],&q=k[i];const float u=clamp((x-p.x)/(q.x-p.x));
        return{x,mix(p.top,q.top,u),mix(p.low,q.low,u),mix(p.half,q.half,u),mix(p.mid,q.mid,u)};
    }
    static V round_(const Ring& h,float a,float in=0){const float s=sinf(a);return{h.x,h.mid+((s>0?h.top-h.mid:h.mid-h.low)-in)*s,(h.half-in)*cosf(a)};}
    // A point of the skin at a height above the middle of the cabin, a little proud of it.
    static V skin(float x,float up,float side,float proud=.12f){
        const Ring h=hull(x);const float s=(up-h.mid)/(up>h.mid?h.top-h.mid:h.mid-h.low);
        return{x,up,side*(h.half*sqrtf(max(.01f,1-s*s))+proud)};
    }
    static constexpr float TIP=72.8f;                                  // half the span of the stabilizers
    // The fin by its height, from the fillet at its root to its cap.
    struct Edge {float y,fore,aft,thick;};
    static constexpr Edge FIN[]={{20.4f,40,113.6f,4.8f},{24,48.4f,114.8f,4.7f},{29,58.1f,115.9f,4.6f},{34,63.7f,117,4.4f},{39,67.7f,118,4.3f},{79,97.2f,126.6f,3.1f},{90.6f,105.8f,129,2.8f}};
    static V onFin(float x,float y,float side){
        int i=1;while(i<6&&y>FIN[i].y)i++;
        const Edge &p=FIN[i-1],&q=FIN[i];const float u=(y-p.y)/(q.y-p.y),f=mix(p.fore,q.fore,u),a=mix(p.aft,q.aft,u),v=clamp((x-f)/(a-f));
        const float deep=v<.34f?mix(.70f,1.f,v/.34f):v<.70f?mix(1.f,.62f,(v-.34f)/.36f):.62f;
        return{x,y,side*(mix(p.thick,q.thick,u)*.5f*deep+.16f)};
    }
    // The livery of Apollo Airways, whose only known aeroplane she is: yellow and blue. In solid.h and crash.h by number.
    enum Paint {WHITE,BLUE,YELLOW,NAVY,PALE_,BARE};
    static constexpr float SINKS=26;                          // seconds of the ride at which it goes under: `sinks` in arrival.json
    enum State {AFLOAT,FALLING,RESTING};                               // RESTING: overgrown, and every lamp is dead
    // Apollo Airways' mark, drawn anew after the owner's picture: an A on a pale disc, from which one long wing sweeps up,
    // white feathers over blue ones. The wing trails aft on both sides, and the letter reads on both.
    static void emblem(Builder& b,int s,uint32_t old){
        const P mid{91,41};const float k=7.6f;                            // the disc and its radius
        auto at=[&](P p,float lift){V q=onFin(mid.x+p.x*k,mid.y+p.y*k,s);q.z+=s*lift;return q;};
        auto face=[&](V a,V c,V d){if(s>0)b.tri(a,c,d);else b.tri(a,d,c);};
        auto ink=[&](Paint c){b.mat=PLATE;b.id=old+4*c;};
        // A feather from its root on the arm of the wing to its tip, broad in the middle and rounded off.
        auto feather=[&](P root,P tip,float w,Paint c,float lift){
            ink(c);const P d=(tip-root)*(1/len(tip-root)),n{-d.y,d.x};const int m=14;
            auto p=[&](int i,float e){const float u=float(i)/m,wide=w*(.55f+.45f*u)*(u>.72f?sqrtf(max(0.f,1-sq((u-.72f)/.28f))):1.f);return at(mix(root,tip,u)+n*(e*wide)+n*(.16f*sinf(PI*u)),lift);};
            for(int i=0;i<m;i++){face(p(i,1),p(i,-1),p(i+1,-1));face(p(i,1),p(i+1,-1),p(i+1,1));}
        };
        auto arm=[](float u){return P{.10f+.50f*u+.75f*u*u,.75f+3.35f*u};};
        static constexpr P TIPS[]={{2.35f,5.95f},{3.15f,5.75f},{3.75f,5.15f},{4.0f,4.40f},{4.0f,3.65f},{3.85f,2.95f},{3.55f,2.25f},{3.10f,1.60f},{2.55f,1.02f},{1.95f,.62f}};
        for(int i=9;i>=0;i--)feather(arm(1-.10f*i),TIPS[i],.35f,i%2?PALE_:BLUE,.02f+.02f*(9-i));
        for(int i=8;i>=0;i--){const P root=arm(.96f-.11f*i);feather(root,mix(root,TIPS[i],.56f),.27f,WHITE,.26f+.02f*(8-i));}
        for(int i=0;i<9;i++)feather(arm(.02f+.105f*i),arm(.17f+.105f*i)+P{.12f,.02f},.20f,PALE_,.48f+.01f*i);          // the front edge
        const int n=40;
        for(int ring=0;ring<2;ring++){ink(ring?PALE_:BLUE);const float r=ring?.90f:1;for(int i=0;i<n;i++)face(at({},.60f+.05f*ring),at({r*cosf(TAU*i/n),r*sinf(TAU*i/n)},.60f+.05f*ring),at({r*cosf(TAU*(i+1)/n),r*sinf(TAU*(i+1)/n)},.60f+.05f*ring));}
        ink(NAVY);
        auto stroke=[&](P a,P c,float w){const P d=(c-a)*(1/len(c-a)),q{-d.y*w,d.x*w};const V x=at(a+q,.72f),y=at(a-q,.72f),z=at(c-q,.72f),t=at(c+q,.72f);face(x,y,z);face(x,z,t);};
        for(float e:{-1.f,1.f}){stroke({e*.42f,-.52f},{0,.60f},e*s>0?.13f:.075f);stroke({e*.42f-.2f,-.54f},{e*.42f+.2f,-.54f},.05f);}
        stroke({-.27f,-.14f},{.27f,-.14f},.055f);
    }
    static void tail(Builder& b,State state){
        const uint32_t old=state==RESTING?2:state==FALLING?1:0;
        auto paint=[&](Paint c){b.mat=PLATE;b.id=old+4*c;};auto metal=[&]{paint(WHITE);};auto dark=[&]{b.mat=IRON;b.id=0;};
        // The skin: bare metal below, white above, and between them the blue of the line along the windows over a line of
        // yellow. Dark inside where it is torn.
        const int n=48;vector<float> at;for(float x=BREAK;x<END;x+=6)at.push_back(x);at.push_back(END);
        // Up each side by height, so that the lines run true: 14 steps of belly, 1 of yellow, 4 of blue, 14 of back.
        auto angle=[](const Ring& h,int k){
            const float y=k<=14?mix(h.low,min(.8f,h.mid),1-cosf(PI/2*k/14)):k==15?2.8f:k<=19?2.8f+1.75f*(k-15):mix(9.8f,h.top,sinf(PI/2*(k-19)/14));
            const float sn=(y-h.mid)/(y>h.mid?h.top-h.mid:h.mid-h.low);return asinf(clamp(sn,-1,1));};
        for(size_t i=1;i<at.size();i++)for(int s:{-1,1})for(int k=0;k<33;k++){
            const Ring p=hull(at[i-1]),q=hull(at[i]);
            auto on=[&](const Ring& h,int j,float in=0){V v=round_(h,angle(h,j),in);v.z*=s;return v;};
            auto normal=[&](const Ring& h,int j){const float f=angle(h,j);const V along=round_(q,f)-round_(p,f),about=round_(h,f+.01f)-round_(h,f-.01f);V v=norm(cross(along,about))*-1;v.z*=s;return v;};
            paint(k<14?BARE:k==14?YELLOW:k<19&&p.x<104?BLUE:WHITE);
            const V a=on(p,k),c=on(p,k+1),d=on(q,k+1),e=on(q,k),na=normal(p,k),nc=normal(p,k+1),nd=normal(q,k+1),ne=normal(q,k);
            if(s>0){b.smoothTri(a,e,d,na,ne,nd);b.smoothTri(a,d,c,na,nd,nc);}else{b.smoothTri(a,d,e,na,nd,ne);b.smoothTri(a,c,d,na,nc,nd);}
            if(q.x<12){dark();const V u=on(p,k,1),v=on(p,k+1,1),w=on(q,k+1,1),x=on(q,k,1);
                if(s>0){b.smoothTri(u,w,x,na*-1,nd*-1,ne*-1);b.smoothTri(u,v,w,na*-1,nc*-1,nd*-1);}else{b.smoothTri(u,x,w,na*-1,ne*-1,nd*-1);b.smoothTri(u,w,v,na*-1,nd*-1,nc*-1);}}
        }
        // Torn tongues of skin, frames and stringers at the break, a floor with the last rows, and the bulkhead behind them.
        for(int j=0;j<n;j++){
            const float a=TAU*j/n,c=TAU*(j+1)/n,l=2+13*sq(rnd(hash32(j*7+301)));const Ring h=hull(BREAK);
            const float bend=(rnd(hash32(j+77))-.35f)*l*.7f,m=(a+c)*.5f;
            const V p=round_(h,a),q=round_(h,c),t=round_(h,m,-bend)-V{l,0,0};
            metal();b.tri(p,t,q);b.tri(p,q,t);
            if(j%4==0){dark();b.tube({round_(h,a,1.6f)+V{24,0,0},round_(h,a,1.6f)-V{6*rnd(j+9),0,0}},.5f,.4f,5);}
        }
        dark();for(float x:{BREAK+1,BREAK+11,BREAK+21}){vector<V> p;for(int j=0;j<=32;j++)p.push_back(round_(hull(x),TAU*j/32,1.6f));b.tube(p,.7f,.7f,6);}
        b.quad({BREAK-3,-6,-17},{BREAK-3,-6,17},{12,-6,17},{12,-6,-17});
        b.quad({12,-6,-17},{12,-6,17},{BREAK-3,-6,17},{BREAK-3,-6,-17});
        for(int k=0;k<32;k++)b.tri({11,0,0},round_(hull(11),TAU*(k+1)/32,1),round_(hull(11),TAU*k/32,1));
        b.mat=STONE;b.id=0;for(int row=0;row<4;row++)for(int s:{-1,1})for(int k=0;k<3;k++){     // three and three, 86 cm apart
            const float x=BREAK+5+8.6f*row,z=s*(4.8f+4.7f*k);b.box(x,x+4.4f,-3,-1.6f,z-2.1f,z+2.1f,.4f);b.box(x+4,x+5.4f,-3,5.2f,z-2.1f,z+2.1f,.5f);}
        // Windows 51 cm apart, and the door at the back by which he gets out again, with its frame.
        for(int s:{-1,1}){
            for(float x=BREAK+4;x<14;x+=5.1f){
                if(x>-33&&x<-17)continue;
                const V o=skin(x,6.4f,s,.05f);dark();
                if(state!=RESTING&&hash32(int(x+90)*2+s)%3==0){b.mat=GLOW;b.id=AMBER;}
                const V up=norm(skin(x,8,s,.05f)-skin(x,4.8f,s,.05f));
                const V c[]={o+up*1.7f+V{-.7f,0,0},o+up*1.7f+V{.7f,0,0},o+up*.9f+V{1.15f,0,0},o-up*.9f+V{1.15f,0,0},o-up*1.7f+V{.7f,0,0},o-up*1.7f+V{-.7f,0,0},o-up*.9f+V{-1.15f,0,0},o+up*.9f+V{-1.15f,0,0}};
                for(int k=1;k<7;k++){b.tri(c[0],c[k],c[k+1]);b.tri(c[0],c[k+1],c[k]);}
            }
            const float x0=-29.5f,x1=-20.9f,lo=-5.8f,hi=12.5f;
            const bool open=s>0&&state!=AFLOAT;
            for(int k=0;k<8;k++){
                const float y=mix(lo,hi,k/8.f),t=mix(lo,hi,(k+1)/8.f);dark();
                for(float x:{x0,x1})b.tube({skin(x,y,s),skin(x,t,s)},.32f,.32f,5);
                if(open){b.quad(skin(x0,y,s,.2f),skin(x1,y,s,.2f),skin(x1,t,s,.2f),skin(x0,t,s,.2f));}
            }
            for(float y:{lo,hi})b.tube({skin(x0,y,s),skin(x1,y,s)},.32f,.32f,5);
        }
        // Fin and stabilizers from edge to edge, by their stations: thickest a third of the way back, with a gap before the
        // rudder and the elevators.
        struct Station {V fore,aft;float thick;Paint ink=WHITE,edge=WHITE,back=WHITE;};
        auto foil=[&](const vector<Station>& s,V out){
            const float cut[]={0,.10f,.34f,.70f,.715f,1},deep[]={0,.78f,1,.62f,.60f,.05f};
            for(size_t i=1;i<s.size();i++)for(int e:{-1,1})for(int k=0;k<5;k++){
                auto p=[&](const Station& q,int j){return mix(q.fore,q.aft,cut[j])+out*(e*deep[j]*q.thick*.5f);};
                if(k==3)dark();else paint(k==0?s[i].edge:k==4?s[i].back:s[i].ink);
                const V a=p(s[i-1],k),c=p(s[i-1],k+1),d=p(s[i],k+1),f=p(s[i],k);b.quad(a,c,d,f);b.quad(f,d,c,a);
            }
        };
        vector<Station> fin;for(size_t i=0;i<std::size(FIN);i++){const Edge& e=FIN[i];const bool cap=i+1==std::size(FIN);fin.push_back({{e.fore,e.y,0},{e.aft,e.y,0},e.thick,cap?YELLOW:WHITE,cap?YELLOW:BLUE,YELLOW});}
        foil(fin,{0,0,1});
        metal();b.tube({{105.2f,92.6f,0},{129.6f,93.2f,0}},1.4f,.3f,8);
        // The rod by which a 707 is known: the antenna on top of the fin, 2.4 m of it, pointing forward.
        b.tube({{110,92.6f,0},{105,92.7f,0},{100,92.8f,0}},1.5f,.95f,10);dark();b.tube({{101,92.8f,0},{81.3f,92.9f,0}},.95f,.4f,8);b.ball({81.3f,92.9f,0},.5f,8);
        for(float e:{-1.f,1.f})foil({{{71.6f,11.6f,e*5},{123.3f,11.6f,e*5},4.6f},{{122.f,17.3f,e*TIP*.95f},{146.2f,17.3f,e*TIP*.95f},2.2f},{{125.2f,17.7f,e*TIP},{147,17.7f,e*TIP},1.8f,BLUE,BLUE,BLUE}},{0,1,0});
        // Running lights: red to port, green to starboard, white on the cone.
        if(state!=RESTING){
            const bool city=state==FALLING;
            b.mat=city?GLOW:BEACON;b.id=city?RED:0;b.ball({136,17.7f,TIP+.8f},1.3f,10);b.ball({117,95,0},1.2f,10);
            b.mat=city?GLOW:PILOT;b.id=city?MINT:0;b.ball({136,17.7f,-TIP-.8f},1.3f,10);
            if(city){b.mat=GLOW;b.id=PALE;b.ball({END+.6f,13.5f,0},1.3f,10);}
        }
        // Her number on both sides of the taper, and on the fin the mark of the airline.
        for(int s:{-1,1}){
            Builder w(b.m);w.k=b.k;w.mat=PLATE;w.id=old+4*NAVY;
            const V o=skin(40,14,s,.35f),x=norm(skin(54,14,s,.35f)-skin(26,14,s,.35f))*float(s),y=norm(skin(40,16.5f,s,.35f)-skin(40,11.5f,s,.35f));
            w.O=b.to(o);w.X=b.dir(x);w.Y=b.dir(norm(y-x*dot(x,y)));w.Z=cross(w.X,w.Y);
            write(w,"DF-0301",{},6.4f,.52f,old+4*NAVY,0,false,.20f);
            emblem(b,s,old);
        }
        if(state==RESTING)for(int i=0;i<34;i++){                       // eight years of weed along everything that looks up
            const float u=rnd(hash32(i*5+1)),v=rnd(hash32(i*5+2));
            const V o=i%3==0?mix(V{44,22,0},V{104,90,0},u):i%3==1?mix(V{90,13,i%2?8.f:-8.f},V{132,18,i%2?68.f:-68.f},u):V{mix(BREAK,40.f,u),21.2f,(v-.5f)*9};
            const V keepX=b.X,keepY=b.Y,keepZ=b.Z,keepO=b.O;const V w=b.to(o);b.yaw(0);b.O=w;strand(b,{},-(9+16*v),hash32(i*11),.6f);b.X=keepX;b.Y=keepY;b.Z=keepZ;b.O=keepO;
        }
    }

    // ---- where it goes, in the city's own frame -------------------------
    // The tunnel runs from the foot of the Atrium to a small house in front of it. One bay of it is hit.
    static constexpr V FROM={20,26,-692},TO={20,26,-482};static constexpr float WIDE=1.6f,BAY0=-606,BAY1=-552;
    static constexpr V HIT={20,48,-579};                               // the middle of that bay
    static constexpr V REST={322,19,-706};                             // at last, on the free ground before Adonis
    struct Pose {V x,y,at;};
    static Pose lean(V x,V up,V at){x=norm(x);const V z=norm(cross(x,up));return{x,norm(cross(z,x)),at};}
    // It hangs in the water by its cone, broken end down, as it was last seen from above, and falls faster and faster.
    // `t` runs from when it goes under to when it strikes, in seconds that pass; afterwards it sinks into the wreck of the bay.
    static constexpr float DEEP_=735-48;
    static Pose falling(float t,float strikes){
        const float left=clamp(1-t/strikes),after=max(0.f,t-strikes);
        const float gone=1-sq(clamp(t/strikes)),turn=ss(.45f,0,left);
        const float sway=.16f*sinf(t*.55f)*ss(0,.25f,left),jolt=expf(-2.6f*after)*sinf(21*after)*(after>0?.035f:0);
        const float press=1-expf(-3.2f*after),sag=ss(.3f,3.2f,after);
        const V x=norm(mix(V{.10f+sway,1,.12f},V{-.57f-.10f*sag,.66f+jolt-.15f*sag,.46f+.05f*sag},turn));
        const V up=mix(V{-.35f,.1f,.9f},V{.50f,.80f,-.30f},turn);
        // Down through the open water east of the Welcome Center, where the wide view sees it, and then in a glide to the tunnel.
        const V nose=HIT+V{235*ss(0,.34f,left)-140*ss(.50f,.95f,left)-22*left*ss(.05f,0,left),DEEP_*gone+(1-press)*5+6-9*sag,60*ss(0,.34f,left)}+V{.8f,-.9f,-.5f}*(9*press);
        const V n=norm(x);
        return lean(n,up,nose-n*BREAK);
    }
    static Pose resting(){return lean({-.80f,.30f,.26f},{.10f,.86f,.52f},REST);}
    static Instance placed(const Mesh& m,const Pose& p){Instance i;i.mesh=&m;i.x=p.x;i.y=p.y;i.z=cross(p.x,p.y);i.at=p.at;return i;}

    // ---- what stands there ----------------------------------------------
    static void bay(Builder& b,float z0,float z1,uint32_t seed){gallery(b,{FROM.x,FROM.y,z0},{TO.x,TO.y,z1},seed,WIDE);b.k=1;b.O={};b.yaw(0);}
    static void out(Mesh& m){for(auto& s:m.skin)if(s.mat==GLOW||s.mat==TUBE){s.mat=IRON;s.id=0;}}
    static void house(Builder& b){
        stand(b,{TO.x,TO.z+22},0);solid(b,rect(-23,23,-20,20),-20,74,860);solid(b,rect(-17,17,-14,14),74,80,860);
        b.mat=GLOW;b.id=WARM;for(int k:{-1,0,1})b.box(k*11.f-2,k*11.f+2,34,62,19.6f,20.6f,.2f);
        b.O={};solid(b,{{-8,-690},{48,-690},{48,-704},{-8,-704}},-20,92,861);                     // the porch at the Atrium
    }
    static void rocks(Builder& b){
        b.k=1;b.yaw(0);b.O={};b.mat=BASALT;b.id=71;
        const V g{REST.x,-13,REST.z};
        b.net([&](V p){
            const float n=8*field.f(p.x*1.4f+31,p.y*1.5f+p.z*.7f)+7*field.f(p.z*1.5f+90,p.y*1.3f-p.x*.5f);p=p-g;
            float d=sdf::ellipsoid(p-V{-86,8,-6},{36,46,30})+n;
            d=sdf::blend(d,sdf::ellipsoid(p-V{-48,2,-40},{44,58,24})+n,16);
            d=sdf::blend(d,sdf::ellipsoid(p-V{8,-4,34},{34,22,20})+n,14);
            d=sdf::blend(d,sdf::ellipsoid(p-V{66,-6,-18},{38,30,34})+n,14);
            return sdf::blend(d,sdf::ellipsoid(p-V{0,-14,0},{118,17,58})+n*.6f,12);},
            g+V{-136,-30,-78},g+V{122,70,72},4.f);
        for(int i=0;i<16;i++){const float a=TAU*rnd(hash32(i*3+5)),r=60+44*rnd(hash32(i*3+6));strand(b,g+V{r*cosf(a),4,.5f*r*sinf(a)},-(24+34*rnd(hash32(i+40))),hash32(i*9+4),1.f);}
    }

    Mesh fallen,wreck,ends,north_,south_,southDark,middle,stone,walk;
    Flight(){
        {Builder b(fallen);tail(b,FALLING);}
        {Builder b(wreck);tail(b,RESTING);}
        {Builder b(ends);house(b);}
        {Builder b(north_);bay(b,FROM.z,BAY0,4751);}
        {Builder b(south_);bay(b,BAY1,TO.z,4757);}
        {Builder b(southDark);bay(b,BAY1,TO.z,4757);}
        out(southDark);
        {Builder b(middle);bay(b,BAY0,BAY1,4759);}
        {Builder b(stone);rocks(b);}
        for(Mesh* m:{&fallen,&wreck,&ends,&north_,&south_,&southDark,&middle,&stone})m->build();
        // Where Jack sees it at rest: the next tunnel, from which one looks out over the rocks. Nothing blinds the glass.
        Mesh all;{Builder b(all);gallery(b,{196,46,-522},{336,46,-522},4763,WIDE);}
        for(size_t i=0;i<all.face.size();i++)if(all.skin[i].mat!=TUBE){walk.face.push_back(all.face[i]);walk.skin.push_back(all.skin[i]);}
        walk.build();
    }
    // The bay as it bursts: ribs thrown about, plates of deck and glass that tumble and sink. Drawn anew for each picture.
    static void burst(Mesh& m,float after){
        Builder b(m);
        for(int i=0;i<90;i++){
            auto r=[&](int k){return rnd(hash32(i*13+k));};
            const float slow=1.4f*(1-expf(-after/1.4f)),z=mix(BAY0,BAY1,r(0)),side=r(1)<.5f?-1.f:1.f;
            const V from{HIT.x+side*19*r(2),HIT.y-16+34*r(3),z},go{side*(18+42*r(4))-14,20*r(5)-4,(r(6)-.5f)*46};
            V at=from+go*slow;const float drop=6*(1+r(7))*after*after/(1+.35f*after);at.y=max(-6.f,at.y-drop);
            const float a=6*(r(8)-.5f)*slow*2+r(9)*6,c=5*(r(10)-.5f)*slow*2;
            b.O=at;b.yaw(a);const V y=norm(b.Y+b.X*sinf(c));b.Y=y;b.X=norm(cross(b.Y,b.Z));b.Z=cross(b.X,b.Y);
            const float w=1.5f+5*sq(r(11));
            if(i%3){b.mat=GLASSHOUSE;b.id=814;b.box(-w,w,-w*.7f,w*.7f,-.18f,.18f,.05f);}
            else if(i%2){b.mat=IRON;b.id=0;b.tube({{-w*2.2f,0,0},{0,w*.5f,0},{w*2.2f,0,0}},1.2f,1.f,6);}
            else{b.mat=CONCRETE;b.id=783;b.box(-w*1.4f,w*1.4f,-1.4f,1.4f,-w,w,.3f);}
        }
        // The deck is broken through but still hangs from both ends.
        b.yaw(0);b.O={};b.mat=IRON;b.id=0;
        for(int e:{-1,1})for(int k=0;k<4;k++){const float z=e<0?BAY0:BAY1,x=HIT.x-18+12.f*k;b.tube({{x,26,z},{x+2*e,24-3.f*k,z-e*(9.f+3*k)},{x+5*e,13-4.f*k,z-e*(15.f+4*(k%3))}},1.f,.5f,6);}
        m.build();
    }
    // Everything of it that the city shows `t` seconds after the tail went under. `years`: long afterwards. `settled`: the
    // same night, as soon as it has slid off the tunnel and come to rest, for those who still stand in there.
    void put(vector<Instance>& all,Mesh& pieces,float t,float strikes,bool years,bool settled=false)const{
        all.push_back(Instance::turned(stone));all.push_back(Instance::turned(ends));all.push_back(Instance::turned(north_));
        if(years){all.push_back(Instance::turned(southDark));all.push_back(placed(wreck,resting()));return;}
        const float after=t-strikes;
        const bool lamps=after<.35f||(after>.75f&&after<1.5f);                                // the flooded end fails once, then for good: Jack stands in it, so no strobe
        all.push_back(Instance::turned(lamps?south_:southDark));
        if(after<0)all.push_back(Instance::turned(middle));
        else{pieces={};burst(pieces,after);all.push_back(Instance::turned(pieces));}
        if(settled)all.push_back(Instance::turned(walk));
        if(t>0)all.push_back(placed(fallen,settled?resting():falling(t,strikes)));
    }
};
inline const Flight& flight(){static const Flight f;return f;}
