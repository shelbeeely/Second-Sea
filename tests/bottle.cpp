#include "bottle.h"
#include <cassert>
#include <cmath>
#include <array>
// The last shot: the glass is a sound solid, the world fits inside it, and the
// lens draws back from the sea to the desk in one move, without a cut, a step
// or a flash.
constexpr float GLASS_AT=45.3f;                            // the walls come into the frame, on the clock that leaves the ride out
constexpr int LATE=RIDE*FPS;                               // the ride comes before all of this
static const Tier& BODY=Flask::BODY;
// Every crossing the tracer reports lies on the wall, from outside and inside, and
// it is the first one: nothing of the bottle stands in the way before it.
static void glass(){
    int met=0,round=0;
    for(int i=0;i<6000;i++){
        const V from={44*rnd(i*7+1)-22,34*rnd(i*7+2)-12,40},to={20*rnd(i*7+3)-10,30*rnd(i*7+4)-11,14*rnd(i*7+5)-7},d=norm(to-from);
        V n;const float s=GLASS.hit(from,d,false,1,1e-3f,n);
        for(float a=20;a<(s<0?70:s-.02f);a+=.35f)assert(Flask::outer(from+d*a)>-.004f);
        if(s<0)continue;
        met++;
        assert(fabsf(Flask::outer(from+d*s))<.01f&&fabsf(dot(n,n)-1)<1e-3f&&dot(n,d)<.05f);
        V m;const V o={3*rnd(i*7+3)-1.5f,18*rnd(i*7+4)-7,2*rnd(i*7+5)-1};const float q=GLASS.hit(o,d,true,-1,1e-3f,m);
        assert(q>0&&fabsf(Flask::inner(o+d*q))<.01f&&dot(m,d)>-.05f);round++;
        for(float a=.1f;a<q-.02f;a+=.35f)assert(Flask::inner(o+d*a)<.004f);
    }
    assert(met>3500&&round==met);
    // A wall of its own thickness all round, and a heavy foot under it.
    float thin=1e9f;for(int i=0;i<20000;i++){const V p={24*rnd(i*3+1)-12,FOOT+(Flask::CAP-FOOT)*rnd(i*3+2),18*rnd(i*3+3)-9};if(fabsf(Flask::inner(p))<.05f)thin=min(thin,-Flask::outer(p));}
    printf("The glass is %.2f cm at its thinnest and %.1f under the floor.\n",thin,FLOOR-FOOT);
    assert(thin>.25f&&FLOOR-FOOT>1.5f);
    // Flat in front and at the sides, cut at the corners, in at the foot, and in three steps to the neck.
    for(float y:{-8.f,0.f,8.f}){
        const float w=BODY.side(y),e=BODY.front(y);
        assert(fabsf(Flask::outer({0,y,e}))<.02f&&fabsf(Flask::outer({w-BODY.cut-.5f,y,e}))<.03f&&fabsf(Flask::outer({w,y,0}))<.02f);
        assert(Flask::outer({w-.3f,y,e-.3f})>.6f);                 // where a square one would have its corner
    }
    assert(BODY.side(-9)<BODY.side(9)-.5f);
    int steps=0;for(float y=9;y<15;y+=.01f)steps+=Flask::outer({0,y,0})<0&&Flask::outer({Flask::NECK+.4f,y,0})<0&&Flask::outer({Flask::NECK+.4f,y+.01f,0})>=0;
    assert(steps==1);for(const Tier* t:{&Flask::ONE,&Flask::TWO,&Flask::THREE})assert(t->w<BODY.w-1.5f&&Flask::outer({t->w-.4f,t->hi-.3f-t->fall*t->w,0})<0);
    // Eleven to thirteen inches of bottle, from the foot of the glass to the top of the cap.
    float top=0;for(float y=Flask::CAP;y<Flask::CAP+4;y+=.01f)if(cap({0,y,0})<0)top=y;
    printf("It stands %.1f inches tall.\n",(top-FOOT)/2.54f);
    assert(top-FOOT>11*2.54f&&top-FOOT<13*2.54f&&top-FOOT>1.35f*2*BODY.w);
    assert(plinth({0,FOOT-.1f,0})<0&&plinth({BODY.w,FOOT-.1f,0})<0&&cap({0,Flask::CAP+.5f,0})<0);
}
// The city has to fit, for as long as the real inside of the glass is seen and
// at every scale it goes through. Nothing of the tower or the sign may stand through the
// wall, no house may be cut by it, and no roof may break the surface.
static void fits(){
    for(int f:{LATE+1108,LATE+1112,LATE+1130,LATE+1150,LATE+1180,LATE+1240,LATE+1334}){
        const Cut now(f);assert(now.pull.traced>0);Plate plate(f,160,"build/cache");const Bottle B(plate);
        float nearest=1e9f,top=-1e9f,roof=-1e9f,house=1e9f,letters=1e9f;
        for(const Instance& i:B.coast.all)for(const Mesh::Face& f:i.mesh->face)for(V q:{f.a,f.a+f.e,f.a+f.f}){
            const V p=(i.out(q)+i.at)*B.KT+B.T;if(p.y<0)continue;
            nearest=min(nearest,Flask::room(p));top=max(top,p.y);
        }
        for(const Instance& i:B.streets.all)for(size_t k=0;k<i.mesh->face.size();k++)for(int e=0;e<3;e++){
            const Mesh::Face& t=i.mesh->face[k];const V q=e==0?t.a:t.a+(e==1?t.e:t.f);
            const V p=(i.grown(q)+i.at)*B.KC+B.C;if(p.y<FLOOR+.2f||i.mesh->skin[k].mat==SEABED)continue;
            roof=max(roof,p.y);house=min(house,Flask::room(p));
        }
        const Sign& s=sign();for(float x:{s.glyph[0].lo.x,s.glyph[8].hi.x})for(float y:{-80.f,80.f})for(float z:{-12.f,12.f})
            letters=min(letters,Flask::room(now.pull.sign+V{x,Hoist::rise(x,now.late)-Hoist::LOW*now.pull.hung+y,z}*now.pull.KS));
        printf("Frame %d: to the glass it is %.2f cm from the tower, %.2f from the sign and %.2f from the houses; the tallest roof stands %.2f under the sea.\n",f,nearest,letters,house,-roof);
        assert(nearest>1&&top>2&&top<CORKED-4&&letters>.3f&&house>.02f);
        assert(roof<(now.pull.traced>.25f?-.25f:-.01f));
    }
}
// All of the city is in it, and to be seen: the four names, the three bridges, the
// colossus and the great bell stand inside the glass, in the picture, and in front of
// whatever could hide them. So does the one sign, over the water.
static void whole(){
    const int f=LATE+1334;const Cut c(f);const View v=c.view();Plate plate(f,160,"build/cache");const Bottle B(plate);
    // How much of what is at these points in the city a lens that sees straight through the glass would see.
    struct Seen {float share,wall;P lo,hi;};
    auto seen=[&](const vector<V>& at){
        Seen s={0,1e9f,{1e9f,1e9f},{-1e9f,-1e9f}};
        for(V q:at){
            const V p=q*B.KC+B.C,d=p-c.pull.eye;const P o=v.project(p);s.wall=min(s.wall,Flask::room(p));
            s.lo={min(s.lo.x,o.x),min(s.lo.y,o.y)};s.hi={max(s.hi.x,o.x),max(s.hi.y,o.y)};
            Hit a,b;a.t=.985f/B.KC;b.t=.985f/B.KT;s.share+=!B.streets.nearest((c.pull.eye-B.C)/B.KC,d,a)&&!B.coast.nearest((c.pull.eye-B.T)/B.KT,d,b);
        }
        s.share/=at.size();return s;};
    auto check=[&](const char* name,const vector<V>& at,float share){
        const Seen s=seen(at);
        printf("%-12s %3.0f%% to be seen, %.2f cm from the glass, %.0f by %.0f px at %.0f,%.0f.\n",name,100*s.share,s.wall,s.hi.x-s.lo.x,s.hi.y-s.lo.y,s.lo.x,s.lo.y);
        assert(s.share>share&&s.wall>.05f);
        // In the flat front pane, between the gold lines.
        const float left=v.project({-BODY.side(-7)+BODY.cut+.24f,-7,BODY.front(-7)}).x,right=v.project({BODY.side(-7)-BODY.cut-.24f,-7,BODY.front(-7)}).x;
        assert(s.lo.x>left&&s.hi.x<right&&s.hi.y<HEIGHT-40);
        return s;};
    vector<Seen> name;
    for(int k=0;k<4;k++){
        const Instance* i=nullptr;for(const Instance& a:B.streets.all)if(a.mesh==&sights().word[k])i=&a;
        assert(i);vector<V> at;                                     // the front of its letters
        for(size_t n=0;n<i->mesh->face.size();n++){const auto& skin=i->mesh->skin[n];if(skin.mat==NEON&&(skin.id/64==0||skin.id/64==Sights::IVORY)&&skin.n[0].z>.8f){const Mesh::Face& q=i->mesh->face[n];at.push_back(i->grown(q.a+(q.e+q.f)*(1/3.f))+i->at+V{0,0,.6f});}}
        assert(at.size()>40);name.push_back(check(Sights::SIGNS[k].text,at,.93f));
    }
    for(int i=0;i<4;i++){assert((i?name[i].hi.x-name[i].lo.x:name[i].hi.y-name[i].lo.y)>36);for(int j=0;j<i;j++)assert(name[i].lo.x>name[j].hi.x||name[j].lo.x>name[i].hi.x);}
    // What a bridge, the colossus and the bell show is their tops; roofs stand before their feet.
    auto bridge=[](V a,V b,float bow,float rise){vector<V> p;const V side=norm(V{a.z-b.z,0,b.x-a.x});for(int i=4;i<=16;i++){const float u=i/20.f,h=4*u*(1-u);p.push_back(mix(a,b,u)+side*(bow*h+9)+V{0,rise*h+2,0});}return p;};
    check("West bridge",bridge({-1000,212,-36},{-570,212,-52},34,92),.6f);check("East bridge",bridge({694,196,-196},{1046,204,-248},30,84),.6f);check("Back bridge",bridge({82,212,-846},{-186,220,-694},-26,76),.5f);
    const V up=World::COLOSSUS+V{0,World::PLINTH,0};check("Colossus",{up+V{0,324,12},up+V{-24,275,8},up+V{24,275,8},up+V{0,260,20},up+V{-19,216,14},up+V{19,216,14},up+V{0,190,16},up+V{0,150,16}},.8f);
    vector<V> bell;for(int i=0;i<9;i++)for(float up:{.5f,.8f,1.1f}){const float a=(i-4)*.3f;bell.push_back(V{World::HEART.x,World::BELL*.2f,World::HEART.y}+V{sinf(a)*cosf(up),sinf(up),cosf(a)*cosf(up)}*(World::BELL*1.12f));}
    check("Great bell",bell,.85f);
    // The sign over the water, clear of the tower and of the gold, with the lighthouse on its left.
    const Sign& s=sign();const float y=Hoist::lift(c.late)-Hoist::LOW;
    const P a=v.project(c.pull.sign+V{s.glyph[0].lo.x,y-74,0}*c.pull.KS),b=v.project(c.pull.sign+V{s.glyph[8].hi.x,y+80,0}*c.pull.KS);
    printf("The sign is %.0f by %.0f px at %.0f,%.0f; the lamp is at %.0f,%.0f.\n",b.x-a.x,a.y-b.y,a.x,b.y,c.lamp.x,c.lamp.y);
    assert(b.x-a.x>200&&a.x>c.lamp.x+12&&a.y<v.project({0,0,BODY.front(0)}).y&&b.x<v.project({BODY.side(1)-BODY.cut-.24f,1,BODY.front(1)}).x);
}
// The last shot opens on the frame that the farewell ends on: the same lamp, the same tower,
// the same moon, the same line of water and the same bell.
static void joins(){
    const Cut a(LATE+1043),b(LATE+1044),c(LATE+1044,true);const Pull& p=b.pull;
    assert(a.shot==6&&b.shot==7&&c.shot==6&&c.held&&!a.held);
    auto near=[](P p,P q,float by){assert(len(p-q)<by);};
    near(a.lamp,c.lamp,2);near(a.moon,c.moon,2);assert(fabsf(a.radius-c.radius)<.5f&&fabsf(a.line-c.line)<2&&fabsf(a.horizon-c.horizon)<1);
    assert(fabsf(a.size/c.size-1)<.01f&&fabsf(a.yaw-c.yaw)<.005f&&fabsf(a.turn-c.turn)<.02f&&fabsf(a.power-c.power)<.02f);
    const V bell={World::HEART.x,300,World::HEART.y};near(a.town.project(bell),c.town.project(bell),2);
    // And the glass is drawn round the same things, in the same places.
    const View v=b.view();near(v.project(p.kept),c.lamp,.5f);near(v.project(p.moon),c.moon,.5f);
    // The city eases on to the plan of the one in the bottle before that is seen.
    int first=LATE+1044;while(Cut(first).pull.traced<=0)first++;
    for(int f=first;f<first+42;f++){const Cut in(f,true),out(f);near(out.view().project(out.pull.town+bell*out.pull.KC),in.town.project(bell),1);near(out.view().project(out.pull.kept),in.lamp,1);}
    assert(p.traced==0&&p.glass==0&&p.water==0&&p.shown==0);          // clear as air, and only the sea in it
}
static void pull(){
    float before=0,ratio=0,wide=1e9f;int closing=0;
    for(int f=LATE+1044;f<COUNT;f++){
        const Cut c(f);const Pull& p=c.pull;assert(c.shot==7);
        // The lens never goes through anything. It is outside the glass from the start.
        assert(p.eye.y<Flask::TOP&&p.eye.y>0&&Flask::outer(p.eye)>4);
        const V e=p.eye-p.kept;const float d=sqrtf(dot(e,e));
        if(f>LATE+1044){const float step=logf(d/before);assert(step>-1e-5f&&step<.05f&&fabsf(step-ratio)<.005f);ratio=step;}
        before=d;
        const View v=c.view();const P l=v.project(p.kept);assert(fabsf(l.x-c.lamp.x)<.6f&&fabsf(l.y-c.lamp.y)<.6f);
        // The walls start beyond the frame and only ever close.
        float left=1e9f,right=-1e9f;const float top=max(0.f,p.eye.y);
        for(int k:{-1,1})for(int e:{-1,1})for(P q:{P{BODY.side(top),BODY.front(top)-BODY.cut},P{BODY.side(top)-BODY.cut,BODY.front(top)}}){const float x=v.project({k*q.x,p.eye.y,e*q.y}).x;left=min(left,x);right=max(right,x);}
        if(f==LATE+1044)assert(left<-60&&right>WIDTH+60);
        assert(right-left<wide+.5f);wide=right-left;if(!closing&&(left>0||right<WIDTH))closing=f;
    }
    assert(fabsf(closing/float(FPS)-RIDE-GLASS_AT)<.15f);                  // score.py: GLASS
    assert(before>90);
    // The held frame: bottle, plinth and cap inside the safe area.
    const Cut last(LATE+1334);const View v=last.view();
    assert(v.project({0,Flask::CAP+2.7f,0}).y>24&&v.project({0,DESK,STEP[0].d}).y<800);
    assert(v.project({-STEP[0].w,DESK,0}).x>300&&v.project({STEP[0].w,DESK,0}).x<WIDTH-300);
    assert(Cut(COUNT-1).fade()==0&&Cut(LATE+1344).fade()==1);
}
static float away(V p,V a,V e,V f){                       // from a point to a triangle
    const V w=p-a;const float A=dot(e,e),B=dot(e,f),C=dot(f,f),d=dot(w,e),q=dot(w,f),D=max(1e-9f,A*C-B*B),s=(C*d-B*q)/D,t=(A*q-B*d)/D;
    if(s>=0&&t>=0&&s+t<=1){const V r=w-e*s-f*t;return sqrtf(dot(r,r));}
    auto side=[&](V o,V u){const V r=p-o-u*clamp(dot(p-o,u)/max(1e-9f,dot(u,u)));return dot(r,r);};
    return sqrtf(min({side(a,e),side(a,f),side(a+e,f-e)}));
}
// The bathysphere is a round ball that travels freely, on no track: no jerk in its way, water
// all round it, and the same place in the running sea as in the bottle.
static void travels(){
    const float R=World::HULL;V was,step,ahead;
    for(int f=960;f<COUNT;f++){
        const Dive d(f/float(FPS));const V go=d.at-was,jerk=go-step;
        if(f>961){const V turn=d.z-ahead;assert(sqrtf(dot(go,go))<9.5f&&sqrtf(dot(jerk,jerk))<.9f&&sqrtf(dot(turn,turn))<.13f&&go.y<.08f);}
        // It hangs free in the water. It drifts a little about its way, stays upright, and heads where it goes.
        const Track::Stand s=track().stand(Dive::gone(d.seconds));const V off=d.at-s.at;
        assert(dot(off,off)<9&&fabsf(dot(d.y,d.z))<1e-3f&&fabsf(dot(d.x,d.y))<1e-3f&&d.y.y>.94f);
        const V along{go.x,0,go.z},nose{d.z.x,0,d.z.z};       // on the level: it keeps more upright than its way is steep
        if(f>1000&&dot(along,along)>1)assert(dot(along,nose)>.97f*sqrtf(dot(along,along)*dot(nose,nose)));
        was=d.at;step=f>960?go:V{};ahead=d.z;
    }
    // There is no track. What it waits on ends inside the lock.
    for(const Mesh::Face& q:world().line.face)assert(q.a.z<World::GATE.z+World::GATE_Z);
    // Round, but for its fittings: hardly a corner of it reaches past the ball.
    int out=0;const auto& hull=world().pod.face;for(const Mesh::Face& q:hull){const float r=sqrtf(dot(q.a,q.a));assert(r<R*1.32f);out+=r>R*1.18f;}
    assert(out<int(hull.size())/4);
    vector<int> at;for(int f=1003;f<COUNT;f+=f<LATE+1043?40:10)at.push_back(f);
    float rock=1e9f,roof=1e9f,wall=1e9f,apart=0;
    #pragma omp parallel for schedule(dynamic,1) reduction(min:rock,roof,wall) reduction(max:apart)
    for(size_t k=0;k<at.size();k++){
        const Cut c(at[k]);const Pull& L=c.pull;const Dive d(c.t),q=d.turned(L.yaw);
        for(const Mesh* m:{&world().rock,&world().tower})if(m==&world().rock||at[k]>1036)for(const Mesh::Face& f:m->face)rock=min(rock,away(d.at,f.a,f.e,f.f));
        if(c.shot<7)continue;
        const V p=L.kept+q.at*L.KT;const P seen=c.view().project(p);
        assert(seen.x>40&&seen.x<WIDTH-40&&seen.y<HEIGHT-40&&R*L.KT*L.F/(L.eye.z-p.z)>6.5f);   // in the picture to the end
        if(L.traced<1){const Cut held(at[k],true);apart=max(apart,len(held.view().project(d.at)-seen));}
        if(L.traced<=0)continue;
        wall=min(wall,Flask::room(p)/L.KT);
        Plate plate(at[k],160,"build/cache");const Bottle B(plate);
        for(const Instance& i:B.streets.all)for(const Mesh::Face& f:i.mesh->face)roof=min(roof,away((p-B.C)/B.KC-i.at,i.grown(f.a),i.grown(f.e),i.grown(f.f))*B.KC/B.KT);
    }
    printf("The bathysphere keeps %.0f from rock, %.0f from the roofs and %.0f from the glass; its hull is %.0f.\n",rock,roof,wall,R);
    assert(rock>1.4f*R&&roof>1.4f*R&&wall>1.4f*R&&apart<1);
}
// It is lit all the way, and there is one of it, while the sea in the picture
// gives way to the sea in the glass. What its lamps add is the difference between
// the frame and the same frame with them out, so nothing else can be taken for them.
// They are amber; what is blue in that difference is its searchlight, and left out.
static void shines(){
    const vector<int> at={LATE+1043,LATE+1082,LATE+1108,LATE+1118,LATE+1126,LATE+1132,LATE+1138,LATE+1144,LATE+1150,LATE+1172,LATE+1220,LATE+1344};
    vector<vector<V>> with(at.size()),without(at.size());
    for(bool lit:{true,false}){
        Dive::lit=lit;
        #pragma omp parallel for schedule(dynamic,1)
        for(size_t k=0;k<at.size();k++){Plate p(at[k],480,"build/cache");if(p.c.shot==7)p.bottle();else p.split();(lit?with:without)[k]=p.img;}
    }
    Dive::lit=true;
    for(size_t k=0;k<at.size();k++){
        const Cut c(at[k]);const Pull& L=c.pull;const Dive d(c.t);P o;float r;
        if(c.shot==7){const V q=L.kept+d.turned(L.yaw).at*L.KT;o=c.view().project(q);r=World::HULL*L.KT*L.F/(L.eye.z-q.z);}
        else{o=c.view().project(d.at);r=World::HULL*c.size;}
        const int w=480;const size_t all=with[k].size();
        auto amber=[&](size_t i){const V q=with[k][i]-without[k][i];return max(0.f,q.x-q.z);};
        // One lone pixel is only an edge somewhere that was sampled again.
        auto add=[&](size_t i){float beside=0;for(size_t n:{i-1,i+1,i-w,i+w})if(n<all)beside=max(beside,amber(n));return min(amber(i),beside*1.5f);};
        // Far off a lamp is less than a pixel, which it hits or misses. All of its light together is steady.
        float most=0,sum=0,light=0;P mid;double wide=0;for(size_t i=0;i<with[k].size();i++){most=max(most,add(i));light+=add(i);}
        for(int pass=0;pass<2;pass++)for(size_t i=0;i<with[k].size();i++){
            const float a=add(i);if(a<.4f*most)continue;
            const P q={(i%w+.5f)*WIDTH/w,(i/w+.5f)*WIDTH/w};
            if(pass==0){sum+=a;mid=mid+q*a;}else wide+=a*sq(len(q-mid/sum));
        }
        const float spread=sqrtf(float(wide/sum)),miss=len(mid/sum-o);
        printf("Frame %d: its lamps add %.2f in all, %.1f px from the plan, spread %.2f of its radius.\n",at[k],light,miss,spread/r);
        // Near the wall the glass shifts it a good way sideways.
        assert(light>.10f&&spread<1.5f*r&&miss<(c.shot==7?r+100:1.6f*r));
    }
}
// The moon lays its path on the water, and none of it stays behind in the sky
// when the far edge of the water comes down.
static void moonlight(){
    for(int f:{LATE+1108,LATE+1120,LATE+1132,LATE+1144}){
        Plate p(f,480,"build/cache",true);p.scene();const float top=p.c.horizon+2,edge=p.c.pull.brink()-6;assert(edge>top+8);
        auto mean=[&](float a,float b){double s=0;int n=0;for(int j=int(top*p.s);j<int(edge*p.s);j++)for(int i=int(a*p.s);i<int(b*p.s);i++){s+=luma(p.img[size_t(j)*p.w+i]);n++;}return float(s/n);};
        const float x=p.c.moon.x,under=mean(x-50,x+50),beside=.5f*(mean(x-260,x-180)+mean(x+180,x+260));
        printf("Frame %d: over the water's edge the moon's side is %.2f of the dark beside it.\n",f,under/beside);
        assert(under<1.25f*beside);
    }
}
static void repeatable(){
    #pragma omp parallel for schedule(dynamic,1)
    for(int k=0;k<5;k++){
        const int f=std::array<int,5>{1046,1088,1154,1200,1334}[k]+LATE;
        Plate a(f,160,"build/cache"),b(f,160,"build/cache");a.bottle();b.bottle();
        for(size_t i=0;i<a.img.size();i++){
            const V p=a.img[i],q=b.img[i];assert(std::isfinite(p.x+p.y+p.z)&&p.x>=0&&p.y>=0&&p.z>=0&&p.x==q.x&&p.y==q.y&&p.z==q.z);
        }
    }
}
// No cut and no flash. From before the join until the glass has closed, every
// step is about as large as the ones beside it, and the picture never brightens.
static void unbroken(){
    constexpr int A=LATE+1038,N=112;vector<vector<V>> near(N);
    #pragma omp parallel for schedule(dynamic,1)
    for(int i=0;i<N;i++){Plate p(A+i,160,"build/cache");if(p.c.shot==7)p.bottle();else p.split();near[i]=p.img;}
    auto tone=[](V p){return sqrtf(min(1.f,luma(p)));};
    vector<float> mean(N),step(N);
    for(int i=0;i<N;i++)for(size_t k=0;k<near[i].size();k++){mean[i]+=tone(near[i][k])/near[i].size();if(i)step[i]+=fabsf(tone(near[i][k])-tone(near[i-1][k]))/near[i].size();}
    float most=0;for(int i=2;i+1<N;i++){assert(step[i]<1.35f*max(step[i-1],step[i+1])+.0005f&&step[i]<1.6f*step[i-1]+.0005f);most=max(most,step[i]);}
    for(int i=1;i<N;i++)assert(mean[i]<1.02f*mean[0]&&fabsf(mean[i]-mean[i-1])<.03f*mean[i]);
    printf("Across the join the picture steps by %.4f, %.4f, %.4f; at most %.4f while the glass closes.\n",step[LATE+1043-A],step[LATE+1044-A],step[LATE+1045-A],most);
}
// Name one or more of the checks to run only those.
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IOLBF,0);
    world();town();sign();cloud.data=readData<V>("build/cache/sky.bin",Cloud::W*Cloud::H);
    const struct {const char* name;void (*run)();} all[]={{"glass",glass},{"fits",fits},{"whole",whole},{"joins",joins},{"pull",pull},{"travels",travels},
        {"moonlight",moonlight},{"shines",shines},{"repeatable",repeatable},{"unbroken",unbroken}};
    for(const auto& q:all){bool on=argc<2;for(int i=1;i<argc;i++)on|=!strcmp(argv[i],q.name);if(on)q.run();}
    puts("The sea turns out to stand in a bottle.");
    return 0;
}
