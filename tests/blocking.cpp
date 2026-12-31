#include "abyss.h"
#include "title.h"
#include "lighthouse.h"
#include "descent.h"
#include <cassert>
#include <limits>
// Blocking checks on the authored motion, before any pixel is shaded. They use
// projected sample points and make no claim about every triangle or occluder.
// A whale that jumps between two frames of the same shot is a broken curve.
void continuous(const Cut& a,const Cut& b){
    if(a.shot!=b.shot)return;
    for(size_t i=0;i<a.whales.size();i++){
        P step=b.whales[i].nose-a.whales[i].nose;
        // While the lens goes into her eye she grows round it, and it is the eye that has to be steady.
        if(b.near>0)assert(len(b.iris-a.iris)<12&&b.whales[i].length/a.whales[i].length<1.09f);
        else assert(len(step)<46);
        assert(fabsf(b.whales[i].pitch-a.whales[i].pitch)<.08f);
    }
    // Two cuts of the wide film: from the storm to the steps, and from there to the city.
    if((a.t<Cut::STEPS&&b.t>=Cut::STEPS)||(a.t<36&&b.t>=36))return;
    if(a.shot==6)assert(fabsf(b.line-a.line)<14&&fabsf(b.horizon-a.horizon)<10);
    // Before the city the lens holds still between the cuts (owner, 2026-12-31), and the light on the tower does not jump.
    const bool back=a.shot==6&&b.t<36;
    if(back){const V go=b.view().eye-a.view().eye;assert(dot(go,go)<sq(.1f));}
    if(back)assert(b.size==a.size && b.lens==a.lens && b.horizon==a.horizon && b.yaw==a.yaw && b.rain>.95f && fabsf(b.cover-a.cover)<.03f);
    if(a.shot==6&&!back&&a.t>=36&&b.t<39)assert(len(b.lamp-a.lamp)<12&&fabsf(b.size/a.size-1)<.006f&&fabsf(b.lens-a.lens)<4&&
        fabsf(b.rain-a.rain)<.02f&&fabsf(b.gale-a.gale)<.02f&&fabsf(b.skyX-a.skyX)<2&&fabsf(b.cover-a.cover)<.03f);
}
// Never a flat cut-out sliding across the frame: she turns as she goes by.
void attitude(){
    assert(Cut(1160).whales[0].tilt>.4f&&Cut(1160).whales[0].tilt>Cut(1547).whales[0].tilt+.3f);    // from above her to below, as she goes by
    assert(Cut(1180).whales[0].yaw-Cut(1290).whales[0].yaw>.15f);            // and away
}
// The horizon sits above the lens waterline and both whales are under the line.
// The mother comes in from the left and goes on among the towers until the haze has her.
// The calf never swims through a word.
void tableau(){
    const int end=1044+RIDE*FPS;
    for(int f=990;f<end;f++){
        Cut cut(f);
        assert(cut.line>cut.horizon+30&&cut.line<470);
        assert(cut.whales[0].nose.y>cut.line&&cut.whales[1].nose.y>cut.line);
    }
    // To the scale of the city: where each of them swims, a grown whale of some thirty metres and a
    // young one of sixteen, no faster than a whale can. Without a
    // ride to go by, a second of the clock is 3.01 of the film. Ten units of the city are a metre.
    assert(Cut(1140).whales[0].nose.x<0&&Cut(1200).whales[0].nose.x>100);
    for(int f=WIDE+145;f<end;f++){
        const Cut c(f),was(f-1);if(c.shot!=6||was.shot!=6)continue;
        for(int k=0;k<2;k++){
            const Whale &a=c.whales[k],&b=was.whales[k];const float z=a.among,unit=len(c.town.project({600,200,z})-c.town.project({500,200,z}))/100,metres=a.length/unit/10;
            if(len(a.nose-b.nose)/unit/10/3.01f*FPS>=10)printf("Whale %d goes %.1f m/s at %d.\n",k,len(a.nose-b.nose)/unit/10/3.01f*FPS,f);
            assert(k?metres>13&&metres<18:metres>27&&metres<33);assert(len(a.nose-b.nose)/unit/10/3.01f*FPS<10);
        }
        assert(c.whales[0].nose.x>was.whales[0].nose.x);
    }
    // It is light before the sign is out of the water, and stays so.
    assert(Hoist::clears(-69)>Hoist::OPENS+.6f);
    for(int f=onClock(15);f<=onClock(107);f++)assert(Cut(f).fade()==1);
    // The calf comes out from behind the mountain and goes on eastward, high among the towers:
    // under the water line, and over the names and the great bell.
    for(int f=1140;f<end;f++){
        const Cut c(f),was(f-1);if(c.shot!=6||was.shot!=6)continue;const Whale& a=c.whales[1];
        assert(a.nose.x>was.whales[1].nose.x+1.5f&&a.nose.y-.13f*a.length>c.line&&a.nose.y<c.town.project(Sights::SIGNS[1].at).y);
        assert(a.among<c.whales[0].among);
    }
    assert(Cut(COUNT-1).fade()==1&&Cut(onClock(0)).fade()==0&&Cut(onClock(33)).fade()==1);assert(Cut(onClock(144)).fade()==1);
}
// The film is made of whole pieces of the clock, and no picture of it comes twice.
void edit(){
    vector<int> seen(COUNT);
    for(int i=0;i<FRAMES;i++)assert(++seen[onClock(i)]==1);
    assert(FRAMES==1188&&onClock(504)==864&&onClock(FRAMES-1)==COUNT-1);
}
// From the city up to the wreck, and from there to the full tower.
void answer(){
    const Cut city(EDIT[0].from+EDIT[0].count-1),storm(Cut::marks[1]);
    assert(city.whales.empty() && city.city>.99f);
    assert(storm.opens && storm.lamp.x>800 && storm.lamp.x<1500);         // beside the tail in its fire
    // The whole tower stands in the picture until the last stroke has struck.
    for(int i=252;i<=324;i++){const Cut c(onClock(i));assert(c.lamp.y>100&&c.lamp.y+375*c.size<HEIGHT);}
}
// Jack swims in, his eyes over the water, and then his feet stay on the stone of the steps up to the door.
void swim(){
    V was{};
    for(int i=252;i<504;i++){
        Plate plate(onClock(i),320,"build/cache");assert(Swim::on(plate.c));
        const auto m=Swim::man(plate);const float s=plate.c.t-Swim::FROM;const V eye=Swim::eyes(plate,s).eye;
        if(i>252&&sqrtf(dot(eye-was,eye-was))*FPS>=75)printf("He goes %.1f m/s at %d.\n",sqrtf(dot(eye-was,eye-was))*FPS/10,i);
        if(i>252)assert(sqrtf(dot(eye-was,eye-was))*FPS<75);
        assert(eye.y>m.water+.5f);
        was=eye;
        // By the island it is one sea, whichever lens looks. Until 2026-12-31 it was held down before his own, by up to 25 cm.
        if(i>=280&&i%8==0){Swim::look(plate,eye,0,900,400);assert(fabsf(SEA+plate.ocean.height({m.hip.x,m.hip.z},9)-m.water)<.1f);}
    }
    const V door=Swim::way(10.4f);assert(fabsf(door.y+342.1f)<1&&hypotf(door.x-56.5f,door.z+2)<1);
}
// His boots are on the stone while they carry him, his hands on the lowest steps, and at last his right hand on the door.
void touches(){
    if(!world().imported()){puts("No tower from the game: nothing for his boots to stand on.");return;}
    auto at=[](float s){return Plate(onClock(252+int(lroundf(s*FPS))),320,"build/cache");};
    auto body=[](const Plate& p,bool left,bool boot,auto&& f){
        const float s=p.c.t-Swim::FROM;const auto m=Swim::man(p);const auto& r=Jack::rig();const auto pos=r.positions(Jack::Motion::Travel,s-Swim::CLIP,m.look);
        const int j=(boot?5:20)+(left?0:boot?4:26);
        for(unsigned i=0;i<r.count;i++)if((boot?r.vertices[i].joint[0]>=j&&r.vertices[i].joint[0]<j+2:r.vertices[i].joint[0]>=j&&r.vertices[i].joint[0]<j+21)&&r.vertices[i].w[0]>40000)f(m.hip+m.out(pos[i]));
    };
    // How far the lowest part of it is over the stone.
    auto over=[&](const Plate& p,bool left,bool boot){
        float gap=1e9f;
        body(p,left,boot,[&](V q){Hit h;if(p.set.nearest(q+V{0,4,0},{0,-1,0},h))gap=min(gap,h.t-4);});return gap;
    };
    for(int k=0;k<9;k++){
        const float s=Swim::FIRST+Swim::STEP*(k+.62f);const Plate p=at(s);const float gap=over(p,k%2,true);
        printf("Boot %d is %+.1f cm over the stone at %.2f s.\n",k,gap*10,s);assert(fabsf(gap)<.6f);
    }
    for(bool left:{true,false}){const Plate p=at(5.75f);const float gap=over(p,left,false);printf("His %s hand is %+.1f cm over the step.\n",left?"left":"right",gap*10);assert(fabsf(gap)<.9f);}
    {
        const Plate p=at(10.2f);float gap=1e9f;
        body(p,false,false,[&](V q){Hit h;if(p.set.nearest(q+V{4,0,0},{-1,0,0},h))gap=min(gap,h.t-4);});printf("His hand is %+.1f cm from the door.\n",gap*10);assert(fabsf(gap)<.6f);
    }
}
// The lowest steps are under water, whatever the storm does, and the upper half of the flights is not (owner, 2026-12-31).
void drowns(){
    constexpr float r=.70710678f;float low=1e9f,high=-1e9f,off=0;
    for(int i=252;i<504;i+=3){
        const Plate p(onClock(i),320,"build/cache");const Ocean& o=p.ocean;
        for(int e:{-1,1})for(float w:{58.f,66.f,74.f}){
            const auto at=[&](float a){return P{(w-a)*r,World::MIDST+e*(w+a)*r};};const auto step=[](float a){return World::TREAD+World::RISE/World::RUN*(World::FLIGHT-a);};
            const float foot=o.height(at(World::FLIGHT),6);low=min(low,foot);high=max(high,foot);
            for(float a:{World::FLIGHT,World::FLIGHT-1.5f})assert(SEA+o.height(at(a),6)>step(a));
            assert(SEA+o.height(at(-15),6)<step(-15)-3);
        }
        // The slope of the sea is that of its height there too, where the bottom flattens it.
        for(float d:{60.f,140.f,210.f,300.f}){const P q{.6f*d,.8f*d};const V s=o.rolling(q);constexpr float h=.5f;
            off=max(off,max(fabsf(s.x-(o.rolling({q.x+h,q.y}).z-o.rolling({q.x-h,q.y}).z)/(2*h)),fabsf(s.y-(o.rolling({q.x,q.y+h}).z-o.rolling({q.x,q.y-h}).z)/(2*h))));}
    }
    printf("At the foot of the map's steps the sea stands %.1f to %.1f m over its mean. Its slope is right to %.3f.\n",low/10,high/10,off);assert(low>-1&&high<16&&off<.03f);
}
// Both flights stand on the islet: where a trough of the storm bares their foot there is rock, not nothing. No rock
// comes through a step, and he swims in without touching any.
void stands(){
    if(!world().imported())return;
    const Mesh& m=world().tower;constexpr float r=.70710678f;int rock=0;
    // The two RockSmallB actors break the surface and intersect their support.
    for(unsigned id:{1090u,1091u}){
        int faces=0;float high=-1e9f,overlap=-1e9f;
        for(size_t i=0;i<m.skin.size();i++)if(m.skin[i].mat==BASALT&&m.skin[i].id==id){
            const V v=m.face[i].a;
            ++faces;high=max(high,v.y);overlap=max(overlap,World::isle({v.x,v.z})-v.y);
        }
        assert(faces==460&&high>SEA&&overlap>0);
    }
    for(float d:world().coastRadius)assert(d>40&&d<120);
    assert(world().shore({-48,-81})>85);
    for(int e:{-1,1})for(float z=0;z<=60;z+=1.5f)for(float y=-401;y<-368;y+=3){
        Hit h;assert(m.cast<false>({200,y,World::MIDST+e*z},{-1,0,0},h));const auto& s=m.skin[h.tri];
        assert(s.mat==BASALT||(s.mat==STONE&&s.id==40));rock+=s.mat==BASALT;                     // and not the wall behind the stairs
    }
    for(int e:{-1,1})for(float a=-15;a<=World::FLIGHT+18;a+=.8f)for(float w=60.6f;w<=73.5f;w+=1.6f){
        Hit h;assert(m.cast<false>({(w-a)*r,-335,World::MIDST+e*(w+a)*r},{0,-1,0},h));assert(m.skin[h.tri].mat!=BASALT);
        const float step=World::TREAD+World::RISE/World::RUN*(World::FLIGHT-a);assert(fabsf(-335-h.t-step)<1.6f);
    }
    float room=1e9f;
    for(float s=2;s<6.5f;s+=.125f){
        const Plate p(onClock(252+int(lroundf(s*FPS))),320,"build/cache");const auto man=Swim::man(p);const auto pos=Jack::rig().positions(Jack::Motion::Travel,p.c.t-Swim::FROM-Swim::CLIP,man.look);
        for(size_t i=0;i<pos.size();i+=5){const V q=man.hip+man.out(pos[i]);Hit h;if(m.cast<false>(q+V{0,25,0},{0,-1,0},h)&&m.skin[h.tri].mat==BASALT)room=min(room,h.t-25);}
    }
    printf("The stairs stand on rock at %d places from the sea, and he keeps %.0f cm from it.\n",rock,room*10);assert(rock>400&&room>0);
}
int main(){
    edit();answer();swim();touches();drowns();stands();
    float nearest=std::numeric_limits<float>::infinity();
    int closest=-1;float clear=1e9f;
    attitude();tableau();
    for(int i=0;i<FRAMES;i++){
        const int f=onClock(i);Cut cut(f);
        if(i)continuous(Cut(onClock(i-1)),cut);
        assert(*Cut::names[cut.shot]&&cut.shot!=0);     // nothing in the film comes from a stretch without a name
        assert((cut.opens||cut.u>=0) && cut.u<1 && cut.power>=0);
        assert(cut.whales.size()==size_t(cut.shot==6?2:0));
        if(f<864||f>=1044+RIDE*FPS)continue;
        Plate plate(f,320,"build/cache");
        Rorqual adult(plate,cut.whales[0]),calf(plate,cut.whales[1]);
        vector<P> edges;
        for(int j=0;j<=40;j++)for(int side:{-1,1})for(float e:{0.f,1.f}){
            edges.push_back(adult.fluke(j/40.f,e,side).xy());
            edges.push_back(adult.fin(j/40.f,2*e-1,side).xy());
            for(P q:{edges[edges.size()-2],edges.back(),calf.fluke(j/40.f,e,side).xy()})if(q.x>-40&&q.x<WIDTH+40)clear=min(clear,q.y-cut.line);
        }
        for(int j=0;j<=50;j++)for(int m:{-1,0,1}){
            P point=calf.body(j/54.f,1.57f*m).xy();
            assert(std::isfinite(point.x)&&std::isfinite(point.y));
            for(P q:{point,adult.body(j/54.f,1.57f*m).xy()})if(q.x>-40&&q.x<WIDTH+40)clear=min(clear,q.y-cut.line);
            if(point.x<-20||point.x>WIDTH+20)continue;                  // not in the picture yet
            for(P edge:edges){
                float dist=len(edge-point);
                if(dist<nearest){nearest=dist;closest=f;}
            }
        }
    }
    printf("The whales stay %.0f design pixels or more under the surface.\n",clear);assert(clear>8);       // neither ever breaks the surface
    printf("Closest sampled fin-to-calf distance is %.2f design pixels at frame %d.\n",nearest,closest);
    return nearest<18.f?1:0;
}
