// The Bolex runs as a camera of 1951 does, and what comes back from the laboratory is Kodachrome on 16 mm film of the right size.
#include "pipeline.h"
#include <cassert>
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);assert(!Bolex::on()||getenv("SECOND_SEA_CAMERA"));
    // The lenses are as long and as fast as it says on them.
    for(int k=0;k<3;k++){const auto& l=Bolex::lens(k);const float f=l.glass.focus().length,fast=l.glass.fastest();
        const Cine c{"test",10.26f,10,l.stop};const Setting s(c,l.glass,l.mm/10.26f*WIDTH,50,1210);const int u=s.at(s.close)*Setting::AWAY;
        printf("%g mm: %s of %.1f mm, f/%.2f, set to f/%.1f; in the corner %.2f of the light\n",l.mm,l.glass.name,f,fast,l.stop,s.light[u+17]);
        assert(fast<l.stop*1.03f&&fast>(k==1?1.37f:2.7f));const float four=sq(sq(cosf(atanf(1210/1920.f*10.26f/l.mm))));
        assert(s.light[u+17]<four+.01f&&s.light[u+17]>.5f*four&&(k||s.light[u+17]<.6f));}      // never more than the angle alone leaves; the wide one, wide open, loses more to its brass
    // No run is longer than the spring, no roll longer than the spool, and the world is never a picture ahead or behind.
    for(int film=0;film<3;film++){int from=-1,runs=0,rolls=1,began=0;float most=0;
        for(int f=0;f<Bolex::END;f++){const auto r=Bolex::run(film,f);
            if(r.take.from!=from){from=r.take.from;runs++;assert(from==f);assert(r.to-from<=Bolex::WOUND);if(r.to-began>Bolex::SPOOL){began=from;rolls++;}
                const float d=Bolex::slow(r,f);assert(d>1.6f&&d<2);}                     // the first picture is open longer: the motor is not up to speed
            else if(f>from+1){const float v=1/Bolex::slow(r,f);assert(v>.94f&&v<1.03f);}
            const float d=Bolex::drift(r,f);most=max(most,fabsf(d));assert(f+d>=from&&f+d<r.to);
            const auto s=Bolex::set(film,r,f);assert(s.over>-1&&s.over<2&&s.metres>.3f);}
        printf("Film %d: %d runs of the spring, %d rolls, at most %.2f pictures out of step\n",film,runs,rolls,most);assert(rolls==2&&most<1);}
    // The gate lets each picture stand a few microns off, and the hand moves as a hand does.
    {const auto r=Bolex::run(0,1200);float x=0,y=0,far=0,step=0;V last=Bolex::sway(1099/24.f,3);for(int f=1100;f<1600;f++){const P p=Bolex::weave(r,f);x+=p.x*p.x/500;y+=p.y*p.y/500;const V s=Bolex::sway(f/24.f,3);far=max(far,max(fabsf(s.x),fabsf(s.y)));step=max(step,len(P{s.x-last.x,s.y-last.y}));last=s;}
     printf("It weaves %.1f by %.1f microns; the hand goes %.2f degrees at most, %.3f from one picture to the next.\n",1000*sqrtf(x),1000*sqrtf(y),far,step);assert(sqrtf(x)>.003f&&sqrtf(x)<.012f&&sqrtf(y)>.005f&&sqrtf(y)<.015f&&far<.35f&&step<.1f);}
    // A grey card is grey, more light is lighter, and the grain is strongest where about half of it has developed.
    const int w=256,h=192;const float gate=w*Strip::SHOWN/1024;float last=-1,grain[9];int n=0;
    for(float stop:{-4.f,-3.f,-2.f,-1.f,0.f,1.f,2.f,3.f,4.f}){vector<V> img(size_t(w)*h,V{.16f,.16f,.16f}*exp2f(stop));film::reverse(img,w,h,gate,5);V m,q;for(const V& p:img){m+=p;q+=p*p;}m=m/float(img.size());q=q/float(img.size());
        const V g{powf(m.x,1/2.2f),powf(m.y,1/2.2f),powf(m.z,1/2.2f)};grain[n]=.434f*sqrtf(max(0.f,q.y-m.y*m.y))/m.y;
        printf("%+g stops: %.0f %.0f %.0f, grain %.3f\n",stop,255*g.x,255*g.y,255*g.z,grain[n]);assert(m.y>last);last=m.y;assert(max({g.x,g.y,g.z})-min({g.x,g.y,g.z})<.055f);n++;}
    assert(grain[1]>.8f*grain[3]&&grain[3]>1.5f*grain[6]&&grain[8]<.5f*grain[3]);
    const auto patch=[&](V c){vector<V> img(size_t(w)*h,c);film::reverse(img,w,h,gate,7);V m;for(const V& p:img)m+=p;return m/float(img.size());};
    {const V r=patch({.40f,.05f,.04f}),b=patch({.04f,.05f,.38f});printf("Red %.3f %.3f %.3f, blue %.3f %.3f %.3f\n",r.x,r.y,r.z,b.x,b.y,b.z);assert(r.x>8*r.y&&r.x>8*r.z&&b.z>8*b.x);}
    // It is another grain in each picture, and the same one when the picture is drawn again.
    {vector<V> a(size_t(w)*h,V{.1f,.1f,.1f}),b=a,c=a;film::reverse(a,w,h,gate,5);film::reverse(b,w,h,gate,5);film::reverse(c,w,h,gate,9);double ab=0,ac=0,aa=0;V m;for(const V& p:a)m+=p;const float g=m.y/a.size();for(size_t i=0;i<a.size();i++){assert(a[i].y==b[i].y);aa+=sq(a[i].y-g);ac+=(a[i].y-g)*(c[i].y-g);}ab=ac/aa;printf("From one picture to the next the grain is %.3f the same.\n",ab);assert(fabs(ab)<.05);}
    // A round lamp, a quarter of a millimetre on the film and five stops over grey, has a faint halo, and it is red.
    {vector<V> img(size_t(w)*h,V{.0002f,.0002f,.0002f});for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(len(P{i-128.f,j-96.f})<13)img[size_t(j)*w+i]=V{5,5,5};film::reverse(img,w,h,gate,5);V ring,far;int k=0,l=0;for(int j=0;j<h;j++)for(int i=0;i<w;i++){const float d=len(P{i-128.f,j-96.f})*9.42f;if(d>180&&d<260){ring+=img[size_t(j)*w+i];k++;}if(d>850){far+=img[size_t(j)*w+i];l++;}}
     ring=ring/float(k);far=far/float(l);printf("Round a lamp %.4f %.4f %.4f, away from it %.4f %.4f %.4f\n",ring.x,ring.y,ring.z,far.x,far.y,far.z);assert(ring.x>1.8f*far.x&&ring.x>2*ring.y&&ring.x<.05f);}
    // The piece of film: its holes, its picture and its track stand where the standards have them.
    {const int W=Strip::wide(1024),H=Strip::high(1024);printf("A piece of film is %d x %d.\n",W,H);assert(W==1692&&H==808&&fabsf(W/float(H)/(Strip::WIDTH_/Strip::PITCH)-1)<.002f);
     assert(Strip::hole({1.8f,.5f})<0&&Strip::hole({1.8f,Strip::PITCH-.5f})<0&&Strip::hole({1.8f,3.8f})>0&&Strip::hole({2.8f,.1f})>0);
     assert(Strip::PICTURE.x-Strip::GATE.x/2>2.73f&&Strip::PICTURE.x+Strip::GATE.x/2<Strip::TRACK-Strip::HALF&&Strip::TRACK+Strip::HALF<Strip::WIDTH_);}
}
