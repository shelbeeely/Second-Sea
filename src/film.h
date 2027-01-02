#pragma once
#include "core.h"
// The film itself. Light falls on a negative with three layers, each of them develops its own dye with its own grain, and light through
// that negative makes a print, which a xenon lamp throws on the screen. All curves are Kodak's, read off the vector drawings in
// the data sheets of the negative 5219 and the print stock 2383 (docs/ASSET_REGISTER.md); nothing is tuned to look like film.
// Everything that is measured on the film is in mm, so a small negative has larger grain and a wider halo, as it has in life.
namespace film {
constexpr int N=17;constexpr float FROM=400,STEP=20;                 // the spectrum, in nm
using Band=float[N];
// The negative: density over log exposure from -4 by .25 lux-seconds, and its grain, 1000 times the rms of density under a round
// hole of 48 microns, by .5. Layers in the order red, green, blue: they grow cyan, magenta and yellow dye.
constexpr float D[3][20]={{.19f,.2f,.21f,.24f,.29f,.35f,.45f,.56f,.67f,.79f,.9f,1.02f,1.13f,1.25f,1.36f,1.47f,1.57f,1.67f,1.75f,1.81f},
    {.58f,.59f,.6f,.64f,.69f,.77f,.88f,1.01f,1.15f,1.28f,1.42f,1.55f,1.68f,1.81f,1.95f,2.08f,2.2f,2.31f,2.42f,2.5f},
    {.84f,.85f,.85f,.88f,.93f,1,1.12f,1.25f,1.39f,1.51f,1.64f,1.77f,1.9f,2.03f,2.16f,2.29f,2.41f,2.52f,2.62f,2.68f}};
constexpr float G[3][11]={{5.4f,5.4f,6.8f,10.3f,7.2f,6.2f,6.3f,5.9f,5.6f,5.2f,5.4f},{7.2f,7.3f,9.4f,13.4f,9.1f,7.4f,7.3f,8.1f,7.4f,6.5f,5.7f},{26.2f,26.8f,28.4f,30,23,18.7f,19.1f,19.4f,16.2f,12.8f,10.1f}};
constexpr Band SEES[3]={{0,0,0,0,0,.001f,.02f,.019f,.033f,.166f,.562f,.96f,1,.94f,.173f,0,0},{0,0,.001f,.027f,.089f,.326f,.563f,.975f,1,.476f,.025f,0,0,0,0,0,0},{.971f,1,.874f,.771f,.503f,.147f,.021f,0,0,0,0,0,0,0,0,0,0}};
constexpr Band DYE[3]={{.188f,.114f,.046f,.016f,.014f,.024f,.046f,.09f,.163f,.265f,.436f,.633f,.804f,.932f,.995f,.966f,.837f},{0,0,0,.021f,.222f,.538f,.843f,.98f,.778f,.429f,.207f,.114f,.077f,.063f,.055f,.051f,.044f},
    {.525f,.789f,.98f,.923f,.645f,.354f,.191f,.126f,.081f,.041f,.016f,.005f,0,0,0,0,0}};
constexpr Band MASK={.614f,.749f,.855f,.83f,.763f,.721f,.637f,.537f,.526f,.5f,.311f,.235f,.174f,.15f,.142f,.135f,.124f};      // the orange of a bare negative
// The print: density over log exposure from -1 by .25, its grain by its own density, and dyes that make a grey of density 1 together.
constexpr float PD[3][15]={{.05f,.05f,.05f,.05f,.06f,.09f,.18f,.39f,.96f,2.02f,3.1f,3.73f,4,4.1f,4.11f},{.06f,.06f,.06f,.07f,.11f,.25f,.59f,1.27f,2.25f,3.19f,3.75f,4.01f,4.08f,4.1f,4.1f},{.1f,.12f,.13f,.19f,.36f,.72f,1.46f,2.62f,3.52f,3.9f,4.04f,4.09f,4.09f,4.09f,4.09f}};
constexpr float PG[3][5]={{2.4f,7.5f,10.8f,14.8f,16.1f},{2.2f,6,8.3f,12,14.7f},{7.3f,33,44,56,56}};                          // at densities 0, .5, 1, 2 and 3
constexpr Band PSEES[3]={{0,0,0,0,0,0,0,0,0,.009f,.067f,.139f,.232f,.348f,.864f,1,.225f},{0,0,.003f,.077f,.155f,.301f,.378f,1,.821f,.065f,0,0,0,0,0,0,0},{.133f,.216f,.444f,1,.429f,.008f,0,0,0,0,0,0,0,0,0,0,0}};
constexpr Band PDYE[3]={{.279f,.194f,.097f,.046f,.031f,.032f,.051f,.107f,.217f,.392f,.622f,.854f,1.023f,1.083f,1.03f,.865f,.641f},{.058f,.081f,.077f,.113f,.259f,.513f,.755f,.866f,.753f,.447f,.205f,.093f,.047f,.028f,.017f,.01f,.006f},
    {.39f,.643f,.797f,.753f,.524f,.267f,.113f,.053f,.033f,.02f,.012f,.01f,.011f,.013f,.012f,.011f,.009f}};
constexpr float LAD[3]={1.09f,1.06f,1.03f};                          // the densities a laboratory gives a grey card on the print
template<int K> float along(const float (&t)[K],float x){x=std::clamp(x,0.f,K-1.001f);const int i=int(x);return mix(t[i],t[i+1],x-i);}
inline float density(int c,float e){return along(D[c],(e+4)*4);}
inline float print(int c,float e){return along(PD[c],(e+1)*4);}
inline float grain(int c,float e){return .001f*along(G[c],(e+4)*2);}
inline float printed(int c,float d){return .001f*(d<1?along(PG[c],2*d):along(PG[c],1+d));}
// How a red, a green and a blue thing look over the spectrum: the smoothest three that look like the three lamps of a screen and make white together
// (after Mallett and Yuksel, 2019). Nothing in the world is as pure as one lamp, and a film that was told so would turn all that is warm to orange.
constexpr Band THING[3]={{.019f,.021f,.019f,.027f,0,0,0,0,0,.072f,.681f,1,1,1,1,1,1},{0,0,0,0,.324f,.77f,1,1,1,.82f,.25f,0,0,0,0,0,0},{.981f,.979f,.981f,.973f,.676f,.23f,0,0,0,.108f,.069f,0,0,0,0,0,0}};
inline void sights(const Band (&layer)[3],float (&sees)[3][3]){        // what each layer makes of them
    for(int l=0;l<3;l++){float all=0;for(int c=0;c<3;c++){sees[l][c]=0;for(int k=0;k<N;k++)sees[l][c]+=layer[l][k]*THING[c][k];all+=sees[l][c];}for(float& v:sees[l])v/=all;}}
inline float lobe(float nm,float mid,float a,float b){const float t=(nm-mid)/(nm<mid?a:b);return expf(-.5f*t*t);}
// What the lamp of a projector throws on the screen through so much of three dyes: sRGB, bare film is 1.
inline V shown(const Band (&dye)[3],V d){
    V sum,bare;for(int k=0;k<N;k++){const float nm=FROM+k*STEP;
        // The eye of the standard observer, by Wyman, Sloan and Shirley, 2013.
        const V eye={1.056f*lobe(nm,599.8f,37.9f,31)+.362f*lobe(nm,442,16,26.7f)-.065f*lobe(nm,501.1f,20.4f,26.2f),.821f*lobe(nm,568.8f,46.9f,40.5f)+.286f*lobe(nm,530.9f,16.3f,31.1f),1.217f*lobe(nm,437,11.8f,36)+.681f*lobe(nm,459,26,13.8f)};
        sum+=eye*powf(10,-(d.x*dye[0][k]+d.y*dye[1][k]+d.z*dye[2][k]));bare+=eye;}
    sum=V{sum.x/bare.x*.9505f,sum.y/bare.y,sum.z/bare.z*1.089f};
    return {3.2406f*sum.x-1.5372f*sum.y-.4986f*sum.z,-.9689f*sum.x+1.8758f*sum.y+.0415f*sum.z,.0557f*sum.x-.2040f*sum.y+1.0570f*sum.z};}
// What a laboratory and a cinema do to a negative, asked once. In: the dyes of the three layers. Out: what the print stock sees.
struct Process {
    static constexpr int K=33;static constexpr float MOST=2.1f;
    vector<V> through,screen;float sees[3][3],timing[3],gamma[3],level[3];    // timing: the lights of the printer, by the grey card
    static const Process& get(){static const Process p;return p;}
    // The orange mask is made of couplers that have a colour and lose it where they become dye: cyan dye also takes green and blue light, magenta
    // dye also blue, and there the mask gives back as much.
    V exposures(V dye)const{                                           // log exposure of the print stock through so much dye, before timing
        float e[3]={};for(int k=0;k<N;k++){const float nm=FROM+k*STEP,lamp=powf(nm/560,2.6f),t=lamp*powf(10,-((nm<590?0:dye.x*DYE[0][k])+(nm<510?0:dye.y*DYE[1][k])+dye.z*DYE[2][k]+MASK[k]));for(int c=0;c<3;c++)e[c]+=t*PSEES[c][k];}
        return {log10f(e[0]),log10f(e[1]),log10f(e[2])};}
    V dyes(V e)const{return V{density(0,e.x)-D[0][0],density(1,e.y)-D[1][0],density(2,e.z)-D[2][0]};}
    static V shown(V d){return film::shown(PDYE,d);}                   // dye on the print, as multiples of a grey card's
    Process(){
        sights(SEES,sees);
        // A negative is made so that a row of greys prints grey: its three layers have one contrast for the print stock. What the
        // densitometer calls red, green and blue is not quite what that stock sees, so each layer is brought to the mean of the three.
        for(float& g:gamma)g=1;
        for(int again=0;again<12;again++){const V a=exposures(dyes(V{1,1,1}*(CARD-.6f))*V{gamma[0],gamma[1],gamma[2]}),b=exposures(dyes(V{1,1,1}*(CARD+.6f))*V{gamma[0],gamma[1],gamma[2]}),s=(a-b);const float mean=(s.x+s.y+s.z)/3;gamma[0]*=mean/s.x;gamma[1]*=mean/s.y;gamma[2]*=mean/s.z;}
        // And so much of each dye makes a grey that is grey on the screen; the sheet's own curves, read by hand, leave it a little blue.
        V a{1,1,1};const float y=luma(shown(a));for(int again=0;again<40;again++){const V s=shown(a);a+=V{log10f(s.x/y),log10f(s.y/y),log10f(s.z/y)}*.6f;}level[0]=a.x;level[1]=a.y;level[2]=a.z;
        const V grey=exposures(dyes(V{1,1,1}*CARD)*V{gamma[0],gamma[1],gamma[2]});
        for(int c=0;c<3;c++){float a=-1,b=2.5f;for(int k=0;k<30;k++){const float m=.5f*(a+b);(print(c,m)<LAD[c]?a:b)=m;}timing[c]=a-(c==0?grey.x:c==1?grey.y:grey.z);}
        through.resize(K*K*K);screen.resize(K*K*K);
        for(int b=0;b<K;b++)for(int g=0;g<K;g++)for(int r=0;r<K;r++){const V at=V{float(r),float(g),float(b)}*(1.f/(K-1));V& t=through[(b*K+g)*K+r];
            t=exposures((at*MOST)*V{gamma[0],gamma[1],gamma[2]});t.x+=timing[0];t.y+=timing[1];t.z+=timing[2];screen[(b*K+g)*K+r]=shown(at*4.2f);}
    }
    // What one layer makes of much light holds the others back; without that every colour is paler than in life. By a chart of eighteen colours.
    static constexpr float BETWEEN=.5f;
    static constexpr float CARD=-1.49f;                               // log exposure of a grey card, as the sheet has it at stop 0
    static V look(const vector<V>& t,V p){                            // p from 0 to 1
        const float x=clamp(p.x)*(K-1.001f),y=clamp(p.y)*(K-1.001f),z=clamp(p.z)*(K-1.001f);const int i=int(x),j=int(y),k=int(z);const float a=x-i,b=y-j,c=z-k;const V* q=&t[(k*K+j)*K+i];
        return mix(mix(mix(q[0],q[1],a),mix(q[K],q[K+1],a),b),mix(mix(q[K*K],q[K*K+1],a),mix(q[K*K+K],q[K*K+K+1],a),b),c);}
};
// A bell of `r` pixels. A wide one is laid on a picture of half the size.
inline void spread(vector<float>& p,int w,int h,float r){
    if(r<.05f)return;
    if(r>5){const int a=(w+1)/2,b=(h+1)/2;vector<float> q(size_t(a)*b);
        for(int j=0;j<b;j++)for(int i=0;i<a;i++){const int x=2*i,y=2*j,u=min(x+1,w-1),v=min(y+1,h-1);q[size_t(j)*a+i]=.25f*(p[size_t(y)*w+x]+p[size_t(y)*w+u]+p[size_t(v)*w+x]+p[size_t(v)*w+u]);}
        spread(q,a,b,.5f*r);
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){const float x=clamp(.5f*i-.25f,0,a-1.001f),y=clamp(.5f*j-.25f,0,b-1.001f);const int c=int(x),d=int(y);const float* t=&q[size_t(d)*a+c];p[size_t(j)*w+i]=mix(mix(t[0],t[1],x-c),mix(t[a],t[a+1],x-c),y-d);}
        return;}
    const int reach=max(1,int(ceilf(3.5f*r)));vector<float> k(reach+1),t(p.size());float all=0;for(int i=0;i<=reach;i++){k[i]=expf(-.5f*sq(i/r));all+=i?2*k[i]:k[i];}for(float& v:k)v/=all;
    for(int j=0;j<h;j++){const float* row=&p[size_t(j)*w];for(int i=0;i<w;i++){float s=k[0]*row[i];for(int d=1;d<=reach;d++)s+=k[d]*(row[max(0,i-d)]+row[min(w-1,i+d)]);t[size_t(j)*w+i]=s;}}
    for(int j=0;j<h;j++){float* to=&p[size_t(j)*w];for(int i=0;i<w;i++)to[i]=k[0]*t[size_t(j)*w+i];for(int d=1;d<=reach;d++){const float *a=&t[size_t(max(0,j-d))*w],*b=&t[size_t(min(h-1,j+d))*w];for(int i=0;i<w;i++)to[i]+=k[d]*(a[i]+b[i]);}}}
