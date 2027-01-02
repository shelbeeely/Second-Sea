#pragma once
#include "film.h"
// Kodachrome, as it came back from Rochester: the very strip that was in the camera, on which the picture stands the right way round.
// There is no negative and no print. The curves are those of Kodachrome 25, read off the vector drawings in Kodak's sheet E-88 of March
// 2002 (docs/ASSET_REGISTER.md). The Kodachrome of 1951 had a speed of 10 and no such sheet; this is its grandchild, and the nearest one
// that was ever measured in print.
namespace film {
struct Kodachrome {
    // Density over log exposure from -1.75 by .25 lux-seconds: the red, green and blue that is taken away. More light, less dye.
    static constexpr float DARK[3][11]={{3.75f,3.59f,3.18f,2.66f,2.07f,1.5f,1.05f,.68f,.44f,.27f,.18f},{3.44f,3.24f,2.84f,2.35f,1.77f,1.25f,.87f,.56f,.37f,.24f,.16f},{3.34f,3.14f,2.7f,2.19f,1.65f,1.21f,.85f,.56f,.36f,.25f,.16f}};
    static constexpr Band SEES[3]={{0,0,0,0,.001f,.005f,.01f,.026f,.043f,.095f,.329f,.66f,1,.746f,.079f,.005f,0},{0,0,0,.008f,.013f,.065f,.309f,.818f,1,.74f,.073f,.005f,0,0,0,0,0},{.646f,1,.951f,.592f,.268f,.079f,.014f,.001f,0,0,0,0,0,0,0,0,0}};
    static constexpr Band DYE[3]={{.15f,.15f,.07f,.033f,.018f,.013f,.021f,.041f,.099f,.22f,.481f,.953f,1.265f,1.121f,.833f,.58f,.4f},{.32f,.32f,.256f,.238f,.387f,.666f,.944f,1.063f,.951f,.646f,.359f,.181f,.109f,.062f,.045f,.035f,.03f},
        {.64f,.64f,.764f,.711f,.492f,.241f,.082f,.035f,.012f,.001f,0,0,.002f,.004f,.005f,.005f,.005f}};
    // Its edges are sharper than the world's: what develops strongly holds back what is beside it. The sheet shows 139 % of the contrast at
    // 8 cycles to a mm and half of it at 41; two bells of these widths, in microns, draw that curve.
    static constexpr float CRISP[3]={5.48f,5.48f,5.48f},BESIDE=60,EDGE=.41f;
    // What its black backing lets through is by eye: a faint red halo round neon and lamps, none round anything else. It is more than the real
    // backing lets through, because a lamp in this picture is a few hundred times as bright as the night round it, and a real one many thousand times.
    static constexpr float BACK=7;
    static constexpr float CARD=-.40f;                                  // log exposure of a grey card for a film of speed 25: 10/25 lux-seconds
    // The sheet gives 9 for the grain at a density of 1, to an eye that sees all three layers together. One layer alone is half as strong
    // again. A grain develops or it does not: nothing stirs where none of them does, or all.
    static float grain(float d){return .0132f*sqrtf(max(0.f,d*(3.9f-d)/2.9f));}
    // A layer also holds the others back. That is where these colours come from, and the sheet does not say how much (Hanson and Horton,
    // J. Opt. Soc. Am. 42, 663, 1952, describe it). This much makes up for what each dye takes of light that is not its own.
    static constexpr float BETWEEN=.22f;
    static constexpr int K=33;static constexpr float MOST=3.6f;
    vector<V> screen;float sees[3][3],dyes[3][3];                       // dyes: from red, green and blue density to cyan, magenta and yellow
    static const Kodachrome& get(){static const Kodachrome k;return k;}
    Kodachrome(){
        sights(SEES,sees);
        const float a=DYE[0][12],b=DYE[1][12],c=DYE[2][12],d=DYE[0][7],e=DYE[1][7],f=DYE[2][7],g=DYE[0][2],h=DYE[1][2],i=DYE[2][2],det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);      // at 640, 540 and 440 nm
        const float m[3][3]={{e*i-f*h,c*h-b*i,b*f-c*e},{f*g-d*i,a*i-c*g,c*d-a*f},{d*h-e*g,b*g-a*h,a*e-b*d}};for(int y=0;y<3;y++)for(int x=0;x<3;x++)dyes[y][x]=m[y][x]/det;
        screen.resize(K*K*K);for(int z=0;z<K;z++)for(int y=0;y<K;y++)for(int x=0;x<K;x++){const V q=V{float(x),float(y),float(z)}*(MOST/(K-1));
            screen[(z*K+y)*K+x]=shown(DYE,V{max(0.f,dyes[0][0]*q.x+dyes[0][1]*q.y+dyes[0][2]*q.z),max(0.f,dyes[1][0]*q.x+dyes[1][1]*q.y+dyes[1][2]*q.z),max(0.f,dyes[2][0]*q.x+dyes[2][1]*q.y+dyes[2][2]*q.z)});}}
    static float density(int l,float e){return along(DARK[l],(e+1.75f)*4)-DARK[l][10];}
};
// As develop(), for the strip itself. `gate` is how wide the picture is on it, in mm; `over` how much more light it gets than the grey card asks for, in stops.
inline void reverse(vector<V>& img,int w,int h,float gate,uint32_t tick,float over=0){
    using T=Kodachrome;const T& lab=T::get();const float um=1000*gate/w,light=over*.30103f+T::CARD;
    vector<float> e[3],speck[3];soak(img,w,h,um,lab.sees,T::CRISP,e,T::BACK);
    #pragma omp parallel for
    for(int l=0;l<3;l++){specks(speck[l],nullptr,w,h,um,tick*3+l);
        for(float& v:e[l])v=log10f(max(1e-5f,v/.16f))+light;
        // The edge effect is one of development, after the light: in the density, not in the exposure, so a lamp draws no black ring round itself.
        vector<float> wide=e[l];for(float& v:wide)v=std::clamp(v,-1.75f,.75f);spread(wide,w,h,T::BESIDE/um);for(size_t n=0;n<wide.size();n++){const float v=std::clamp(e[l][n],-1.75f,.75f);e[l][n]=v+T::EDGE*(v-wide[n]);}}
    #pragma omp parallel for
    for(size_t n=0;n<img.size();n++){
        const float mean=(e[0][n]+e[1][n]+e[2][n])/3;float d[3];
        for(int l=0;l<3;l++){const float v=T::density(l,e[l][n]+T::BETWEEN*(e[l][n]-mean));d[l]=v+T::grain(v)*speck[l][n];}
        const V s=Process::look(lab.screen,V{d[0],d[1],d[2]}*(1/T::MOST));img[n]={max(0.f,s.x),max(0.f,s.y),max(0.f,s.z)};}
}
}
