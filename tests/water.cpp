#include "pipeline.h"
#include <cassert>
// The rain: as many drops as it should have, each in its own place, and no light lost from afar.
static void rain(){
    int struck=0;const float dt=.02f;double seen=0,unseen=0,mean=0;
    for(int k=0;k<2;k++)for(int m=0;m<Patter::KINDS[k].sheets;m++)for(int i=0;i<40;i++)for(int j=0;j<40;j++)for(float t=0;t<2;t+=dt){
        const auto& q=Patter::KINDS[k];const auto d=Patter::drop(k,m,i,j,t,1);if(!d.id)continue;
        assert(d.age>=0&&d.age<=q.life&&d.at.x>=0&&d.at.y>=0&&d.at.x<=q.cell&&d.at.y<=q.cell);
        struck+=d.age<dt;
    }
    const float a=40*4.2f*.1f,b=40*2.1f*.1f;const double each=3*1600/(a*a)/Patter::KINDS[0].life+4*1600/(b*b)/Patter::KINDS[1].life;
    // The sheets have different cells: count strikes against what the cells and their lives give.
    const double all=2*(3*1600/Patter::KINDS[0].life+4*1600/Patter::KINDS[1].life);printf("%d drops struck, %.0f are due; %.0f to a square metre each second.\n",struck,all,each);assert(fabs(struck/all-1)<.05&&each>150&&each<350);
    RNG r{5};const int n=60000;for(int i=0;i<n;i++){const P p{r(0,600),r(0,600)};const float t=r(0,50);const auto s=Patter::on(p,t,1,.001f);seen+=(s.x*s.x+s.z*s.z+s.s)/n;mean+=(s.x+s.z)/n;unseen+=Patter::on(p,t,1,3).s/n;}
    printf("Its rings tilt the water by %.3f close to and %.3f from afar.\n",sqrt(seen),sqrt(unseen));assert(fabs(seen/unseen-1)<.06&&fabs(mean)<.004);
    assert(Patter::on({5,5},3,0,.01f).x==0&&Patter::on({5,5},3,0,.01f).s==0);                            // no rain, no rings
}
// A look goes into the water where the water is, is bent there by the law of Snell, and what lies deeper is darker and has less red.
static void looks(){
    Plate p(onClock(300),320,"build/cache");p.pov=Plate::FOLLOW;p.draw();int n=0,off=0;
    for(float x=100;x<1900;x+=60)for(float y=560;y<810;y+=30){
        const V d=p.cam.ray(x,y);Plate::Dip w;if(!p.dip(p.cam.eye,d,p.px/p.cam.F,w))continue;
        const float e=fabsf(w.at.y-SEA-p.ocean.height({w.at.x,w.at.z},max(.8f,1.5f*w.t*p.px/p.cam.F)));n++;off+=e>.1f;
        // Far off, where one wave stands before another, a few land a hand's breadth beside it.
        assert((e<.1f||w.t>150)&&fabsf(dot(w.way,w.way)-1)<1e-3f&&w.way.y<0);
        assert(w.clear>=0&&w.clear<=1);
        const V a=p.sunken(w.at,w.at+w.way*5),b=p.sunken(w.at,w.at+w.way*60);assert(b.x<a.x&&b.x<b.y&&b.y<b.z+.05f);
    }
    printf("%d looks went into the sea, %d of them beside its surface.\n",n,off);assert(n>60&&off<.05f*n);
}
// He floats in the sea that is drawn: by the wreck, at any moment and for both that see him.
static void afloat(){
    for(int pov:{Plate::WIDE,Plate::FOLLOW})for(float t:{.05f,.9f,1.8f,2.7f,3.6f,4.4f}){
        Plate p(Crash::Storm::CLOCK*FPS,240,"build/cache");p.pov=decltype(p.pov)(pov);const Crash::Storm s(p,t,Crash::LEVEL);
        const P h=Crash::Afloat::him(t);const float water=s.height(h.x,h.y,5);float low=1e9f,high=-1e9f;
        for(const auto& f:s.man.face){low=min(low,f.a.y);high=max(high,f.a.y);}
        assert(water>low+3&&water<high-2&&water>4.5f&&water<8.5f);                                         // his chest is in it and his head is out
        assert(s.night.skirt.edge.size()>30);
        // And nothing stands between him and the lens.
        for(float k=.1f;k<.95f;k+=.1f)assert(s.height(mix(s.o.x,h.x,k),mix(s.o.z,h.y,k),5)<mix(s.o.y,high,k));
    }
}
int main(){
    cloud.data=readData<V>("build/cache/sky.bin",Cloud::W*Cloud::H);world();sights();
    rain();looks();afloat();puts("The rain strikes the sea, the sea bends what is in it, and he floats in it.");return 0;
}