// Light in the emulsion, in `e`, for each layer: what a layer sees, what comes back from behind the base, and how far light strays in it.
// Light goes through all layers and comes back from behind the base, .13 mm deep. The black backing that is washed off later takes
// most of it. It goes back through the lowest layer first, which sees red: halos are red.
// Light scattered evenly in the layers comes back at r from where it fell as 1/(1+(r/2d)^2)^2, here as four bells of equal weight.
// How much the backing lets through no sheet says: `back` times 1.2 % in red.
inline void soak(const vector<V>& img,int w,int h,float um,const float (&sees)[3][3],const float (&crisp)[3],vector<float> (&e)[3],float back=1){
    constexpr float DEEP=.13f,BACK[3]={.012f,.004f,.0005f},BELL[4]={1.93f,1.03f,.714f,.49f};const float ring=2000*DEEP/um;
    #pragma omp parallel for
    for(int l=0;l<3;l++){
        vector<float>& p=e[l];p.resize(img.size());for(size_t n=0;n<img.size();n++)p[n]=max(0.f,sees[l][0]*img[n].x+sees[l][1]*img[n].y+sees[l][2]*img[n].z);
        vector<float> glow(img.size(),0);for(float b:BELL){vector<float> t=p;spread(t,w,h,b*ring);for(size_t n=0;n<t.size();n++)glow[n]+=t[n];}
        for(size_t n=0;n<glow.size();n++)p[n]=(p[n]+.25f*back*BACK[l]*glow[n])/(1+back*BACK[l]);          // a grey field stays as grey
        spread(p,w,h,crisp[l]/um);}}
