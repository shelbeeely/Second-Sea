#pragma once
#include "camera.h"
#include <complex>
#include <map>
#include <mutex>
// Jack's own eyes in place of a lens, if somebody asks for them: SECOND_SEA_CAMERA=eye, and only in his film. As with the film camera it
// changes how the world is seen and never what is there. What an eye does differently: the pupil opens in the dark, light scatters in
// the lens and the cornea into fine rays and a faint ring round whatever is bright, the cones give way to the rods where it is dark, and
// only where he looks is it sharp. It has no dark corners, no grain and no glow of film. Sources: REF-38 in docs/ASSET_REGISTER.md.
struct Eye {
    static bool on(){static const bool is=[]{const char* e=getenv("SECOND_SEA_CAMERA");return e&&!strcmp(e,"eye");}();return is;}
    static constexpr float NIT=4;                                     // what 1 in the picture is in the world, in cd/m2: a night with a great fire in it
    static constexpr float LAMP=32000;                                // the lamp of the lighthouse, beside its beam, at 112 m: some 2,500 candela
    static constexpr float AGE=25,NIGHT=.42f;                        // NIGHT: how far the rods may take the colour away. All of it would be a grey film
    static constexpr float ROAMS=.22f;                                // how much of what he cannot tell apart is left out. Whoever watches has eyes as well, and they look elsewhere
    // How wide the pupil is, in mm, for so many cd/m2 over so many square degrees: Watson and Yellott, 2012.
    static float pupil(float light,float area){const float f=powf(max(1e-6f,light*area/846),.41f),d=7.75f-5.75f*f/(f+2);return d+(AGE-28.58f)*(.021323f-.0095623f*d);}
    // How far light strays in the eye, per steradian, `a` degrees off its source, and what part of it at all: Spencer and others, 1995. The
    // third part, .384, does not stray as far as a pixel.
    static float near_(float a){return .478f*20.91f/((a+.02f)*sq(a+.02f));}
    static float wide(float a){return .138f*72.37f/sq(a+.02f);}
    // The fibres of the lens lie eleven thousandths of a millimetre apart, and a grating like that throws a ring at three degrees.
    static float ring(float a,float um){const float r=asinf(um/10.9f)*180/PI;return .0045f*expf(-sq((a-r)/.40f))/(TAU*r*.40f*1.7725f*sq(PI/180));}
    // How much the rods have to say at so many cd/m2: all below a hundredth, nothing above three.
    static float rods(float light){return ss(log10f(3.f),log10f(.01f),log10f(max(1e-5f,light)));}
    // The smallest thing he can tell apart, in minutes of arc: twice as large 2.3 degrees beside what he looks at, and larger in the dark.
    static float least(float beside,float light){return (1+beside/2.3f)*(1+1.1f*sq(max(0.f,1-log10f(max(1e-4f,light)))/2));}
};
struct Dazzle {P at;V light;float clear=3;};                        // a lamp too small and too bright for the picture: where, how much, times a pixel at 960, and how bright it is drawn if nothing is before it
namespace wave {
using C=std::complex<float>;
inline void turn(C* a,int n,bool back){                          // the fast Fourier transform, in place
    for(int i=1,j=0;i<n;i++){int b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j)std::swap(a[i],a[j]);}
    for(int l=2;l<=n;l<<=1){const float s=(back?1:-1)*TAU/l;vector<C> w(l/2);for(int k=0;k<l/2;k++)w[k]={cosf(s*k),sinf(s*k)};
        for(int i=0;i<n;i+=l)for(int k=0;k<l/2;k++){const C u=a[i+k],v=a[i+k+l/2]*w[k];a[i+k]=u+v;a[i+k+l/2]=u-v;}}}
