#include "bottle.h"
#include <cassert>
#include <cmath>
#include <array>
// The last shot: the glass is a sound solid, the world fits inside it, and the
// lens draws back from the sea to the desk in one move, without a cut, a step
// or a flash.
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
    for(int f:{1071,1073,1076,1080,1100,1190}){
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
// Shot 8 opens on the frame that shot 7 ends on: the same lamp, the same tower,
// the same moon, the same line of water and the same bell.
static void joins(){
    const Cut a(1043),b(1044),c(1044,true);const Pull& p=b.pull;
    assert(a.shot==6&&b.shot==7&&c.shot==6&&c.held&&!a.held);
    auto near=[](P p,P q,float by){assert(len(p-q)<by);};
    near(a.lamp,c.lamp,2);near(a.moon,c.moon,2);assert(fabsf(a.radius-c.radius)<.5f&&fabsf(a.line-c.line)<2&&fabsf(a.horizon-c.horizon)<1);
    assert(fabsf(a.size/c.size-1)<.01f&&fabsf(a.yaw-c.yaw)<.005f&&fabsf(a.turn-c.turn)<.02f&&fabsf(a.drop-c.drop)<.02f&&fabsf(a.power-c.power)<.02f);
    const V bell={World::HEART.x,300,World::HEART.y};near(a.town.project(bell),c.town.project(bell),2);
    // And the glass is drawn round the same things, in the same places.
    const View v=b.view();near(v.project(p.kept),c.lamp,.5f);near(v.project(p.moon),c.moon,.5f);
    // The city eases on to the plan of the one in the bottle before that is seen.
    int first=1044;while(Cut(first).pull.traced<=0)first++;
    for(int f=first;f<first+24;f++){const Cut in(f,true),out(f);near(out.view().project(out.pull.town+bell*out.pull.KC),in.town.project(bell),1);near(out.view().project(out.pull.kept),in.lamp,1);}
    assert(p.traced==0&&p.glass==0&&p.water==0&&p.shown==0);          // clear as air, and only the sea in it
    const Word w(b);near(w.mid,{Hoist::X,286+(Hoist::EYE-Hoist::lift(b.t))*Hoist::K},1.5f);assert(fabsf(w.k/Hoist::K-1)<.01f);
}
static void pull(){
    float before=0,ratio=0,wide=1e9f;P word;int closing=0;
    for(int f=1044;f<COUNT;f++){
        const Cut c(f);const Pull& p=c.pull;assert(c.shot==7);
        // The lens never goes through anything. It is outside the glass from the start.
        assert(p.eye.y<GLASS.hi&&p.eye.y>0&&across(p.eye)>GLASS.wide+4);
        const V e=p.eye-p.kept;const float d=sqrtf(dot(e,e));
        if(f>1044){const float step=logf(d/before);assert(step>-1e-5f&&step<.05f&&fabsf(step-ratio)<.005f);ratio=step;}
        before=d;
        const View v=c.view();const P l=v.project(p.kept);assert(fabsf(l.x-c.lamp.x)<.6f&&fabsf(l.y-c.lamp.y)<.6f);
        // The walls start beyond the frame and only ever close.
        const float tan=GLASS.wide/sqrtf(sq(across(p.eye))-sq(GLASS.wide)),m=atanf(tan),ax=atan2f(-p.eye.x,p.eye.z);
        const float left=p.centre.x+p.F*tanf(ax-m),right=p.centre.x+p.F*tanf(ax+m);
        if(f==1044)assert(left<-60&&right>WIDTH+60);
        assert(right-left<wide+.5f);wide=right-left;if(!closing&&(left>0||right<WIDTH))closing=f;
        // The word travels without a step, and stays in front of the bottle until it is beside it.
        const Word w(c);if(f>1044)assert(len(w.mid-word)<16);
        word=w.mid;assert(w.mid.x-560*w.k>right||w.away<p.eye.z-GLASS.wide);
    }
    assert(fabsf(closing/float(FPS)-44.15f)<.15f);                    // score.py: GLASS
    assert(before>90);
    const Cut last(1190);const Word w(last);assert(fabsf(w.at.y-DESK-69*w.size)<.1f&&fabsf(w.at.x-25.8f)<.02f&&fabsf(w.size-Word::SIZE)<1e-4f);
    // The held frame: bottle, stand, cork and letters inside the safe area.
    const View v=last.view();
    assert(v.project({0,CORK.hi,0}).y>24&&v.project({0,DESK,12}).y<800);
    assert(v.project({-12.2f,-12.3f,0}).x>300&&v.project({12.2f,-12.3f,0}).x<w.mid.x-560*w.k);
    assert(Cut(COUNT-1).fade()==0&&Cut(1200).fade()==1);
}
static void repeatable(){
    #pragma omp parallel for schedule(dynamic,1)
    for(int k=0;k<5;k++){
        const int f=std::array<int,5>{1046,1066,1099,1122,1190}[k];
        Plate a(f,160,"build/cache"),b(f,160,"build/cache");a.bottle();b.bottle();
        for(size_t i=0;i<a.img.size();i++){
            const V p=a.img[i],q=b.img[i];assert(std::isfinite(p.x+p.y+p.z)&&p.x>=0&&p.y>=0&&p.z>=0&&p.x==q.x&&p.y==q.y&&p.z==q.z);
        }
    }
}
// No cut and no flash. From before the join until the glass has closed, every
// step is about as large as the ones beside it, and the picture never brightens.
static void unbroken(){
    constexpr int A=1038,N=52;vector<vector<V>> near(N);
    #pragma omp parallel for schedule(dynamic,1)
    for(int i=0;i<N;i++){Plate p(A+i,160,"build/cache");if(p.c.shot==7)p.bottle();else p.split();near[i]=p.img;}
    auto tone=[](V p){return sqrtf(min(1.f,luma(p)));};
    vector<float> mean(N),step(N);
    for(int i=0;i<N;i++)for(size_t k=0;k<near[i].size();k++){mean[i]+=tone(near[i][k])/near[i].size();if(i)step[i]+=fabsf(tone(near[i][k])-tone(near[i-1][k]))/near[i].size();}
    float most=0;for(int i=2;i+1<N;i++){assert(step[i]<1.35f*max(step[i-1],step[i+1])+.0005f&&step[i]<1.6f*step[i-1]+.0005f);most=max(most,step[i]);}
    for(int i=1;i<N;i++)assert(mean[i]<1.02f*mean[0]&&fabsf(mean[i]-mean[i-1])<.03f*mean[i]);
    printf("Across the join the picture steps by %.4f, %.4f, %.4f; at most %.4f while the glass closes.\n",step[1043-A],step[1044-A],step[1045-A],most);
}
int main(){
    world();town();sign();cloud.data=readData<V>("build/cache/sky.bin",Cloud::W*Cloud::H);
    glass();fits();joins();pull();repeatable();unbroken();
    puts("The sea turns out to stand in a bottle.");
    return 0;
}
