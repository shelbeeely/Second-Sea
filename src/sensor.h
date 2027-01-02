#pragma once
#include "film.h"
// The sensor of a camera of today, and what the camera makes of it. Light frees electrons: as many as it happens to, so the noise of a picture
// is the noise of the light itself, and of an empty photosite when it is read. Then comes the maker's curve. Light is counted in grey cards.
namespace sensor {
struct Chip {
    float pitch;                                                       // from one photosite to the next, in microns
    float grey,read,full;                                              // electrons that a grey card frees in one of them at ISO 800 and 1/48 s; the noise when it is read; how many grey cards fill it
    bool finishes=false;};                                             // the camera makes a finished picture by itself: it smooths, it sharpens
// ARRI's own numbers (Dynamic Range, white paper of 2022; ALEXA Log C Curve, 2017): at ISO 800 the older sensor shows a signal as large as its noise
// 6.9 stops below a grey card and is full 7.6 above it, and read noise is 2.5 of its 65,536 steps. That leaves 555 electrons for a grey card and 4.1
// for the reading. The newer one has 7.7 and 9.3 stops; with as much light on each square micron that is 300 and .8.
constexpr Chip ALEV3{8.25f,555,4.1f,194},ALEV4{6.075f,300,.8f,630};
// A sensor of 1/1.9 inch, 5,599 photosites across, as action cameras have. As much light on each square micron; the rest is what such sensors usually do.
constexpr Chip SMALL{1.12f,13,1.5f,13,true};
// What an ALEXA sends to a monitor, in percent, for every half stop from 5.5 below a grey card, read off the vector drawing in ARRI's paper on test charts.
constexpr float SENDS[25]={2.7f,3.4f,4.2f,5.6f,7.5f,9.8f,12.7f,16.1f,20.6f,26.4f,33,40.1f,47.3f,54.5f,61.7f,68.8f,75.7f,82.4f,88,92.2f,95.2f,97.4f,98.7f,99.5f,99.9f};
inline float monitor(float cards){                                     // the signal, 0 to 1
    constexpr float LOW=.0221f;if(cards<LOW)return max(0.f,.0125f+.0145f*cards/LOW);                   // 5.5 stops down; from there on it runs straight to black, which is not quite black
    return .01f*film::along(SENDS,2*(log2f(cards)+5.5f));}
// The colours of the sensor and back: ARRI's wide gamut as linear light, and the milder matrix it gives for pictures that went through the curve.
constexpr float WIDE[3][3]={{1.617523f,-.537287f,-.080237f},{-.070573f,1.334613f,-.26404f},{-.021102f,-.226954f,1.248056f}},SHOWN[3][3]={{1.485007f,-.401216f,-.083791f},{-.033732f,1.282887f,-.249155f},{.010776f,-.122018f,1.111242f}};
inline V times(const float (&m)[3][3],V p){return {m[0][0]*p.x+m[0][1]*p.y+m[0][2]*p.z,m[1][0]*p.x+m[1][1]*p.y+m[1][2]*p.z,m[2][0]*p.x+m[2][1]*p.y+m[2][2]*p.z};}
inline V sees(V p){                                                    // WIDE undone
    static const auto back=[]{struct R{float m[3][3];} r;const auto& a=WIDE;const float d=a[0][0]*(a[1][1]*a[2][2]-a[1][2]*a[2][1])-a[0][1]*(a[1][0]*a[2][2]-a[1][2]*a[2][0])+a[0][2]*(a[1][0]*a[2][1]-a[1][1]*a[2][0]);
        for(int i=0;i<3;i++)for(int j=0;j<3;j++){const int p=(j+1)%3,q=(j+2)%3,u=(i+1)%3,v=(i+2)%3;r.m[i][j]=(a[p][u]*a[q][v]-a[p][v]*a[q][u])/d;}
        return r;}();
    return times(back.m,p);}
// What an action camera does with so much noise: it smooths what does not stand out from it, colour farther than light, and then draws every edge
// once more. Its makers do not say how; this is ours. `um`: a pixel, in microns on the sensor. In and out: as the eye counts, 0 to 1.
inline void finish(vector<V>& img,int w,int h,float um,const vector<float>& noise){
    const size_t n=img.size();vector<float> y(n),c[2],out(n);for(auto& q:c)q.resize(n);
    for(size_t k=0;k<n;k++){y[k]=luma(img[k]);c[0][k]=img[k].x-y[k];c[1][k]=img[k].z-y[k];}
    for(auto& q:c)film::spread(q,w,h,9/um);
    const float r=3.6f/um;const int reach=std::clamp(int(ceilf(2*r)),1,7);
    #pragma omp parallel for
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){const size_t k=size_t(j)*w+i;float sum=0,all=0;const float loud=1/sq(2.6f*noise[k]+1e-4f);
        for(int b=max(0,j-reach);b<=min(h-1,j+reach);b++)for(int a=max(0,i-reach);a<=min(w-1,i+reach);a++){const float v=y[size_t(b)*w+a],g=expf(-.5f*((sq(a-i)+sq(b-j))/sq(max(.5f,r))+sq(v-y[k])*loud));sum+=g*v;all+=g;}
        out[k]=sum/all;}
    vector<float> soft=out;film::spread(soft,w,h,max(.6f,2.4f/um));
    for(size_t k=0;k<n;k++){const float v=out[k]+std::clamp(1.1f*(out[k]-soft[k]),-.09f,.09f),red=c[0][k]*1.2f,blue=c[1][k]*1.2f;img[k]={clamp(v+red),clamp(v-(.2126f*red+.0722f*blue)/.7152f),clamp(v+blue)};}}