inline void turn(vector<C>& a,int w,int h,bool back){
    for(int j=0;j<h;j++)turn(&a[size_t(j)*w],w,back);
    vector<C> row(h);for(int i=0;i<w;i++){for(int j=0;j<h;j++)row[j]=a[size_t(j)*w+i];turn(row.data(),h,back);for(int j=0;j<h;j++)a[size_t(j)*w+i]=row[j];}
    if(back)for(C& c:a)c/=float(w)*h;}
}
// The light that has strayed, as one picture for what strays from it, 960 wide for every size of the picture.
struct Stray {
    static constexpr int W=2048,H=1024;vector<wave::C> kernel[3];float gone[3];                // gone: how much of its own light each place loses
    explicit Stray(float F){
        // The rays come from grains and fibres in the eye that stand where they stand: fine lines of every strength, the same for each light.
        constexpr int N=4096;vector<float> sum(N+1,0);RNG r{1912};float all=0;vector<float> line(N);for(float& l:line)all+=l=sq(sq(r()))*r()+.02f;for(int i=0;i<N;i++)sum[i+1]=sum[i]+line[i]*N/all;
        const auto rays=[&](float turn,float wide){const float n=min(N*.5f,wide*N/TAU);float a=turn/TAU;a=(a-floorf(a))*N;const auto upto=[&](float x){const float k=floorf(x/N);x-=k*N;const int i=min(N-1,int(x));return k*N+mix(sum[i],sum[i+1],x-i);};return(upto(a+.5f*n)-upto(a-.5f*n))/n;};
        const float px=2/F,um[]={.610f,.550f,.465f};
        for(int c=0;c<3;c++){
            auto& k=kernel[c];k.assign(size_t(W)*H,{});double whole=0;
            for(int j=-408;j<=408;j++)for(int i=-960;i<=960;i++){if(!i&&!j)continue;
                const float l=sqrtf(float(i*i+j*j)),a=atanf(l*px)*180/PI,b=a*.55f/um[c],s=rays(atan2f(j,i),max(.0022f,.8f/l));
                const float v=(Eye::near_(b)*sq(.55f/um[c])*s+Eye::wide(a)*mix(1.f,s,.55f*ss(9,1,a))+Eye::ring(a,um[c])*mix(1.f,s,.6f))*px*px;
                k[size_t(j&(H-1))*W+(i&(W-1))]=v;whole+=v;}
            gone[c]=float(whole);wave::turn(k,W,H,false);}
    }
    static const Stray& of(float F){static std::mutex one;static std::map<int,Stray> all;std::lock_guard<std::mutex> hold(one);return all.try_emplace(int(roundf(F)),roundf(F)).first->second;}
    void spread(vector<V>& p)const{                            // W by H, black where the picture does not reach: what lands there from elsewhere
        vector<wave::C> a(p.size());
        for(int c=0;c<3;c++){const auto of=[c](V& v)->float&{return c==0?v.x:c==1?v.y:v.z;};
            for(size_t i=0;i<a.size();i++)a[i]=of(p[i]);
            wave::turn(a,W,H,false);for(size_t i=0;i<a.size();i++)a[i]*=kernel[c][i];wave::turn(a,W,H,true);
            for(size_t i=0;i<a.size();i++)of(p[i])=max(0.f,a[i].real());}}
};
// `u`, `F` and `metres` as in expose().
inline void see(vector<V>& img,int w,int h,const vector<float>& u,float F,float metres,const vector<Dazzle>& lamps={}){
    const float s=w/float(WIDTH),minute=F*s*PI/180/60;                 // pixels to a minute of arc, in the middle
    double lit=0;for(const V& c:img)lit+=min(40.f,luma(c));
    const float pupil=Eye::pupil(float(lit/img.size())*Eye::NIT,sq(180/PI)*WIDTH*HEIGHT/(F*F)),far=1/metres;
    // What is not at the distance he looks at is soft, and the more the wider his pupil is. What is near lies over what is behind it.
    vector<V> back(img.size()),front(img.size());vector<float> bw(img.size(),0),fw(img.size(),0);
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){const size_t n=size_t(j)*w+i;const float r=.5f*.001f*pupil*fabsf(u[n]-far)*F*s;
        if(r<.7f){back[n]+=img[n];bw[n]+=1;continue;}
        auto& to=u[n]>far?front:back;auto& tw=u[n]>far?fw:bw;const int m=std::clamp(int(3*r*r),12,420);const uint32_t seed=hash32(uint32_t(n)*2654435761u);const float a0=TAU*rnd(seed);
        for(int k=0;k<m;k++){const float l=r*sqrtf((k+.5f)/m),a=a0+k*2.3999632f;const int x=int(floorf(i+.5f+l*cosf(a))),y=int(floorf(j+.5f+l*sinf(a)));if(x<0||y<0||x>=w||y>=h)continue;const size_t q=size_t(y)*w+x;to[q]+=img[n]/float(m);tw[q]+=1.f/m;}}
    for(size_t n=0;n<img.size();n++){const float over=min(1.f,fw[n]);const V b=bw[n]>.02f?back[n]/bw[n]:fw[n]>0?front[n]/fw[n]:img[n];img[n]=fw[n]>1e-4f?mix(b,front[n]/fw[n],over):b;}
    // What strays in the eye, from everything that is bright.
    constexpr int SW=Stray::W,SH=Stray::H;const int TALL=min(560,(h*960+w-1)/w);vector<V> light(size_t(SW)*SH);
    const float step=960.f/w;for(int j=0;j<h;j++)for(int i=0;i<w;i++){const int x=min(959,int((i+.5f)*step)),y=min(TALL-1,int((j+.5f)*step));const V c=img[size_t(j)*w+i];light[size_t(y)*SW+x]+=c*(step*step);}
    constexpr int ROUND=96;
    // The lamps, as much of them as he sees: his hand and the waves hide them, and smoke takes as much of them as it does of their picture. One just past the edge still dazzles him, and less the farther it is.
    vector<Dazzle> glares;for(Dazzle l:lamps){
        l.at={.5f*l.at.x-.5f,.5f*l.at.y-.5f};const float past=max(max(-l.at.x,l.at.x-959),max(-l.at.y,l.at.y-TALL+1));if(past>ROUND-2)continue;
        const int a=std::clamp(int(floorf(l.at.x)),1,957),b=std::clamp(int(floorf(l.at.y)),1,TALL-3);float seen=0;
        for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++)seen=max(seen,luma(light[size_t(b+j)*SW+a+i]));
        l.light=l.light*(mix(clamp(seen/l.clear),1.f,ss(-3,3,past))*ss(ROUND-2,0,past));glares.push_back(l);}
    // The world does not end where the picture does, and what is beyond its edge strays into it: taken for the mirror image of what is inside.
    for(int j=-ROUND;j<TALL+ROUND;j++)for(int i=-ROUND;i<960+ROUND;i++)if(i<0||j<0||i>=960||j>=TALL){
        const auto in=[](int a,int n){return a<0?-1-a:a>=n?2*n-1-a:a;};light[size_t(j&(SH-1))*SW+(i&(SW-1))]=light[size_t(in(j,TALL))*SW+in(i,960)];}
    for(const Dazzle& l:glares){const int a=int(floorf(l.at.x)),b=int(floorf(l.at.y));const float u=l.at.x-a,v=l.at.y-b;
        for(int j=0;j<2;j++)for(int i=0;i<2;i++)light[size_t((b+j)&(SH-1))*SW+((a+i)&(SW-1))]+=l.light*((i?u:1-u)*(j?v:1-v));}
    const Stray& eye=Stray::of(F);eye.spread(light);
    const auto at=[&](float x,float y){x=clamp(x,0,958.99f);y=clamp(y,0,TALL-1.01f);const int a=int(x),b=int(y);const V* p=&light[size_t(b)*SW+a];return mix(mix(p[0],p[1],x-a),mix(p[SW],p[SW+1],x-a),y-b);};
    // The same few places round every pixel, or the softness would be full of grain.
    const auto soft=[&](int i,int j,float r){V sum;float all=0;const int m=int(ceilf(1.6f*r));for(int y=max(0,j-m);y<=min(h-1,j+m);y++)for(int x=max(0,i-m);x<=min(w-1,i+m);x++){const float g=expf(-.9f*(sq(x-i)+sq(y-j))/(r*r));sum+=img[size_t(y)*w+x]*g;all+=g;}return sum/all;};
    vector<V> out(img.size());
    #pragma omp parallel for schedule(static)
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        const size_t n=size_t(j)*w+i;const float beside=atanf(len(P{i+.5f-.5f*w,j+.5f-.5f*h})/(F*s))*180/PI;
        const V came=at((i+.5f)*step-.5f,(j+.5f)*step-.5f);
        V c=img[n];const float here=max(0.f,luma(c)+luma(came))*Eye::NIT,r=.5f*minute*Eye::ROAMS*(Eye::least(beside,here)-1);
if(r>.35f)c=soft(i,j,r);
        // Rods see no colour and are all but blind to red. What they see looks blue-grey.
        const float rod=Eye::rods(here),grey=.62f*c.y+.38f*c.z;c=mix(c,V{.80f,.99f,1.20f}*grey,Eye::NIGHT*rod);
        c=V{c.x*(1-eye.gone[0]),c.y*(1-eye.gone[1]),c.z*(1-eye.gone[2])}+came;
        out[n]=c;}
    img.swap(out);
}
