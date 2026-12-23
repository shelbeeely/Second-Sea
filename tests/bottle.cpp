#include "bottle.h"
#include <cassert>
#include <cmath>
#include <array>
// The last shot: the glass is a sound solid, the world fits inside it, and the
// lens draws back from the sea to the desk in one move, without a cut, a step
// or a flash.
constexpr int LATE=RIDE*FPS;                               // the ride comes before all of this
static float across(V p){return sqrtf(p.x*p.x+p.z*p.z);}
// Every crossing the tracer reports lies on the wall, from outside and inside.
static void glass(){
    for(const Lathe* s:{&GLASS,&STAND,&CORK}){
        float a,b;for(P q:s->at)assert(fabsf(s->r(q.x,a)-q.y)<.02f);
        for(float y=s->lo+.1f;y<s->hi-.1f;y+=.03f){const float R=s->r(y,a);assert(R>2&&fabsf(s->spline(y,b)-R)<.004f&&fabsf(s->r(y+.03f,b)-R)<.35f);}
    }
    int met=0;
    for(int i=0;i<4000;i++){
        const V from={40*rnd(i*7+1)-20,30*rnd(i*7+2)-12,40},to={14*rnd(i*7+3)-7,22*rnd(i*7+4)-8,10*rnd(i*7+5)-5},d=norm(to-from);
        V n;float slope;const float s=GLASS.hit(from,d,0,1e-3f,n);if(s<0)continue;met++;
        const V p=from+d*s;assert(fabsf(across(p)-GLASS.r(p.y,slope))<.01f&&fabsf(dot(n,n)-1)<1e-3f&&dot(n,d)<.05f);
        V m;const V o={3*rnd(i*7+3)-1.5f,16*rnd(i*7+4)-6,2*rnd(i*7+5)-1};const float q=GLASS.hit(o,d,WALL,1e-3f,m);
        if(q>0){const V e=o+d*q;assert(across(e)<GLASS.r(e.y,slope)&&dot(m,d)>-.05f);}
    }
    assert(met>2500);
}
// The ship has to fit, for as long as the real inside of the glass is seen and
// at every scale it goes through. Nothing of the tower may stand through the
// wall, and no roof in the city may break the surface.
static void fits(){
    for(int f:{LATE+1108,LATE+1112,LATE+1118,LATE+1126,LATE+1160,LATE+1334}){
        const Cut now(f);assert(now.pull.traced>0);Plate plate(f,160,"build/cache");const Bottle B(plate);
        float slope,nearest=1e9f,top=-1e9f,roof=-1e9f;
        for(const Instance& i:B.coast.all)for(const Mesh::Face& f:i.mesh->face)for(V q:{f.a,f.a+f.e,f.a+f.f}){
            const V p=(i.out(q)+i.at)*B.KT+B.T;if(p.y<0)continue;
            nearest=min(nearest,GLASS.r(p.y,slope)-WALL-across(p));top=max(top,p.y);
        }
        assert(nearest>1&&top>2&&top<11);
        for(const Instance& i:B.streets.all)for(const Mesh::Face& f:i.mesh->face)for(V q:{f.a,f.a+f.e,f.a+f.f}){
            const V p=(i.out(q)+i.at)*B.KC+B.C;if(across(p)<8.6f)roof=max(roof,p.y);
        }
        assert(roof<(now.pull.traced>.25f?-.25f:-.01f));
        printf("Frame %d: the tower clears the glass by %.2f cm; the tallest roof stands %.2f cm under the sea.\n",f,nearest,-roof);
    }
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
        assert(p.eye.y<GLASS.hi&&p.eye.y>0&&across(p.eye)>GLASS.wide+4);
        const V e=p.eye-p.kept;const float d=sqrtf(dot(e,e));
        if(f>LATE+1044){const float step=logf(d/before);assert(step>-1e-5f&&step<.05f&&fabsf(step-ratio)<.005f);ratio=step;}
        before=d;
        const View v=c.view();const P l=v.project(p.kept);assert(fabsf(l.x-c.lamp.x)<.6f&&fabsf(l.y-c.lamp.y)<.6f);
        // The walls start beyond the frame and only ever close.
        const float tan=GLASS.wide/sqrtf(sq(across(p.eye))-sq(GLASS.wide)),m=atanf(tan),ax=atan2f(-p.eye.x,p.eye.z);
        const float left=p.centre.x+p.F*tanf(ax-m),right=p.centre.x+p.F*tanf(ax+m);
        if(f==LATE+1044)assert(left<-60&&right>WIDTH+60);
        assert(right-left<wide+.5f);wide=right-left;if(!closing&&(left>0||right<WIDTH))closing=f;
    }
    assert(fabsf(closing/float(FPS)-RIDE-44.8f)<.15f);                     // score.py: GLASS
    assert(before>90);
    // The held frame: bottle, stand and cork inside the safe area.
    const Cut last(LATE+1334);const View v=last.view();
    assert(v.project({0,CORK.hi,0}).y>24&&v.project({0,DESK,12}).y<800);
    assert(v.project({-12.2f,-12.3f,0}).x>300&&v.project({12.2f,-12.3f,0}).x<WIDTH-300);
    assert(Cut(COUNT-1).fade()==0&&Cut(LATE+1344).fade()==1);
}
static float away(V p,V a,V e,V f){                       // from a point to a triangle
    const V w=p-a;const float A=dot(e,e),B=dot(e,f),C=dot(f,f),d=dot(w,e),q=dot(w,f),D=max(1e-9f,A*C-B*B),s=(C*d-B*q)/D,t=(A*q-B*d)/D;
    if(s>=0&&t>=0&&s+t<=1){const V r=w-e*s-f*t;return sqrtf(dot(r,r));}
    auto side=[&](V o,V u){const V r=p-o-u*clamp(dot(p-o,u)/max(1e-9f,dot(u,u)));return dot(r,r);};
    return sqrtf(min({side(a,e),side(a,f),side(a+e,f-e)}));
}
// The bathysphere is a round ball that rides a track: no jerk in its way, water
// all round it, and the same place in the running sea as in the bottle.
static void travels(){
    const float R=World::HULL;V was,step,ahead;
    for(int f=960;f<COUNT;f++){
        const Dive d(f/float(FPS));const V go=d.at-was,jerk=go-step;
        if(f>961){const V turn=d.z-ahead;assert(sqrtf(dot(go,go))<6&&sqrtf(dot(jerk,jerk))<.7f&&sqrtf(dot(turn,turn))<.08f&&go.y<.01f);}
        // It sits square on the line, never leaves it, and heads where it goes.
        const Track::Stand s=track().stand(Dive::gone(d.seconds));const V off=d.at-s.at;
        assert(dot(off,off)<1e-6f&&fabsf(dot(d.y,d.z))<1e-3f&&fabsf(dot(d.x,d.y))<1e-3f&&d.y.y>.8f);
        if(f>1000)assert(dot(go,d.z)>.999f*sqrtf(dot(go,go)));
        was=d.at;step=f>960?go:V{};ahead=d.z;
    }
    // The rails are where its runners are, all the way down.
    for(float s=70;s<800;s+=15){
        const Track::Stand q=track().stand(s);
        for(int k:{-1,1}){Hit h;h.t=60;const V from=q.at+q.x*(k*9.f)-q.y*20;assert(world().line.cast<false>(from,q.y*-1,h)&&fabsf(h.t-6.6f)<.8f);}
    }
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
        assert(seen.x>40&&seen.x<WIDTH-40&&seen.y<HEIGHT-40&&R*L.KT*L.F/(L.eye.z-p.z)>9);   // in the picture to the end
        if(L.traced<1){const Cut held(at[k],true);apart=max(apart,len(held.view().project(d.at)-seen));}
        if(L.traced<=0)continue;
        float slope;wall=min(wall,(GLASS.r(p.y,slope)-WALL-across(p))/L.KT);
        Plate plate(at[k],160,"build/cache");const Bottle B(plate);
        for(const Instance& i:B.streets.all)for(const Mesh::Face& f:i.mesh->face)roof=min(roof,away((p-B.C)/B.KC-i.at,i.out(f.a),i.out(f.e),i.out(f.f))*B.KC/B.KT);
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
    const struct {const char* name;void (*run)();} all[]={{"glass",glass},{"fits",fits},{"joins",joins},{"pull",pull},{"travels",travels},
        {"moonlight",moonlight},{"shines",shines},{"repeatable",repeatable},{"unbroken",unbroken}};
    for(const auto& q:all){bool on=argc<2;for(int i=1;i<argc;i++)on|=!strcmp(argv[i],q.name);if(on)q.run();}
    puts("The sea turns out to stand in a bottle.");
    return 0;
}
