#include "abyss.h"
#include "title.h"
#include "lighthouse.h"
#include "cetacean.h"
#include <cassert>
#include <limits>
// Blocking checks on the authored motion, before any pixel is shaded. They use
// projected sample points and make no claim about every triangle or occluder.
// A whale that jumps between two frames of the same shot is a broken curve.
void continuous(const Cut& a,const Cut& b){
    if(a.shot!=b.shot)return;
    for(size_t i=0;i<a.whales.size();i++){
        P step=b.whales[i].nose-a.whales[i].nose;
        assert(len(step)<46);
        assert(fabsf(b.whales[i].pitch-a.whales[i].pitch)<.08f);
    }
    if(a.shot==6)assert(fabsf(b.line-a.line)<14&&fabsf(b.horizon-a.horizon)<10);
}
// She has to leave the water and come back to it inside the shot.
void breach(){
    float start=0,top=1e9f,end=0;
    for(int f=360;f<540;f++){
        float y=Cut(f).whales[0].nose.y;
        if(f==360)start=y;
        top=min(top,y);end=y;
    }
    assert(start>Cut::line_y()&&end>Cut::line_y()&&top<Cut::line_y()-380);
}
// She turns as she falls: belly out before the slap, and never a flat cut-out
// sliding across the frame. Every shot of her has its own attitude.
void attitude(){
    assert(Cut(466).whales[0].roll-Cut(384).whales[0].roll>.7f);
    assert(Cut(1160).whales[0].tilt>.4f&&Cut(1420).whales[0].tilt<-.1f);    // from above her to below, as she goes by
    for(int f=1150;f<1430;f++)assert(Cut(f).whales[0].length>1150);          // as big as the frame can hold beside the rock
    assert(Cut(1180).whales[0].yaw-Cut(1290).whales[0].yaw>.15f);            // and away
}
// The horizon sits above the lens waterline and both whales are under the line.
// The mother goes by once, from one side to the other, and is out of the frame
// before the sign comes up. The calf never swims through a word.
void tableau(){
    const int title=int((Hoist::FROM+RIDE)*FPS),end=1044+RIDE*FPS;
    for(int f=990;f<end;f++){
        Cut cut(f);
        assert(cut.line>cut.horizon+30&&cut.line<470);
        assert(cut.whales[0].nose.y>cut.line&&cut.whales[1].nose.y>cut.line);
    }
    auto tail=[](const Whale& a){return a.nose.x-a.length*.96f;};
    assert(Cut(1150).whales[0].nose.x<0&&Cut(1200).whales[0].nose.x>100&&tail(Cut(title).whales[0])>WIDTH);
    for(int f=1001;f<end;f++)assert(Cut(f).whales[0].nose.x>Cut(f-1).whales[0].nose.x);
    for(int f=title;f<end;f++){
        Cut held(f);assert(held.fade()==1);
        assert(tail(held.whales[0])>WIDTH);
    }
    // The calf comes out from behind the mountain and goes on eastward, high among the towers:
    // under the water line, and over the names and the great bell.
    for(int f=1140;f<end;f++){
        const Cut c(f),was(f-1);if(c.shot!=6||was.shot!=6)continue;const Whale& a=c.whales[1];
        assert(a.nose.x>was.whales[1].nose.x+1.5f&&a.nose.y-.13f*a.length>c.line&&a.nose.y<c.town.project(Sights::SIGNS[1].at).y);
        assert(a.among<c.whales[0].among);
    }
    assert(Cut(COUNT-1).fade()==0&&Cut(0).fade()==0);
}
int main(){
    float nearest=std::numeric_limits<float>::infinity();
    int closest=-1;
    breach();attitude();tableau();
    for(int i=0;i<FRAMES;i++){
        const int f=onClock(i);Cut cut(f);
        if(f)continuous(Cut(f-1),cut);
        assert(*Cut::names[cut.shot]&&(f<GAP||f>=GAP+SKIPPED));               // nothing in the film comes from the gap
        assert(cut.u>=0 && cut.u<1 && cut.power>=0);
        assert(cut.whales.size()==size_t(f<252?0:f<684?1:2));
        if(f<684||f>=1044+RIDE*FPS)continue;
        Plate plate(f,320,"build/cache");
        Rorqual adult(plate,cut.whales[0]),calf(plate,cut.whales[1]);
        vector<P> edges;
        for(int j=0;j<=40;j++)for(int side:{-1,1})for(float e:{0.f,1.f}){
            edges.push_back(adult.fluke(j/40.f,e,side).xy());
            edges.push_back(adult.fin(j/40.f,2*e-1,side).xy());
        }
        for(int j=0;j<=50;j++)for(int m:{-1,0,1}){
            P point=calf.body(j/54.f,1.57f*m).xy();
            assert(std::isfinite(point.x)&&std::isfinite(point.y));
            if(point.x<-20||point.x>WIDTH+20)continue;                  // not in the picture yet
            for(P edge:edges){
                float dist=len(edge-point);
                if(dist<nearest){nearest=dist;closest=f;}
            }
        }
    }
    printf("Closest sampled fin-to-calf distance is %.2f design pixels at frame %d.\n",nearest,closest);
    return nearest<18.f?1:0;
}