// `img` is the light on the sensor, a grey card at .16 as everywhere in this picture, and becomes the signal for the screen, 0 to 1. `gate` is how
// wide the picture is on the sensor, in mm.
inline void develop(vector<V>& img,int w,int h,float gate,uint32_t tick,const Chip& chip){
    const float um=1000*gate/w,sites=sq(um/chip.pitch);constexpr float SHARE[3]={.25f,.5f,.25f};          // of four photosites two see green
    vector<float> e[3],stray[3],two;
    #pragma omp parallel for
    for(int l=0;l<3;l++){e[l].resize(img.size());for(size_t n=0;n<img.size();n++){const V q=sees(img[n]*(1/.16f));e[l][n]=max(0.f,l==0?q.x:l==1?q.y:q.z);}
        film::spread(e[l],w,h,.5f*chip.pitch/um);                      // a photosite, and the filter before it that keeps stripes from dancing
        vector<float>& z=stray[l];z.resize(img.size());const uint32_t seed=tick*3+l;for(size_t n=0;n<z.size();n++){const uint32_t s=hash32(uint32_t(n)*747796405u^seed*2891336453u);z[n]=sqrtf(-2*logf(max(1e-7f,rnd(s))))*cosf(TAU*rnd(s^0x9e3779b9u));}
        film::spread(z,w,h,.45f*chip.pitch/(um*sqrtf(SHARE[l])));       // what lies between two of its colour it has to guess
        for(size_t n=0;n<z.size();n++){float& v=e[l][n];const float a=min(v,chip.full)*chip.grey;v=min(chip.full,(a+z[n]*sqrtf((a+sq(chip.read))/(sites*SHARE[l])))/chip.grey);}}
    if(!chip.finishes){
        #pragma omp parallel for
        for(size_t n=0;n<img.size();n++){V p{monitor(e[0][n]),monitor(e[1][n]),monitor(e[2][n])};p=times(SHOWN,V{powf(p.x,2.4f),powf(p.y,2.4f),powf(p.z,2.4f)});img[n]={powf(clamp(p.x),1/2.4f),powf(clamp(p.y),1/2.4f),powf(clamp(p.z),1/2.4f)};}
        return;}
    // The action camera: video's own curve with a shoulder, which is white where the sensor is full.
    const float white=.18f*chip.full;const auto tone=[&](float v){v=max(0.f,.18f*v);v=v*(1+v/sq(white))/(1+v)*1.12f;v=v<.018f?4.5f*v:1.099f*powf(v,.45f)-.099f;v=clamp(v);return mix(v,v*v*(3-2*v),.2f);};
    vector<float> loud(img.size());
    #pragma omp parallel for
    for(size_t n=0;n<img.size();n++){const float g=min(e[1][n],chip.full)*chip.grey,s=max(.02f,e[1][n]);loud[n]=sqrtf((max(0.f,g)+sq(chip.read))/(.5f*sites))/chip.grey*max(0.f,tone(1.1f*s)-tone(.9f*s))/(.2f*s);
        const V p=times(WIDE,V{e[0][n],e[1][n],e[2][n]});img[n]={tone(p.x),tone(p.y),tone(p.z)};}
    finish(img,w,h,um,loud);}
}