// Grain: clouds of dye, 6 microns wide, as many more in a large pixel as it is larger; what is finer than a cloud is smooth. Two sheets of it,
// new for every frame, each as strong as it is in one pixel for a film that shows 1 under a hole of 48 microns.
inline void specks(vector<float>& one,vector<float>* two,int w,int h,float um,uint32_t seed){
    const size_t n=size_t(w)*h;const float hole=sqrtf(.25f*PI)*48/um;one.resize(n);if(two)two->resize(n);
    for(size_t k=0;k<n;k++){const uint32_t s=hash32(uint32_t(k)*747796405u^seed*2891336453u);const float r=hole*sqrtf(-2*logf(max(1e-7f,rnd(s))));const float a=TAU*rnd(s^0x9e3779b9u);one[k]=r*cosf(a);if(two)(*two)[k]=r*sinf(a);}
    spread(one,w,h,3/um);}
// `img` is the light on the film, a grey card at .16 as everywhere in this picture, and becomes light on the screen, 0 to 1.
// `gate` is how wide the picture is on the negative, in mm.
inline void develop(vector<V>& img,int w,int h,float gate,uint32_t tick,float over=.15f){
    const Process& lab=Process::get();const float um=1000*gate/w;     // a pixel, in microns
    constexpr float CRISP[3]={190/55.f,190/55.f,190/35.f};             // such a bell leaves half of the contrast at 55, 55 and 35 cycles to a mm
    vector<float> e[3],speck[3],second[3];soak(img,w,h,um,lab.sees,CRISP,e);
    #pragma omp parallel for
    for(int l=0;l<3;l++){specks(speck[l],&second[l],w,h,um,tick*3+l);
        for(float& v:e[l])v=log10f(max(1e-5f,v/.16f))+Process::CARD+over;}
    #pragma omp parallel for
    for(size_t n=0;n<img.size();n++){const float mean=(e[0][n]+e[1][n]+e[2][n])/3;for(int l=0;l<3;l++){const float log=e[l][n]+Process::BETWEEN*(e[l][n]-mean);e[l][n]=density(l,log)-D[l][0]+grain(l,log)*speck[l][n];}}
    #pragma omp parallel for
    for(size_t n=0;n<img.size();n++){
        const V x=Process::look(lab.through,V{e[0][n],e[1][n],e[2][n]}*(1/Process::MOST));V p;const float to[3]={x.x,x.y,x.z};
        for(int c=0;c<3;c++){const float d=print(c,to[c])-PD[c][0],v=lab.level[c]*(d+printed(c,d)*second[c][n])/(LAD[c]-PD[c][0]);(c==0?p.x:c==1?p.y:p.z)=v;}
        const V s=Process::look(lab.screen,p*(1/4.2f));img[n]={max(0.f,s.x),max(0.f,s.y),max(0.f,s.z)};}
}
}
