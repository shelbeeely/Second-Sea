// What goes down round Jack at the beginning (src/debris.h): nothing goes through anything, in any of the three films.
#include "pipeline.h"
#include <cassert>
#include <fstream>
#include <sstream>
using std::string;
using namespace Crash;
int main(){
    setvbuf(stdout,nullptr,_IOLBF,0);const Debris& d=sinking();const int n=d.bodies.size(),pictures=d.track.size()/n;const auto pose=[&](int f,int i){return d.track[size_t(f)*n+i];};
    {const Debris again{[](Builder& b){pistol(b);}};assert(again.track.size()==d.track.size());
     for(size_t i=0;i<d.track.size();i++){const auto &a=d.track[i],&b=again.track[i];assert(dot(a.at-b.at,a.at-b.at)==0&&a.turn.w==b.turn.w);}}
    Debris s=d;const int limbs=s.limb.size(),from=int((.3f-s.BEGINS)/s.FRAME);
    vector<float> hull,one,him[3];vector<char> met(n),hit(n);float fast=0;
    const auto touches=[&](const Bodies::Body& a,const Bodies::Body& b){                // how far one is in the other
        float deep=0;for(int k=0;k<2;k++){const auto &p=k?b:a,&q=k?a:b;for(V x:p.points)deep=max(deep,Bodies::within(q,p.out(x),0).deep);}return deep;};
    for(int f=0;f<pictures;f++){
        const float t=s.BEGINS+f*s.FRAME;
        for(int i=0;i<n;i++){auto& b=s.bodies[i];if(b.led)continue;b.at=pose(f,i).at;b.turn=pose(f,i).turn;
            assert(std::isfinite(b.at.x+b.at.y+b.at.z)&&fabsf(b.turn.inner(b.turn)-1)<1e-3f);
            if(f){const V v=b.at-pose(f-1,i).at;fast=max(fast,sqrtf(dot(v,v))/s.FRAME);}}
        if(f<from)continue;                                            // what lay in the way at first has been pushed aside
        s.lead(t-1e-3f,1e-3f);s.cabin=section(t);
        for(int i=0;i<n;i++){
            const auto& b=s.bodies[i];if(b.led)continue;
            for(V p:b.points){const float deep=s.around(b.out(p),b.r+.4f).deep;met[i]|=deep>0;hull.push_back(max(0.f,deep-b.r-.4f));}
            for(int k=0;k<3*limbs;k++){const auto& l=s.bodies[s.limbs+k];const float deep=touches(b,l);him[k/limbs].push_back(deep);
                for(V p:b.points)hit[i]|=Bodies::within(l,b.out(p),.4f).deep>0;}
            for(int j=i+1;j<n;j++)if(!s.bodies[j].led)one.push_back(touches(b,s.bodies[j]));
        }
    }
    const auto worst=[](vector<float>& v,const char* what,float most){std::sort(v.begin(),v.end());size_t in=0;for(float x:v)in+=x>.3f;printf("%-34s %5zu of %zu deeper than 3 cm, the deepest %.0f cm\n",what,in,v.size(),10*v.back());return v.back()<most;};
    bool good=worst(hull,"In the cabin section:",.5f);good&=worst(one,"In one another:",1.2f);
    good&=worst(him[0],"In Jack, from behind:",.6f);good&=worst(him[1],"In Jack, with his own eyes:",.6f);good&=worst(him[2],"In Jack, from the water line:",.6f);
    const int a=std::count(met.begin(),met.end(),1),b=std::count(hit.begin(),hit.end(),1);
    printf("%d pieces meet the cabin section and %d meet him. The fastest goes at %.1f m/s.\n",a,b,fast/10);
    assert(good&&a>3&&b>5&&fast<80);
    {const Afloat& a=floating();float in=0,far=0;                       // and what floats
     for(float t=0;t<=4.5f;t+=1/24.f)for(int i=0;i<Afloat::N;i++){const P p=a.at(i,t).at;const float r=a.things[i].r;
         for(int j=i+1;j<Afloat::N;j++)in=max(in,r+a.things[j].r-len(p-a.at(j,t).at));for(auto& o:Afloat::posts(t))in=max(in,o.r+r-Afloat::apart(p,o).x);
         far=max(far,len(a.at(i,t+1/24.f).at-p)*24);}
     printf("%d things float, %d times one struck another, %.0f cm deep at most, up to %.1f m/s.\n",Afloat::N,a.knocks,10*in,far/10);assert(in<.3f&&a.knocks>10&&far<20);}
    // The score knocks when the pieces do: the hardest blows, a fifth of a second apart.
    {auto all=d.clanks;std::stable_sort(all.begin(),all.end(),[](auto& a,auto& b){return a.force>b.force;});vector<Bodies::Clank> heard;
     for(const auto& c:all){if(c.at<.1f||c.at>5.6f||heard.size()==14)continue;bool room=true;for(auto& h:heard)room&=fabsf(h.at-c.at)>=.2f;if(room)heard.push_back(c);}
     std::sort(heard.begin(),heard.end(),[](auto& a,auto& b){return a.at<b.at;});
     std::ifstream f("score.py");std::stringstream text;text<<f.rdbuf();const string score=text.str();size_t at=score.find("\nKNOCKS = [");bool same=at!=string::npos;
     printf("KNOCKS = [");for(size_t i=0;i<heard.size();i++){const auto& c=heard[i];const bool iron=c.kind==Bodies::RIB||c.size>6;printf("%s(%.2f, \"%s\", %.2f, %.0f)",i?", ":"",c.at,iron?"iron":"box",c.force,c.where.x+0.f);
         float when;same=same&&(at=score.find('(',at+1))!=string::npos&&sscanf(score.c_str()+at,"(%f",&when)==1&&fabsf(when-c.at)<.02f;}
     puts("]");assert(same&&"KNOCKS in score.py must be the line above");}
    // All of it goes down, and no piece faster than its weight lets it.
    for(int i=0;i<n;i++)if(!d.bodies[i].led){const V v=pose(pictures-1,i).at-pose(from,i).at;assert(dot(v,d.down)>0);}
}
