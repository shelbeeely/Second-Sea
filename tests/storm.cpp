#include "abyss.h"
#include "lighthouse.h"
#include "sky.h"
#include <cassert>
#include <cmath>
// A strike is out until its moment, brightest then, and gone long before the next.
static void pulses(){
    int plain=0;
    for(int k=0;k<STRIKES;k++){
        const float at=STORM[k].at;
        assert(flare(k,at)>.99f&&flare(k,at)<1.01f&&flare(k,at-FALL)<1e-6f&&flare(k,at+OUT)<1e-6f);
        for(int j=0;j<k;j++)assert(fabsf(STORM[j].at-at)>FALL+OUT);
        // Any moment may be asked for, so it has to run on smoothly between the frames.
        int peaks=0;float was=0,low=0;bool up=true;
        for(int i=0;i<=1200;i++){
            const float v=flare(k,at-FALL+i*(FALL+OUT)/1200);assert(v>=0&&v<1.01f&&fabsf(v-was)<.04f);
            if(up&&v<was){if(was-low>.10f)peaks++;up=false;}
            if(!up){low=v<was?v:low;if(v>was)up=true;}
            was=v;
        }
        plain+=peaks>1;assert((peaks>1)==(k==0||k==3));       // the others only shiver: see flare()
        assert(striking(at)==k&&striking(at+OUT+.001f)==-1);
    }
    assert(plain==2);
    for(float t:{8.5f,25.f,31.f,37.2f,40.5f,60.f,75.75f})assert(stormlight(t)==0);
}
// Each path runs from its cloud to its foot in one piece, with forks that are thinner and
// dimmer than what they leave, and most of them lead down.
static void paths(){
    for(int k=0;k<STRIKES;k++){
        const Bolt& b=bolt(k);P at={0,0};float come=0;int down=0,all=0;double bend[3]={};
        vector<P> trunk={at};
        for(const Bolt::Step& q:b.step){
            assert(std::isfinite(q.a.x+q.a.y+q.b.x+q.b.y)&&q.to>=q.from);
            if(q.trunk){assert(len(q.a-at)<1e-6f&&q.wide==1);at=q.b;come=q.to;trunk.push_back(at);}
            else{assert(q.wide<=.5f&&q.hot<.52f);all++;down+=dot(q.b-q.a,b.down)>0;}
        }
        assert(len(at-P{0,1})<1e-4f&&fabsf(come-1)<1e-3f);
        assert(down>.6f*all);
        // No zigzag of one size: it turns about as sharply however finely it is looked at.
        for(int s=0;s<3;s++){const int n=1<<(2*s);int c=0;for(size_t i=n;i+n<trunk.size();i+=n,c++){const P u=trunk[i]-trunk[i-n],v=trunk[i+n]-trunk[i];bend[s]+=acosf(clamp(dot(u,v)/(len(u)*len(v)+1e-12f),-1,1));}bend[s]/=c;assert(bend[s]>.15f&&bend[s]<1.1f);}
        for(int j=0;j<k;j++)assert(len(b.step[9].b-bolt(j).step[9].b)>1e-4f);       // no two alike
    }
}
// As much light at any size: a small picture shows the channel dimmer, not thicker or not at all.
static void sizes(){
    for(int k:{0,2,4}){
        double light[3]={};int i=0;
        for(int width:{480,1920,3840}){
            Plate p(int(roundf(STORM[k].at*FPS)),width,"build/cache");p.channel(k);
            for(const V& q:p.arc.level[0].p)light[i]+=q.x*p.px*p.px;
            i++;
        }
        printf("Strike %d gives %.0f, %.0f and %.0f of light at 480, 1920 and 3840.\n",k,light[0],light[1],light[2]);
        for(double q:light)assert(fabs(q/light[1]-1)<.15);
    }
}
int main(){
    cloud.data=readData<V>("build/cache/sky.bin",Cloud::W*Cloud::H);world();sights();
    pulses();paths();sizes();
    puts("The storm keeps its time and its shape.");
    return 0;
}
