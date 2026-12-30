// What drifts and goes down round Jack at the beginning (src/debris.h): nothing goes through anything. He, the cabin and
// the lenses are in one place for all three films (src/plunge.h).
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
    Debris s=d;const int limbs=s.limb.size(),seated=s.seats_+std::count_if(s.bodies.begin()+s.seats_,s.bodies.end(),[](auto& b){return b.led;}),from=int((0-s.BEGINS)/s.FRAME+.5f);
    vector<float> hull,one,him,rows;vector<char> met(n),hit(n);float fast=0;
    const auto touches=[&](const Bodies::Body& a,const Bodies::Body& b){                // how far one is in the other
        const V away=a.at-b.at;const float reach=a.size+b.size+a.r+b.r+1;if(dot(away,away)>reach*reach)return 0.f;
        float deep=0;for(int k=0;k<2;k++){const auto &p=k?b:a,&q=k?a:b;for(V x:p.points)deep=max(deep,Bodies::within(q,p.out(x),0).deep);}return deep;};
    for(int f=0;f<pictures;f++){
        const float t=s.BEGINS+f*s.FRAME;
        for(int i=0;i<n;i++){auto& b=s.bodies[i];if(b.led)continue;b.at=pose(f,i).at;b.turn=pose(f,i).turn;
            assert(std::isfinite(b.at.x+b.at.y+b.at.z)&&fabsf(b.turn.inner(b.turn)-1)<1e-3f);
            if(f){const V v=b.at-pose(f-1,i).at;fast=max(fast,sqrtf(dot(v,v))/s.FRAME);}}
        if(f<from)continue;                                            // what lay in the way at first has been pushed aside
        s.lead(t-1e-3f,1e-3f);s.hull=section(t);
        for(int i=0;i<n;i++){
            const auto& b=s.bodies[i];if(b.led)continue;
            for(V p:b.points){const float deep=s.around(b.out(p),b.r+.4f).deep;met[i]|=deep>0;hull.push_back(max(0.f,deep-b.r-.4f));}
            for(int k=s.seats_;k<seated;k++)rows.push_back(touches(b,s.bodies[k]));
            for(int k=0;k<limbs;k++){const auto& l=s.bodies[s.limbs+k];const float deep=touches(b,l);him.push_back(deep);
                for(V p:b.points)hit[i]|=Bodies::within(l,b.out(p),.4f).deep>0;}
            for(int j=i+1;j<n;j++)if(!s.bodies[j].led)one.push_back(touches(b,s.bodies[j]));
        }
    }
    const auto worst=[](vector<float>& v,const char* what,float most){std::sort(v.begin(),v.end());size_t in=0;for(float x:v)in+=x>.3f;printf("%-34s %5zu of %zu deeper than 3 cm, the deepest %.0f cm\n",what,in,v.size(),10*v.back());return v.back()<most;};
    bool good=worst(hull,"In the cabin section:",.5f);good&=worst(one,"In one another:",1.2f);
    good&=worst(him,"In Jack:",.6f);good&=worst(rows,"In the seats and who sits there:",1.2f);
    const int a=std::count(met.begin(),met.end(),1),b=std::count(hit.begin(),hit.end(),1);
    printf("%d pieces meet the cabin section and %d meet him. The fastest goes at %.1f m/s.\n",a,b,fast/10);
    assert(good&&a>3&&b>5&&fast<80);
    {   // He floats clear of the seats and the walls until the cabin has gone from round him, and so does the lens behind him.
        float seat=0,wall=0,lens=1e9f,man=1e9f;
        for(float t=0;t<6;t+=1/24.f){s.lead(t-1e-3f,1e-3f);s.hull=section(t);const V eye=after(t).eye;
            for(int k=0;k<limbs;k++){const auto& l=s.bodies[s.limbs+k];for(V p:l.points){wall=max(wall,s.around(l.out(p),l.r).deep);for(int i=s.seats_;i<seated;i++)seat=max(seat,Bodies::within(s.bodies[i],l.out(p),l.r).deep);
                const V d=l.out(p)-eye;man=min(man,sqrtf(dot(d,d))-l.r);}}
            for(int i=s.seats_;i<seated;i++)seat=max(seat,Bodies::within(s.bodies[i],eye,.5f).deep);
            // It keeps him in the picture, from the first to the last.
            {const Sight l=after(t);V chest;for(int k=0;k<limbs;k++)chest+=s.bodies[s.limbs+k].at*(1.f/limbs);const V d=chest-l.eye;const float z=dot(d,l.ahead);assert(z>0&&fabsf(dot(d,l.right)/z*Crash::LENS)<700&&fabsf(dot(d,l.up)/z*Crash::LENS)<340);}
            lens=min(lens,s.around(eye,.5f).deep>0?0.f:1.f);assert(eye.y<-5&&eyes(t).eye.y<-3);}
        printf("He is %.0f cm deep in a seat or a passenger at most and %.0f cm in a wall. The lens behind him is never nearer to him than %.0f cm%s.\n",10*seat,10*wall,10*man,lens>0?" and touches nothing":", and goes through the wall");
        assert(seat<1.5f&&wall<1&&lens>0&&man>5);
        // The lens at the water line is where the wide film has it.
        const View v=Cut(39.65f*FPS,-1,60).view();const V at=placed(SPLIT),right=wayOut({1,0,0});assert(fabsf(at.x-v.eye.x)<1&&fabsf(at.z-v.eye.z)<1&&dot(right,v.right)>.9999f);
        // It burns over the open end of the cabin.
        const Blaze fire(fuel("build/cache"),Slick::PLACES[Slick::HIS],-6,SEA,[](P){return 0.f;});const Section h=section(0);const V over=h.at+h.x*(-h.at.y/h.x.y);float lit=0;for(int i=0;i<200;i++){const V w=placed(over+V{60*(rnd(i)-.5f),0,60*(rnd(i+999)-.5f)});lit+=fire.film({w.x,w.z}).lit/200;}
        printf("%.0f%% of the water before that end burns.\n",100*lit);assert(lit>.15f);}
    {const Afloat& a=floating();float in=0,far=0;                       // and what floats
     for(float t=0;t<=4.5f;t+=1/24.f)for(int i=0;i<Afloat::N;i++){const P p=a.at(i,t).at;const float r=a.things[i].r;
         for(int j=i+1;j<Afloat::N;j++)in=max(in,r+a.things[j].r-len(p-a.at(j,t).at));
         for(auto& o:Afloat::posts(t))in=max(in,o.r+r-Afloat::apart(p,o).x);
         far=max(far,len(a.at(i,t+1/24.f).at-p)*24);}
     printf("%d things float, %d times one struck another, %.0f cm deep at most, up to %.1f m/s.\n",Afloat::N,a.knocks,10*in,far/10);assert(in<.3f&&a.knocks>10&&far<20);}
    {   // Nothing hides from Jack what he sees: a piece may cross his picture, not fill it.
        float most=0;for(int f=0;f<144;f++){const float t=f/24.f;const Sight l=eyes(t);const int k=min(pictures-1,int((t-s.BEGINS)/s.FRAME+.5f));
            for(int i=0;i<n;i++){const auto& b=d.bodies[i];if(b.led)continue;const auto& q=pose(k,i);float x0=960,x1=-960,y0=408,y1=-408;bool behind=false;
                for(int c=0;c<8;c++){const V p=q.at+q.turn.rotate({(c&1?1:-1)*b.half.x,(c&2?1:-1)*b.half.y,(c&4?1:-1)*b.half.z})-l.eye;const float z=dot(p,l.ahead);if(z<.8f){behind=true;break;}
                    const float x=clamp(dot(p,l.right)/z*Crash::LENS,-960.f,960.f),y=clamp(dot(p,l.up)/z*Crash::LENS,-408.f,408.f);x0=min(x0,x);x1=max(x1,x);y0=min(y0,y);y1=max(y1,y);}
                if(!behind&&x1>x0&&y1>y0)most=max(most,(x1-x0)*(y1-y0)/(1920*816));}}
        printf("No piece covers more than %.0f%% of what Jack sees.\n",100*most);assert(most<.25f);}
    // The score knocks when the pieces do: the hardest blows, no two of them close together.
    {auto all=d.clanks;std::stable_sort(all.begin(),all.end(),[](auto& a,auto& b){return a.force>b.force;});vector<Bodies::Clank> heard;
     for(const auto& c:all){if(c.at<.1f||c.at>5.6f||c.size<.5f||heard.size()==9)continue;bool room=true;for(auto& h:heard)room&=fabsf(h.at-c.at)>=.45f;if(room)heard.push_back(c);}
     std::sort(heard.begin(),heard.end(),[](auto& a,auto& b){return a.at<b.at;});
     std::ifstream f("score.py");std::stringstream text;text<<f.rdbuf();const string score=text.str();size_t at=score.find("\nKNOCKS = [");bool same=at!=string::npos;
     printf("KNOCKS = [");for(size_t i=0;i<heard.size();i++){const auto& c=heard[i];const bool iron=(c.kind==Bodies::RIB&&c.size>2)||c.size>6;printf("%s(%.2f, \"%s\", %.2f, %.0f)",i?", ":"",c.at,iron?"iron":"box",c.force,c.where.x+0.f);
         float when;same=same&&(at=score.find('(',at+1))!=string::npos&&sscanf(score.c_str()+at,"(%f",&when)==1&&fabsf(when-c.at)<.02f;}
     puts("]");assert(same&&"KNOCKS in score.py must be the line above");}
    // All of it goes down but what he takes up with him on his arms, and no piece faster than its weight lets it.
    for(int i=0;i<n;i++)if(!d.bodies[i].led){const V v=pose(pictures-1,i).at-pose(from,i).at;if(i>=int(d.pistol))assert(dot(v,d.down)>0||hit[i]);}
}
