#include "bottle.h"
#include <cassert>
#include <cmath>
// The last shot: the glass is a sound solid, the world fits inside it, and the
// lens goes from the lamp to the desk in one move without a step.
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
// The ship has to fit. Nothing of the tower may stand through the glass, and
// no roof in the city may break the surface.
static void fits(){
    const Cut last(1190);Plate plate(1190,160,"build/cache");const Bottle B(plate);
    float slope,nearest=1e9f,top=-1e9f,roof=-1e9f;
    for(const Instance& i:B.coast.all)for(const Mesh::Face& f:i.mesh->face)for(V q:{f.a,f.a+f.e,f.a+f.f}){
        const V p=(i.out(q)+i.at)*Bottle::KT+Bottle::T;if(p.y<0)continue;
        nearest=min(nearest,GLASS.r(p.y,slope)-WALL-across(p));top=max(top,p.y);
    }
    assert(nearest>1&&top>7&&top<11);
    for(const Instance& i:B.streets.all)for(const Mesh::Face& f:i.mesh->face)for(V q:{f.a,f.a+f.e,f.a+f.f}){
        const V p=(i.out(q)+i.at)*Bottle::KC+B.C;if(across(p)<8.6f)roof=max(roof,p.y);
    }
    assert(roof<-.25f);
    printf("The tower clears the glass by %.2f cm; the tallest roof stands %.2f cm under the sea.\n",nearest,-roof);
}
static void pull(){
    float before=0,ratio=0;int out=0;bool inside=true;
    for(int f=1044;f<COUNT;f++){
        const Cut c(f);assert(c.shot==7);const V e=c.eye-KEPT;const float d=sqrtf(dot(e,e));float slope;
        const bool in=c.eye.y<GLASS.hi&&across(c.eye)<GLASS.r(c.eye.y,slope);
        if(in!=inside){assert(inside);inside=false;out=f;}
        if(f>1044){
            const float step=logf(d/before);assert(step>-1e-5f&&step<.075f&&fabsf(step-ratio)<.006f);ratio=step;
        }
        before=d;
        const View v=c.view();const P l=v.project(KEPT);assert(fabsf(l.x-c.lamp.x)<.6f&&fabsf(l.y-c.lamp.y)<.6f);
    }
    assert(!inside&&fabsf(out/float(FPS)-45.8f)<.15f);                // score.py rings the glass here
    assert(before>90);
    // The held frame: bottle, stand, cork and letters inside the safe area.
    const View v=Cut(1200).view();
    assert(v.project({0,CORK.hi,0}).y>24&&v.project({0,DESK,12}).y<800);
    assert(v.project({-12.2f,-12.3f,0}).x>300&&v.project({12.2f,-12.3f,0}).x<1040);  // clear of the letters, which begin at 1075
    assert(Cut(COUNT-1).fade()==0&&Cut(1200).fade()==1&&Cut(1044).flood>.98f&&Cut(1043).flood>.9f);
}
static void repeatable(){
    for(int f:{1060,1099,1122,1190}){
        Plate a(f,160,"build/cache"),b(f,160,"build/cache");a.bottle();b.bottle();
        for(size_t i=0;i<a.img.size();i++){
            const V p=a.img[i],q=b.img[i];assert(std::isfinite(p.x+p.y+p.z)&&p.x>=0&&p.y>=0&&p.z>=0&&p.x==q.x&&p.y==q.y&&p.z==q.z);
        }
    }
    // Passing through the wall must not show: no frame may differ from both of
    // its neighbours while they agree with each other.
    int out=1044;for(float s;across(Cut(out).eye)<GLASS.r(Cut(out).eye.y,s);)out++;
    vector<vector<V>> near;for(int f=out-3;f<=out+2;f++){Plate p(f,160,"build/cache");p.bottle();near.push_back(p.img);}
    auto differ=[&](int i,int j){float d=0;for(size_t k=0;k<near[i].size();k++)d+=fabsf(luma(near[i][k])-luma(near[j][k]));return d/near[i].size();};
    for(int i=1;i+1<int(near.size());i++)assert(min(differ(i-1,i),differ(i,i+1))<1.2f*differ(i-1,i+1)+.002f);
}
int main(){
    glass();fits();pull();repeatable();
    puts("The world stands in its bottle.");
    return 0;
}
