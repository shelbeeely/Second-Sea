#include "pipeline.h"
#include <cassert>
// The fuel on the water is a liquid, and what burns, burns on it: src/fuel.h, src/slick.h.
int main(){
    setvbuf(stdout,nullptr,_IOLBF,0);
    const Fuel& f=fuel("build/cache");constexpr float A=Fuel::CELL*Fuel::CELL;
    {   // A pool alone runs apart and gets thinner. Nothing of it is lost but what the sea takes for good.
        Fuel::Liquid a;auto sum=[&]{double n=0;for(int i=0;i<Fuel::L;i++)n+=a.thick[i]+a.under[i];return n*A;};auto wide=[&]{int n=0;for(float h:a.thick)n+=h>.05f;return n*A;};
        for(int j=0;j<Fuel::Z;j++)for(int i=0;i<Fuel::X;i++){const float r=len(P{(i+.5f)*Fuel::CELL-.5f*Fuel::WIDE,(j+.5f)*Fuel::CELL-22});a.thick[j*Fuel::X+i]=r<2?8:0;}
        const double was=sum(),area=wide();for(int k=0;k<200;k++)Fuel::step(a,125+k*.05f,.05f);
        double under=0;for(float u:a.under)under+=u*A;
        printf("A pool of %.0f litres over %.0f m2: after 10 s %.0f litres over %.0f m2, %.0f of them beaten into the water\n",was,area,sum(),wide(),under);
        assert(fabs(sum()/was-1)<.03&&wide()>1.5*area&&under>.01*was);
    }
    // It burns from when he comes up until the tail is under, and only where it is thick enough.
    float thin=1e9f;for(int t=0;t<=108;t+=4){float lit=0;for(int j=0;j<Fuel::Z;j++)for(int i=0;i<Fuel::X;i++){const auto q=f.at((i+.5f)*Fuel::CELL-.5f*Fuel::WIDE,(j+.5f)*Fuel::CELL,t);lit+=q.lit*A;if(q.lit>.3f)thin=min(thin,q.thick);}
        if(t%12==0)printf("%d s: %.0f m2 burn\n",t,lit);
        assert(lit>12&&lit<140);}
    printf("The thinnest that burns has %.2f mm\n",thin);assert(thin>.5f*Fuel::LEAST);
    // The flames stand on it, go up and lean with the wind, which comes from +x. It drags their foot along by some metres.
    for(float t:{2.f,30.f}){
        float low=0,off=0,at[3]{},all[3]{};
        for(float z=1;z<44;z+=.6f)for(float x=-32;x<32;x+=.6f){
            const float h=f.gas(x,.5f,z,t).x;if(h>.4f){low++;float near=0;for(float e=-1.8f;e<=5.4f;e+=.6f)for(float g=-1.8f;g<=1.8f;g+=.6f)near=max(near,f.at(x+e,z+g,t).lit);off+=near<.1f;}
            for(int k=0;k<3;k++){const float y=1+3*k,g=f.gas(x,y,z,t).x;at[k]+=g*x;all[k]+=g;}}
        printf("%.0f s: %.0f places burn over the water, %.0f of them off the fuel. 6 m up the fire is %.1f m down wind\n",t,low,off,at[0]/all[0]-at[2]/all[2]);assert(low>100&&off<.02f*low&&all[2]>0&&all[2]<all[0]);
    }
    {   // Its smoke goes on when the flames are over: up, and away with the wind. On the way it spreads, but none is made: only its thinnest haze goes, which is not kept.
        constexpr float WAY[]={-46,-66,-86};float much[3]{},high[3]{},side=0,all=0;int n=0;
        for(float t=2;t<112;t+=5.5f,n++)for(int k=0;k<3;k++)for(float z=-16;z<61;z+=1.5f)for(float y=.7f;y<68;y+=1.5f){const float g=f.gas(WAY[k],y,z,t).y;much[k]+=g*2.25f*-Fuel::wind(y);high[k]+=g*2.25f*-Fuel::wind(y)*y;}
        for(int k=0;k<3;k++)printf("%.0f m down wind the smoke is %.0f m up, and %.0f of it goes by\n",-WAY[k]-16,high[k]/much[k],much[k]/n);
        assert(high[0]/much[0]>12&&high[2]>1.25f*much[2]/much[0]*high[0]&&much[2]>.6f*much[0]&&much[2]<1.3f*much[0]);
        // Where it leaves the flames for the open air the two go over into each other.
        for(float t=2;t<112;t+=3)for(float z=8;z<40;z+=2)for(float y=9;y<19;y+=2)for(float x=-33;x<-18;x+=3){const float w=Fuel::within(x,y,z);if(w<.2f||w>.8f)continue;const float a=f.fire(x,y,z,t).y,b=f.gas(Fuel::SMOKE,x,y,z,t).y;side+=fabsf(a-b);all+=.5f*(a+b);}
        printf("Where it leaves them the two boxes are %.0f%% apart\n",100*side/all);assert(side<.45f*all);
        // One wind for all of them, for the waves and for the clouds.
        const P wind=Chop::WIND;
        for(auto& q:Slick::PLACES){V sum;for(float t=20;t<100;t+=4){const Blaze b(f,q,t,SEA);const auto way=[&](float x){V o;float a=0;for(float z=-16;z<61;z+=3)for(float y=6;y<66;y+=3){const float g=f.gas(x,y,z,b.t).y;o+=b.world({x,y,z+b.veer*max(0.f,-x-25)})*g;a+=g;}return a>0?o/a:V{};};const V a=way(-40),c=way(-85);if(a.x&&c.x)sum+=c-a;}
            const float off=fabsf(atan2f(sum.x*wind.y-sum.z*wind.x,sum.x*wind.x+sum.z*wind.y));printf("The smoke of the one of size %.2f goes %.0f degrees off the wind\n",q.size,off*57.3f);assert(off<.2f);}
        assert((Cloud::WIND.x*wind.x+Cloud::WIND.y*wind.y)/len(Cloud::WIND)>.99f);
    }
    // One place for every camera, and nobody goes through it: not Jack as he swims, nor the lens of the wide film.
    auto near=[&](V eye,float t){float n=1e9f;for(auto& q:Slick::PLACES){const Blaze b(f,q,t,SEA,[](P){return 0.f;});const V p=b.local(eye);for(float z=.3f;z<b.DEEP;z+=.6f)for(float x=-33;x<33;x+=.6f)if(f.at(x,z,b.t).lit>.3f)n=min(n,q.size*len(P{x-p.x,z-p.z}));}return n;};
    float man=1e9f,lens=1e9f,tail=1e9f;
    for(float s=0;s<10;s+=.5f)man=min(man,near(Swim::way(s),Slick::BEGINS+s));
    for(int n=252;n<1200;n+=6){const float film=n/24.f;const Cut c=n<504?Cut(onClock(n)):Cut(min(36.f*24+(n-504)*.5f,64.f*24),-1,film+15);const V eye=c.view().eye;assert(fabsf(Wreck::when(c)-(film-6))<.05f);
        lens=min(lens,near(eye,film-6));const V w=Wreck::at(film-6);tail=min(tail,len(P{w.x-eye.x,w.z-eye.z})/10);}
    printf("The fire is never nearer to him in the swim than %.0f m, nor to the lens outside than %.0f m, nor the tail than %.0f m\n",man,lens,tail);assert(man>5&&lens>8&&tail>15);
    // The tail goes under where flight.h lets it fall.
    const V end=Wreck::at(Slick::SINKS);printf("It goes under at %.0f, %.0f\n",end.x,end.z);assert(fabsf(end.x-664)<2&&fabsf(end.z+396)<2);
}
