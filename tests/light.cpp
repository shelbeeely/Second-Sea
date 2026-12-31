// The light of the storm: it comes from where the flames are, falls away as that of a wall of fire does, goes round no
// corner, and the beams of the lamp are one thing in the world, whoever looks.
#include "pipeline.h"
#include <cassert>
int main(int argc,char** argv){
    const std::string cache=argc>1?argv[1]:"build/cache";const Fuel& f=fuel(cache);
    // What a drop throws aside is all the light it takes, no more and no less, and most of it goes on nearly as it went.
    {float all=0,on=0;const int N=20000;for(int i=0;i<N;i++){const float a=(i+.5f)*PI/N,w=TAU*sinf(a)*Wet::phase(cosf(a))*PI/N;all+=w;if(a<.7f)on+=w;}
     printf("A drop throws on %.3f of its light, %.2f of it within 40 degrees.\n",all,on);assert(abs(all-1)<.01f&&on>.5f);
     float sum=0;for(int i=0;i<N;i++){const float a=(i+.5f)*2.f/N;sum+=Wet::phase(cosf(a))*2/N;}assert(abs(Wet::upto(2)-sum)<.004f);}
    // The lamps that stand for the fire are in hot gas, and its light swells and sinks, but does not jump.
    float cold=0,most=0,left=0;int lamps=0,n=0;
    for(const auto& q:Slick::PLACES){
        float was=-1;
        for(float t=2;t<60;t+=(t<12?1/24.f:.9f)){
            const Blaze b(f,q,t,SEA);const auto all=b.lights();float sum=0;assert(all.size()<=5);
            const auto pools=b.pools();for(size_t i=1;i<pools.size();i++)assert(pools[i].light.x<=pools[i-1].light.x);      // the water takes the first of them
            for(const auto& e:all){
                sum+=e.light.x;V p=b.local(e.at);float hot=0;for(int i=0;i<27;i++)hot=max(hot,b.fuel.gas(p.x+2.5f*(i%3-1),max(.3f,p.y+2.5f*(i/3%3-1)),p.z+2.5f*(i/9-1),b.t).x);
                lamps++;cold+=hot<.4f;left+=p.y;}
            if(t<12&&was>1)most=max(most,abs(sum/was-1));
            was=t<12?sum:-1;n++;}
    }
    printf("%d lamps in %d looks at the four fires: %.1f%% of them in cold air, %.1f m up on average, and at most %.0f%% brighter or darker from one frame to the next.\n",lamps,n,100*cold/lamps,left/lamps,100*most);
    assert(lamps>500&&cold<.02f*lamps&&left/lamps>1&&most<.25f);
    // A wall of fire: near by the light hardly changes, from farther off it falls with the square of the way, and rain takes some.
    {const float a=Fires::falls(sq(20.f)),b=Fires::falls(sq(60.f)),c=Fires::falls(sq(800.f)),d=Fires::falls(sq(1600.f));
     printf("Its light at 6 m is %.2f of that at 2 m, and at 160 m %.3f of that at 80 m.\n",b/a,d/c);assert(b/a>.75f&&d/c<.25f);}
    // The beams stand in the world: they do not turn with a lens that is put elsewhere.
    float apart=0;
    for(int frame:{270,330,390}){
        Plate p(onClock(frame),120,cache);const float way=p.c.turn+p.c.yaw;
        for(float yaw:{-1.2f,.4f,2.2f}){Swim::look(p,{140,SEA+14,260},yaw,1120,400);apart=max(apart,abs(sinf(.5f*(p.c.turn+p.c.yaw-way))));}}
    printf("The beams point the same way for every lens, to %.6f.\n",apart);assert(apart<1e-4f);
}
