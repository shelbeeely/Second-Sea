#include "plate.h"
#include "bolt.h"
#include "sky.h"
#include <cassert>
// The storm is one body of air over the lighthouse. These ask it at places in the world, and from lenses that differ.
static V way(float yaw,float up){return norm(V{-sinf(yaw),up,-cosf(yaw)});}
static float light(V eye,float yaw,float up,float t,const vector<Cloud::Flash>& bolts={}){
    float sum=0;constexpr int N=5;for(int j=0;j<N;j++)for(int i=0;i<N;i++){const V d=way(yaw+.03f*(i-2),up+.02f*(j-2));const auto l=cloud.look(eye,d,t,bolts,.5f);sum+=luma(l.light+cloud.heaven(d)*l.through)/(N*N);}return sum;
}
// Nothing hangs so low that it would hide the tower, and under the deck it is closed: one does not see the sky overhead.
static void deck(){
    int shut=0,all=0;float low=1e9f;
    for(float t=30;t<200;t+=17)for(int k=0;k<60;k++){
        const float a=k*2.39996f,r=60.f*k;const V p{r*cosf(a),0,r*sinf(a)};
        for(float y=0;y<Cloud::LOW;y+=20)assert(cloud.at(p+V{0,y,0},t,true)==0);
        for(float y=Cloud::LOW;y<1600;y+=20)if(cloud.at(p+V{0,y,0},t,true)>.05f){low=min(low,y);break;}
        if(Cloud::open(p.x,p.z)<.05f){all++;shut+=cloud.clear(p,{0,1,0},4600,t)<.05f;}
    }
    printf("The lowest scrap hangs at %.0f metres. The deck is closed at %d of %d places.\n",low,shut,all);
    assert(low>200&&all>300&&shut>.85f*all);
}
// The painting: a pale sky low behind the tower, a black one overhead, from the crash to the last minute.
static void painting(){
    float least=1e9f;
    for(float t=32;t<200;t+=8){
        float pale=0,dark=0;for(float yaw:{0.f,.15f,.3f}){pale+=light({0,6,90},yaw,.12f,t)/3;dark+=light({0,6,90},yaw,1.f,t)/3;}
        least=min(least,pale/dark);
    }
    printf("Behind the tower it is never less than %.1f times as bright as overhead.\n",least);assert(least>2.5f);
}
// The same cloud from two places: what stands before one lens stands before the other, where the lines meet.
static void one(){
    const float t=60;int n=0;double both=0,a2=0,b2=0,ma=0,mb=0;vector<P> seen;
    for(int k=0;k<200;k++){const V p{-3000+30.f*k,900,-5200};const V a{0,6,90},b{260,30,20};const float r=apart(p,a),q=apart(p,b);
        seen.push_back({cloud.clear(a,(p-a)/r,r+300,t),cloud.clear(b,(p-b)/q,q+300,t)});}
    for(P s:seen){ma+=s.x;mb+=s.y;n++;}ma/=n;mb/=n;for(P s:seen){both+=(s.x-ma)*(s.y-mb);a2+=sq(s.x-ma);b2+=sq(s.y-mb);}
    const double like=both/sqrt(a2*b2+1e-12);printf("Two lenses 28 metres apart see the same gaps: %.2f of 1.\n",like);assert(like>.9);
}
// It drifts with the wind, at its pace: the same air stands down wind after ten seconds. Only its fringes change.
static void drift(){
    double same=0,still=0;int n=0;
    for(int k=0;k<4000;k++){const V p{-1200+hash32(k)%2400*1.f,650+hash32(k+9999)%500*1.f,900+hash32(k+77777)%1500*1.f};const V q=p+V{Cloud::WIND.x,0,Cloud::WIND.y}*10;
        const float a=cloud.at(p,60,false);same+=fabsf(a-cloud.at(q,70,false));still+=fabsf(a-cloud.at(p,70,false));n++;}
    printf("After ten seconds it differs by %.4f down wind and by %.4f in the same place.\n",same/n,still/n);assert(same<.25*still);
}
// A bolt lights the cloud it comes out of, most of all near by, and hardly the far side of the sky.
static void lit(){
    const float t=33.65f;const V eye{0,6,90},top=eye+way(.3f,.36f)*1800;const vector<Cloud::Flash> bolt={{top,{top.x,0,top.z},V{.8f,.68f,1.f}*.3f}};
    const float near=light(eye,.3f,.42f,t,bolt)-light(eye,.3f,.42f,t),far=light(eye,2.6f,.42f,t,bolt)-light(eye,2.6f,.42f,t);
    printf("A bolt adds %.3f to the cloud over it and %.4f behind one's back.\n",near,far);assert(near>.04f&&near>4*far&&far>=0);
}
// The moon has one place for every camera, and comes through now and then.
static void moon(){
    int shows=0,hides=0;
    for(float t=60;t<195;t+=1.5f){const V d=moonwards();const float c=cloud.look({0,30,200},d,t,{},.5f).through;shows+=c>.15f;hides+=c<.02f;}
    printf("The moon shows for %.0f seconds of 135 and is gone for %.0f.\n",shows*1.5f,hides*1.5f);assert(shows>=10&&hides>=25);
    for(float t:{36.5f,60.f,120.f}){const Cut c(39.65f*FPS,-1,t);const V d=c.view().ray(c.sun.x,c.sun.y);assert(apart(d,moonwards())<1e-3f);}
}
int main(){cloud.load("build/cache");deck();painting();one();drift();lit();moon();puts("One storm stands over the lighthouse, and every camera looks up into it.");}
