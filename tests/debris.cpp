// What drifts and goes down round Jack at the beginning (src/debris.h): nothing goes through anything. He, the cabin and
// the lenses are in one place for all three films (src/plunge.h).
#include "pipeline.h"
#include <cassert>
#include <fstream>
#include <sstream>
using std::string;
using namespace Crash;
// How much of a picture these places go round.
static float spread(vector<P> p){
    std::sort(p.begin(),p.end(),[](P a,P b){return a.x<b.x||(a.x==b.x&&a.y<b.y);});vector<P> h;const auto left=[](P a,P b,P c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)>0;};
    for(int side=0;side<2;side++){const size_t from=h.size();for(P q:p){while(h.size()>from+1&&!left(h[h.size()-2],h.back(),q))h.pop_back();h.push_back(q);}h.pop_back();std::reverse(p.begin(),p.end());}
    float a=0;for(size_t i=0;i<h.size();i++){const P u=h[i],v=h[(i+1)%h.size()];a+=.5f*(u.x*v.y-u.y*v.x);}return a;
}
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
    {   // The pearls slip off their string one after another while it can be seen, and go through nothing. The thread does not stretch.
        const Necklace& g=d.string;float in=0,close=0,longest=0;const auto on=[&](float t){int k=0;for(auto& b:g.beads)k+=b.left>t;return k;};int most=0;
        for(float t=0;t<5.9f;t+=1/24.f){
            s.lead(t-1e-3f,1e-3f);s.hull=section(t);for(int i=0;i<n;i++)if(!s.bodies[i].led){const auto q=d.pose(i,t);s.bodies[i].at=q.at;s.bodies[i].turn=q.turn;}
            most=max(most,on(t)-on(t+1/24.f));float l=0;for(int i=1;i<g.NODES;i++){const V v=g.at(i,t)-g.at(i-1,t);l+=sqrtf(dot(v,v));}longest=max(longest,l);
            for(int i=0;i<g.BEADS;i++){const V p=g.at(g.NODES+i,t);const float r=g.beads[i].r;in=max(in,s.around(p,r).deep);for(auto& b:s.bodies)in=max(in,Bodies::within(b,p,r).deep);
                for(int j=0;j<i;j++){const V v=p-g.at(g.NODES+j,t);close=max(close,r+g.beads[j].r-sqrtf(dot(v,v)));}}}
        printf("The string has %d pearls at the beginning, %d at 1.5 s and %d in the end, never more than %d off at once. They are %.0f mm deep in things at most and %.0f mm in one another.\n",on(0),on(1.5f),on(6),most,100*in,100*close);
        assert(on(0)-on(1.5f)>=6&&on(6)<on(0)/2+4&&on(6)>6&&most<=3&&in<.12f&&close<.06f&&longest<g.LONG*1.04f&&longest>g.LONG*.8f);
        // And he sees it as in the owner's clip, by the table of its tracks: from one pearl to the next .016 to .028 of the width of the picture.
        int sees=0,as=0;
        for(float t=0;t<3;t+=1/24.f){const Sight l=eyes(t);vector<float> gap;P was;int k=-9;for(int i=0;i<g.BEADS;i++){if(g.beads[i].left<=t)continue;const V v=g.at(g.NODES+i,t)-l.eye;const float z=dot(v,l.ahead);const P p{dot(v,l.right)*Crash::LENS/z,dot(v,l.up)*Crash::LENS/z};if(z<1||fabsf(p.x)>960||fabsf(p.y)>408)continue;if(k==i-1)gap.push_back(len(p-was)/1920);was=p;k=i;}
            if(gap.size()<9)continue;
            sees++;std::sort(gap.begin(),gap.end());const float mid=gap[gap.size()/2];as+=mid>.012f&&mid<.032f;}
        printf("He has most of it before him for %d frames, and for %d it is as large as in the clip.\n",sees,as);assert(sees>=36&&as>=10);}
    {   // The engine hangs until it tears, then goes down before his eyes, nose first and no faster than 2.8 tonnes do.
        const int e=d.engine_;const auto y=[&](float t){return d.pose(e,t).at.y;};int sees=0,follows=0;float fast=0;
        assert(fabsf(y(0)-y(d.SWINGS))<.5f&&y(d.TEARS+1.5f)<y(d.TEARS)-35);
        for(float t=0;t<5.9f;t+=1/24.f){fast=max(fast,(y(t)-y(t+1/24.f))*24);if(t<d.TEARS)continue;for(int k=0;k<2;k++){const Sight l=k?after(t):eyes(t);const V v=d.pose(e,t).at-l.eye;const float z=dot(v,l.ahead);(k?follows:sees)+=z>10&&fabsf(dot(v,l.right)/z*Crash::LENS)<960&&fabsf(dot(v,l.up)/z*Crash::LENS)<408;}}
        const auto p=d.pose(e,d.TEARS+1.2f);const V nose=p.turn.rotate({-1,0,0});printf("The engine goes down at %.1f m/s. He sees it for %d frames, the lens behind him for %d.\n",fast/10,sees,follows);
        assert(fast>45&&fast<80&&nose.y<-.6f&&sees>=8&&follows>=12);
        std::ifstream f("score.py");std::stringstream text;text<<f.rdbuf();char line[60];snprintf(line,60,"\nENGINE = %.2f, %.2f\n",d.SWINGS,d.TEARS);assert(text.str().find(line)!=string::npos);}
    {const Afloat& a=floating();float in=0,far=0;                       // What floats, as he comes up, as he swims through it, and until long after
     for(float t:{0.f,.7f,1.4f,2.1f,2.8f,3.5f,4.2f,4.8f,5.6f,6.4f,7.2f,8.f,8.8f,9.6f,20.f,45.f,80.f,115.f}){const auto moving=Afloat::posts(t);for(int i=0;i<Afloat::N;i++){const P p=a.at(i,t).at;const float r=a.things[i].r;
         for(int j=i+1;j<Afloat::N;j++)in=max(in,r+a.things[j].r-len(p-a.at(j,t).at));
         for(auto& o:moving)in=max(in,o.r+r-Afloat::apart(p,o).x);
         for(auto& o:a.rocks)in=max(in,o.r+r-Afloat::apart(p,o).x);
         far=max(far,len(a.at(i,t+1/24.f).at-p)*24);}}
     printf("%d things float, %d times one struck another, %.0f cm deep at most, up to %.1f m/s.\n",Afloat::N,a.knocks,10*in,far/10);assert(in<.3f&&a.knocks>10&&far<30);
     // It covers what a 707 covers, and is still there once the shot has changed. The whole of it goes with the slick.
     for(float t:{0.f,Slick::BEGINS,30.f,110.f}){P mid;for(int i=0;i<Afloat::N;i++)mid=mid+a.at(i,t).at/Afloat::N;const V w=Afloat::world(mid);const P s=Slick::spot(Slick::TAIL,t);vector<float> off;for(int i=0;i<Afloat::N;i++)off.push_back(len(a.at(i,t).at-mid)/10);
         std::sort(off.begin(),off.end());const float half=off[off.size()/2],most=off[off.size()*95/100];printf("%.0f s: half of it within %.0f m, nearly all within %.0f, %.0f m from the tail\n",t,half,most,len(P{w.x,w.z}-s)/10);assert(half>25&&half<80&&most>90&&most<220&&len(P{w.x,w.z}-s)<450);}
     // Some of all that the passengers had is there, and the place is the one of the slick.
     vector<int> kinds(Afloat::KINDS);for(auto& g:a.things)kinds[g.kind]++;for(int k:kinds)assert(k>0);
     const V tail=Afloat::world({Slick::TAIL.x,-Slick::TAIL.y});const P s=Slick::spot(Slick::TAIL,0);assert(len(P{tail.x,tail.z}-s)<.1f&&len(Afloat::from(tail)-P{Slick::TAIL.x,-Slick::TAIL.y})<.1f);}
    {   // Nothing hides from Jack what he sees: a piece may cross his picture, not fill it.
        float most=0;for(int f=0;f<144;f++){const float t=f/24.f;const Sight l=eyes(t);const int k=min(pictures-1,int((t-s.BEGINS)/s.FRAME+.5f));
            for(int i=0;i<n;i++){const auto& b=d.bodies[i];if(b.led||i==int(d.engine_))continue;const auto& q=pose(k,i);vector<P> seen;bool behind=false;
                for(int c=0;c<8;c++){const V p=q.at+q.turn.rotate({(c&1?1:-1)*b.half.x,(c&2?1:-1)*b.half.y,(c&4?1:-1)*b.half.z})-l.eye;const float z=dot(p,l.ahead);if(z<.8f){behind=true;break;}
                    const float x=clamp(dot(p,l.right)/z*Crash::LENS,-960.f,960.f),y=clamp(dot(p,l.up)/z*Crash::LENS,-408.f,408.f);seen.push_back({x,y});}
                if(!behind)most=max(most,spread(seen)/(1920*816));}}
        printf("No piece covers more than %.0f%% of what Jack sees.\n",100*most);assert(most<.25f);
        // The engine comes at him, as in the owner's clip, where it covers two fifths of the picture and more for over half a second. So it is
        // measured by itself, with its true shape. While it hangs it leaves him the fire and the pearls, and it is by before the city is all
        // under him.
        float whole=0,first=9,last=0;for(int f=0;f<144;f++){const float t=f/24.f;const Sight l=eyes(t);const auto q=d.pose(d.engine_,t);vector<P> seen;
            for(auto& e:d.bodies[d.engine_].whole.face)for(V x:{e.a,e.a+e.e,e.a+e.f}){const V p=q.at+q.turn.rotate(x)-l.eye;const float z=dot(p,l.ahead);if(z>1)seen.push_back({clamp(dot(p,l.right)/z*Crash::LENS,-960.f,960.f),clamp(dot(p,l.up)/z*Crash::LENS,-408.f,408.f)});}
            const float is=seen.size()<3?0:spread(seen)/(1920*816);whole=max(whole,is);if(is>.25f){first=min(first,t);last=t;}}
        printf("The engine covers %.0f%% at most, and over a quarter from %.2f to %.2f s.\n",100*whole,first,last);assert(whole>.30f&&whole<.45f&&first>d.SWINGS&&last<4.05f);}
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
