// The modern cameras are what their makers say they are: the lenses of the patents, and a sensor whose noise is that of the light.
#include "camera.h"
#include <cassert>
static float level(const vector<V>& img,float* noise=nullptr){double a=0,b=0;for(const V& p:img){a+=p.y;b+=p.y*p.y;}a/=img.size();if(noise)*noise=sqrt(max(0.,b/img.size()-a*a));return a;}
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    struct Is {const Glass& g;float length,stop;};
    for(const Is& q:{Is{Modern::hc150(),150,3.2f},Is{Modern::hc80(),80,2.8f},Is{Modern::hc50(),50,3.5f},Is{Modern::hc35(),35.8f,3.5f},Is{Modern::prime100(),100,1.27f},Is{Modern::prime50(),50,1.27f},Is{Modern::distagon(),35,1.2f},Is{Modern::sigma(),14,4},Is{Modern::worn(),2.68f,2.7f}}){
        const auto f=q.g.focus();printf("%s: %.2f mm, f/%.2f; the patent says %.2f and %.2f.\n",q.g.name,f.length,q.g.fastest(),q.length,q.stop);
        assert(fabsf(f.length/q.length-1)<.012f&&fabsf(q.g.fastest()/q.stop-1)<.05f);}
    // A grey card is the 40.1 % that an ALEXA sends for it, without a tint; what is twice as bright is brighter, and black is not noise alone.
    using namespace sensor;const int w=320,h=136;
    for(const Chip* c:{&ALEV3,&ALEV4}){const float gate=w*c->pitch/1000;                  // a pixel for each photosite
        vector<V> grey(size_t(w)*h,V{.16f,.16f,.16f});develop(grey,w,h,gate,7,*c);V m;for(const V& p:grey)m+=p*(1.f/grey.size());
        printf("A grey card is %.1f %.1f %.1f %%.\n",100*m.x,100*m.y,100*m.z);assert(fabsf(m.y-.401f)<.012f&&fabsf(m.x-m.y)<.01f&&fabsf(m.z-m.y)<.01f);
        float last=-1;for(int s=-7;s<=6;s++){vector<V> img(size_t(w)*h,V{.16f,.16f,.16f}*exp2f(s));develop(img,w,h,gate,7,*c);const float v=level(img);assert(v>last-.002f&&v<=1);last=v;}
        assert(last>.97f);}
    // Signal and noise, photosite by photosite, as the white paper measures them: even 6.9 and 7.7 stops below the card, and full 7.6 and 9.3 above it.
    struct Range {const Chip& c;float even,full;};
    for(const Range& q:{Range{ALEV3,6.9f,7.6f},Range{ALEV4,7.7f,9.3f}}){const float e=q.c.grey*exp2f(-q.even);
        printf("%.1f stops under the card: signal to noise %.2f; full %.1f stops over it.\n",q.even,e/sqrtf(e+sq(q.c.read)),log2f(q.c.full));assert(fabsf(e/sqrtf(e+sq(q.c.read))-1)<.12f);assert(fabsf(log2f(q.c.full)-q.full)<.1f);}
    // More light has more noise and yet stands farther out of it, and the larger sensor is the quieter one at the same size of the picture.
    const auto rough=[&](const Chip& c,float gate,float light){vector<V> img(size_t(w)*h,V{light,light,light});Chip bare=c;bare.finishes=false;develop(img,w,h,gate,3,bare);float n;level(img,&n);return n;};
    const float big=rough(ALEV3,54.12f*w/1920,.16f),mid=rough(ALEV4,27.99f*w/1920,.16f),small=rough(SMALL,6.27f*w/1920,.16f);
    printf("The noise of a grey card at 1920: %.2f, %.2f and %.2f %%.\n",100*big,100*mid,100*small);assert(big<mid&&mid<.4f*small);
    // The same picture is the same each time it is drawn, and the next one has noise of its own.
    {vector<V> a(size_t(w)*h,V{.1f,.1f,.1f}),b=a,c=a;develop(a,w,h,4,9,SMALL);develop(b,w,h,4,9,SMALL);develop(c,w,h,4,10,SMALL);size_t same=0,other=0;
     for(size_t n=0;n<a.size();n++){same+=a[n].x==b[n].x&&a[n].y==b[n].y&&a[n].z==b[n].z;other+=a[n].y!=c[n].y;}assert(same==a.size()&&other>a.size()/2);}
    // What an action camera makes by itself: it takes most of the noise off a flat wall and keeps an edge, with a line beside it.
    {const float gate=6.27f*w/1920;vector<V> img(size_t(w)*h),bare;for(int j=0;j<h;j++)for(int i=0;i<w;i++)img[size_t(j)*w+i]=i<w/2?V{.05f,.05f,.05f}:V{.4f,.4f,.4f};
     develop(img,w,h,gate,5,SMALL);const auto at=[&](int a,int b){double s=0;for(int j=0;j<h;j++)for(int i=a;i<b;i++)s+=img[size_t(j)*w+i].y;return float(s/((b-a)*h));};
     const float dark=at(20,w/2-20),light=at(w/2+20,w-20),line=at(w/2,w/2+1);double n=0;for(int j=0;j<h;j++)for(int i=w/2+20;i<w-20;i++)n+=sq(img[size_t(j)*w+i].y-light);n=sqrt(n/(h*(w/2-40.)));
     printf("Action camera: wall %.3f and %.3f, %.3f along the edge, noise %.2f %%.\n",dark,light,line,100*n);assert(light>dark+.25f&&line>light+.03f&&n<.03f);}
}
