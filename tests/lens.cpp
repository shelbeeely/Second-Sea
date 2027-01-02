// The lenses of the real cameras are what their designers say they are, and a picture goes through them as light would.
#include "camera.h"
#include <cassert>
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    setenv("SECOND_SEA_CAMERA","65mm",1);const Cine& camera=*Cine::on();
    struct Is {const Glass& g;float length,stop;};
    for(const Is& q:{Is{Glass::normal(),100,2},Is{Glass::wide(),22,2.8f},Is{Glass::fish(),10,4}}){
        const auto f=q.g.focus();float back[3];for(int c=0;c<3;c++)back[c]=q.g.focus(c).back;
        printf("%s: %.2f mm where the book says %.0f, f/%.2f; the colours come together within %.3f mm.\n",q.g.name,f.length,q.length,q.g.fastest(),max(fabsf(back[0]-back[1]),fabsf(back[2]-back[1])));
        assert(fabsf(f.length/q.length-1)<.012f&&fabsf(q.g.fastest()/q.stop-1)<.05f);assert(max(fabsf(back[0]-back[1]),fabsf(back[2]-back[1]))<.0025f*q.length+.001f);}
    // What is beside the focus spreads as the book has it, and the corners are darker than the middle but not black.
    for(float F:{800.f,1121.f,1320.f,2600.f}){
        const Setting s(camera,Glass::seeing(1043/F),F,10);const float mm=camera.gate*F/WIDTH,f=max(camera.stop,s.glass.fastest()),due=mm*mm/(2*f)*.001f*WIDTH/camera.gate*s.grow;
        const int u=s.at(s.close)*Setting::AWAY;printf("F %.0f, %.1f mm, %s: spreads %.1f for 1/m, by the formula %.1f; light at the side %.2f, in the corner %.2f.\n",F,mm,s.glass.name,s.wide,due,s.light[u+15],s.light[u+17]);
        assert(fabsf(s.wide/due-1)<.15f);for(int j=2;j<Setting::AWAY;j++)assert(s.light[u+j]<=s.light[u+j-1]+.03f);assert(s.light[u+17]>.04f&&s.light[u+15]<.9f);}
    // A grey card stays as grey in the middle, and nothing is left out.
    const int w=480,h=204;const float F=1320;
    {vector<V> img(size_t(w)*h,V{.4f,.4f,.4f});const vector<float> u(img.size(),.1f);expose(img,w,h,u,F,10,1);float low=1,high=0,corner=img[0].y;
     for(int j=80;j<124;j++)for(int i=200;i<280;i++){low=min(low,img[j*w+i].y);high=max(high,img[j*w+i].y);}
     for(const V& p:img)assert(p.y>.005f&&p.y<.42f);
     printf("A card of 0.400 is %.3f to %.3f in the middle and %.3f in the corner.\n",low,high,corner);assert(low>.385f&&high<.405f&&corner<.3f);}
    // A lamp far behind what is sharp becomes a disc with all its light in it, and a sharp edge before it stays clean.
    {vector<V> img(size_t(w)*h);vector<float> u(img.size(),0);const int lamp=100*w+190;img[lamp]={50,50,50};expose(img,w,h,u,2600,.8f,1);float sum=0,far=0;
     for(int j=0;j<h;j++)for(int i=0;i<w;i++){const float y=img[j*w+i].y;sum+=y;if(y>.001f)far=max(far,len(P{i-190.f,j-100.f}));}
     const Setting s(camera,Glass::seeing(1043/2600.f),2600,.8f);printf("A lamp of 50 is a disc of %.1f pixels with %.1f in it; %.1f wide by the lens.\n",far,sum,s.wide/.8f*w/WIDTH);assert(fabsf(sum/50-1)<.12f&&fabsf(far-s.wide/.8f*w/WIDTH)<2.5f);}
    {vector<V> img(size_t(w)*h);vector<float> u(img.size(),0);for(int j=0;j<h;j++)for(int i=0;i<w;i++){const bool wall=i>=240;img[j*w+i]=wall?V{.05f,.05f,.05f}:V{1,1,1};u[j*w+i]=wall?1.25f:0;}
     expose(img,w,h,u,2600,.8f,1);float inside=0;for(int j=60;j<140;j++)inside=max(inside,img[j*w+244].y);printf("Four pixels inside a dark, sharp wall before a bright, blurred sky it is %.3f.\n",inside);assert(inside<.09f);}
    // The film of that camera: a grey card comes back from the cinema as it was, black is black, colours keep their kind, and the grain of a
    // negative so large is finer than a third of what 16 mm film has of it.
    const auto lit=[&](V c,float gate){vector<V> p(128*128,c);film::develop(p,128,128,gate*128/2048,5);V sum;float stray=0;for(const V& q:p)sum+=q;sum=sum/float(p.size());for(const V& q:p)stray+=sq(q.y-sum.y);return std::pair<V,float>{sum,sqrtf(stray/p.size())/max(1e-6f,sum.y)};};
    const auto byte=[](float v){return 255*powf(clamp(v),1/2.2f);};
    const auto [card,fine]=lit({.16f,.16f,.16f},camera.gate);const auto [same,coarse]=lit({.16f,.16f,.16f},10.26f);const V night=lit({.0004f,.0004f,.0004f},camera.gate).first,red=lit({.4f,.02f,.02f},camera.gate).first,blue=lit({.03f,.05f,.3f},camera.gate).first;
    printf("On 65 mm a grey card is %.0f %.0f %.0f with a grain of %.4f, on 16 mm %.4f; night %.0f; red %.0f %.0f %.0f, blue %.0f %.0f %.0f.\n",byte(card.x),byte(card.y),byte(card.z),fine,coarse,byte(night.y),byte(red.x),byte(red.y),byte(red.z),byte(blue.x),byte(blue.y),byte(blue.z));
    assert(byte(card.y)>108&&byte(card.y)<130&&fabsf(byte(card.x)-byte(card.y))<4&&fabsf(byte(card.z)-byte(card.y))<6&&fabsf(same.y/card.y-1)<.04f);
    assert(fine<.34f*coarse&&byte(night.y)<16&&red.x>12*red.y&&blue.z>3*blue.y&&blue.z>12*blue.x);
}
