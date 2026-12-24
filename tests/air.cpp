#include "lighthouse.h"
#include "abyss.h"
#include "weather.h"
#include <cassert>
#include <cmath>
// Light shows in the air only where something catches it: rain, spray and haze.
constexpr int WIDE=960;
static float gap(const vector<V>& a,const vector<V>& b,const vector<char>& in){
    double p=0,q=0;for(size_t i=0;i<a.size();i++)if(in[i]){p+=luma(a[i]);q+=luma(b[i]);}
    assert(q>0);return float(p/q);
}
static vector<V> rain(Plate& p,float ground=0){
    p.img.assign(p.img.size(),V{ground,ground,ground});p.rain();
    vector<V> out=p.img;for(V& v:out)v=v-V{ground,ground,ground};return out;
}
template<class F> static vector<char> where(const Plate& p,F f){
    vector<char> in(p.img.size());for(int j=0;j<p.h;j++)for(int i=0;i<p.w;i++)in[size_t(j)*p.w+i]=f((i+.5f)*p.px,(j+.5f)*p.px);return in;}
// The same drops, once with the beam on them and once with it on the other side of the
// tower. Where it is they shine, and warm; everywhere else nothing has changed.
static void beam(){
    for(int f:{40,120}){
        Plate p(f,WIDE,"build/cache");p.squall=0;
        const auto in=where(p,[&](float x,float y){return p.ray(x,y)>.12f;}),out=where(p,[&](float x,float y){return p.ray(x,y)<=0&&abs(x-p.c.lamp.x)>400&&y>p.c.horizon;});
        const auto on=rain(p);p.c.turn=-p.c.turn;const auto off=rain(p);
        V sum;for(size_t i=0;i<on.size();i++)if(in[i])sum+=on[i]-off[i];
        printf("Frame %d: the beam makes the rain in it %.1f times as bright, and elsewhere %.3f times.\n",f,gap(on,off,in),gap(on,off,out));
        assert(gap(on,off,in)>2&&fabsf(gap(on,off,out)-1)<.01f&&sum.x>1.5f*sum.z);
    }
}
// A strike lights every drop, most where it is dark behind them, and the light is cold.
static void strike(){
    for(int f:{88,216}){                                       // as strong as the first one, whenever the storm has them
        Plate p(f,WIDE,"build/cache");p.squall=.62f;const auto all=where(p,[](float,float){return true;});
        const auto lit=rain(p),pale=rain(p,.25f);p.squall=0;const auto calm=rain(p),dull=rain(p,.25f);
        V sum;for(size_t i=0;i<lit.size();i++)sum+=lit[i]-calm[i];
        printf("Frame %d: a strike makes the rain %.1f times as bright before the dark and %.1f before a bright sky.\n",f,gap(lit,calm,all),gap(pale,dull,all));
        assert(gap(lit,calm,all)>2&&gap(lit,calm,all)>1.5f*gap(pale,dull,all)&&gap(pale,dull,all)>1&&sum.z>1.2f*sum.x);
    }
}
// Spray stands about the foot of the tower, glows on the side the beam is on, flares in
// lightning, and comes and goes without a jump.
static void spray(){
    auto draw=[](Plate& p){p.img.assign(p.img.size(),V{});p.spray();return p.img;};
    float side[2]={},flare=0,mild=0,wide=0,high=0,low=0;
    for(int f=20;f<140;f+=6){
        Plate p(f,WIDE,"build/cache");p.squall=0;const float foot=p.c.base();
        for(int k:{0,1}){
            p.c.turn=k?1.1f:-1.1f;const auto x=draw(p);
            for(int j=0;j<p.h;j++)for(int i=0;i<p.w;i++){
                const V v=x[size_t(j)*p.w+i];const float at=(i+.5f)*p.px-p.c.lamp.x,y=(j+.5f)*p.px;if(v.x<=0)continue;
                wide=max(wide,abs(at)/p.c.size);high=max(high,(foot-y)/p.c.size);low=max(low,(y-foot)/p.c.size);
                side[k]+=(at>0?1:-1)*max(0.f,v.x-v.z);
            }
        }
        for(V v:draw(p))mild+=v.z;
        p.squall=.62f;for(V v:draw(p))flare+=v.z;
    }
    printf("Spray: warm light leans %.0f to the left and %.0f to the right with the beam; lightning makes it %.1f times as bright.\n",-side[0],side[1],flare/mild);
    printf("It reaches %.0f to the side of the lamp, %.0f up and %.0f below the foot of the tower.\n",wide,high,low);
    assert(wide<300&&high<150&&low<40);
    assert(side[0]<0&&side[1]>0&&flare>2*mild);
    float most=0,before=-1,mean=0;
    for(int f=30;f<130;f++){
        Plate p(f,480,"build/cache");p.squall=0;p.c.turn=0;float sum=0;for(V v:draw(p))sum+=luma(v)/p.img.size();
        if(before>=0)most=max(most,fabsf(sum-before));
        before=sum;mean+=sum/100;
    }
    printf("From one frame to the next the spray changes by at most %.2f of its light.\n",most/mean);
    assert(most<.2f*mean);
}
// Ranks of houses: the near ones are as dark and as sharp as without the haze, the far ones pale.
static void ranks(){
    const int f=onClock(1060);Plate with(f,WIDE,"build/cache"),without(f,WIDE,"build/cache");
    with.skyline();Murk::misty=false;without.skyline();Murk::misty=true;
    Scene city;city.all.push_back(Instance::turned(town().city));sights().put(city.all,with.c.t);
    constexpr int N=int(std::size(Rapture::HAZE));vector<int> rank(with.img.size(),-1);
    for(int j=int(with.c.line*with.s)+30;j<with.h;j++)for(int i=0;i<with.w;i++){
        Hit h;const V o=with.c.town.eye,d=with.c.town.ray((i+.5f)*with.px,(j+.5f)*with.px);
        if(!city.nearest(o,d,h))continue;
        const Mat m=city.all[h.inst].mesh->skin[h.tri].mat;if(m!=CITY&&m!=CONCRETE)continue;
        const float z=o.z+d.z*h.t;int k=0;while(k<N&&z<Rapture::HAZE[k].z)k++;
        rank[size_t(j)*with.w+i]=k;
    }
    // How much a wall differs from itself two pixels on, against how bright it is.
    auto contrast=[&](Plate& p,int k){double step=0,sum=0;int n=0;
        for(size_t i=2;i<rank.size();i++)if(rank[i]==k&&rank[i-2]==k&&i%p.w>1){const float a=luma(p.img[i]),b=luma(p.img[i-2]);step+=fabsf(a-b);sum+=a;n++;}
        assert(n>300);return float(step/sum);};
    float now[N+1],was[N+1];
    for(int k=0;k<=N;k++){
        was[k]=contrast(without,k);now[k]=contrast(with,k);
        printf("Rank %d: contrast %.3f without haze, %.3f with it.\n",k,was[k],now[k]);
    }
    assert(now[0]>.98f*was[0]);for(int k=1;k<=N;k++)assert(now[k]<was[k]);
    assert(now[N]<.8f*was[N]&&now[N]<now[0]);
}
int main(){
    setvbuf(stdout,nullptr,_IOLBF,0);
    world();town();sights();
    beam();strike();spray();ranks();
    puts("Rain, spray and haze catch the light.");
}
