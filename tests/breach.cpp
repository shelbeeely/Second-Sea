// The bay of the tunnel that the tail of DF-0301 breaks (src/breach.h).
#include "breach.h"
#include <cassert>
#include <fstream>
#include <sstream>
using std::string;
static const float SINKS=53.3f,GAP=5.1f;                                // as shots/arrival.json has it
int main(){
    Breach s(SINKS,GAP);const int n=s.bodies.size(),pictures=s.track.size()/n;const auto pose=[&](int f,int i){return s.track[size_t(f)*n+i];};
    // Every process and every camera works out the same.
    {const Breach again(SINKS,GAP);assert(again.track.size()==s.track.size());
     for(size_t i=0;i<s.track.size();i++){const auto &a=s.track[i],&b=again.track[i];assert(dot(a.at-b.at,a.at-b.at)==0&&a.turn.w==b.turn.w&&dot(a.turn.v-b.turn.v,a.turn.v-b.turn.v)==0);}}
    // It is whole until the tail is there, and nothing hangs in its place for good.
    int early=0;for(int i=0;i<n;i++){early+=s.freed[i]<-1.1f;assert(s.freed[i]<2);
        for(int f=0;f<pictures&&s.BEGINS+(f+1)*s.FRAME<s.freed[i];f++){const V d=pose(f,i).at-pose(0,i).at;assert(dot(d,d)==0);}}
    assert(early==0);
    // Nothing goes through anything. A splinter may stick in the silt; the hull, the deck and the arches are hard.
    vector<float> deep[5];float fast=0;int awake=0,late=0;
    for(int f=0;f<pictures;f++){const float t=s.BEGINS+f*s.FRAME;s.h=s.hull(t,s.FRAME/s.STEPS);
        for(int i=0;i<n;i++){
            auto& b=s.bodies[i];b.at=pose(f,i).at;b.turn=pose(f,i).turn;assert(std::isfinite(b.at.x+b.at.y+b.at.z+b.turn.w)&&fabsf(b.turn.inner(b.turn)-1)<1e-3f);
            if(f){const V d=b.at-pose(f-1,i).at;const float v=sqrtf(dot(d,d))/s.FRAME;fast=max(fast,v);if(t>16){late++;awake+=v>1;}}
            if(t>s.freed[i]+.1f)for(V p:b.points){const auto c=s.around(b.out(p),0);deep[c.what].push_back(c.deep);}
        }}
    const char* what[]={"","ground","deck","arches","hull"};const float most[]={0,1.6f,1.f,1.f,.5f};
    const size_t all=deep[0].size();
    for(int k=1;k<5;k++){auto& d=deep[k];if(d.empty())continue;std::sort(d.begin(),d.end());const float worst=d[d.size()*99/100];printf("In the %s: %.1f in a hundred points, up to %.0f cm\n",what[k],100.f*d.size()/all,worst*10);assert(worst<most[k]);}
    printf("The fastest goes at %.1f m/s. At the end %.0f in a hundred still move.\n",fast/10,100.f*awake/late);
    assert(fast<90&&awake<.12f*late);
    // Afterwards, should the film ever be longer: the same collapse, gone on with until all of it lies still, and the tail with it.
    {const Breach on(SINKS,GAP,Breach::LIES);const int far=on.track.size()/n-1;const auto then=[&](int f,int i){return on.track[size_t(f)*n+i].at;};
     for(int i=0;i<n;i++){const V d=then(pictures-1,i)-pose(pictures-1,i).at;assert(dot(d,d)==0);}
     int moves=0;for(int i=0;i<n;i++){const V d=then(far,i)-then(far-24,i);moves+=dot(d,d)>.09f;}
     const auto end=Flight::resting();float strays=0;for(float after:{4.f,30.f,600.f}){const auto p=Flight::sliding(after);for(V d:{p.at-end.at,(p.x-end.x)*150,(p.y-end.y)*150})strays=max(strays,sqrtf(dot(d,d)));}
     printf("After %.0f s %d of %d pieces still move. The tail is %.1f cm from its last place then and ten minutes later\n",Breach::LIES,moves,n,10*strays);assert(moves<=.02f*n&&strays<.1f);}
    // A pane that sinks broad side on comes to the speed that its weight and the water give it.
    for(auto& b:s.bodies)if(b.kind==Breach::GLASS){
        Breach::Body p=b;p.at={0,900,0};p.turn={1,{}};p.move=p.spin={};for(int i=0;i<1440;i++)s.fall(p,99,1/240.f);
        const float known=sqrtf(2*2*p.half.y*.9f*Bubble::G*(p.density-1)/1.2f);printf("A pane sinks at %.2f m/s, by its drag %.2f\n",-p.move.y/10,known/10);assert(fabsf(-p.move.y/known-1)<.03f);break;}
    // What the score knocks on is what knocks: score.py has the hardest blows of iron and stone, a quarter of a second apart.
    auto hard=s.clanks;std::stable_sort(hard.begin(),hard.end(),[](auto& a,auto& b){return a.force>b.force;});vector<Breach::Clank> heard;
    for(const auto& c:hard){
        if(c.kind==Breach::GLASS||c.at<.15f||c.at>3.2f||heard.size()==12)continue;
        bool room=true;for(auto& h:heard)room&=fabsf(h.at-c.at)>=(h.kind==c.kind||c.kind!=Breach::SLAB?.24f:.1f);
        if(room&&c.force>(c.kind==Breach::SLAB?1.4f:2.f))heard.push_back(c);}
    std::sort(heard.begin(),heard.end(),[](auto& a,auto& b){return a.at<b.at;});
    std::ifstream f("score.py");std::stringstream text;text<<f.rdbuf();const string all_=text.str();size_t at=all_.find("\nCLANKS = [");assert(at!=string::npos);
    bool same=true;printf("CLANKS = [");for(size_t i=0;i<heard.size();i++){
        const auto& c=heard[i];const bool stone=c.kind==Breach::SLAB;printf("%s(%.2f, \"%s\", %.1f, %.0f)",i?", ":"",c.at,stone?"stone":"iron",c.force,c.where.x+0.f);
        float when,force,x;char kind[8]={};at=all_.find('(',at+1);same&=sscanf(all_.c_str()+at,"(%f, \"%5[a-z]\", %f, %f)",&when,kind,&force,&x)==4&&fabsf(when-c.at)<.02f&&(string(kind)=="stone")==stone;}
    puts("]");
    assert(same&&"score.py knocks at other moments: CLANKS there must be the line above");
}
