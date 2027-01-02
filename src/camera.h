#pragma once
#include "modern.h"
#include "sensor.h"
#include <cstring>
// The camera that may take the picture, if somebody asks for one: SECOND_SEA_CAMERA=65mm, alexa65, alexa35 or action. It changes how the picture is
// taken and never what is there. Without it the film is drawn as it always was, by a lens with no faults that sees everything sharp.
struct Cine {
    const char* name;float gate;int blades;float stop;                // the picture on the film or the sensor is so wide, in mm; the f-number
    const Glass& (*glass)(float)=Glass::seeing;const sensor::Chip* chip=nullptr;       // no chip: there is film in it
    float lens=0;                                                      // it has one lens and that stands still, so many mm: what is longer is a part of its picture
    static const Cine* on(){
        static const Cine* const one=[]()->const Cine*{static const Cine all[]={
                {"65mm",52.63f,9,2.8f},                                // Super Panavision 70, introduced in 1959: spherical lenses on 65 mm film, a negative 2.072 inches wide
                {"alexa65",54.12f,9,2.8f,Modern::large,&sensor::ALEV3},    // ARRI ALEXA 65, 2014: a sensor as large as that film, 6560 x 3100
                {"alexa35",27.99f,9,2,Modern::super,&sensor::ALEV4},       // ARRI ALEXA 35, 2022: Super 35, 4608 x 3164
                {"action",6.27f,0,2.7f,Modern::action,&sensor::SMALL,2.68f}};       // one of those that are worn on a helmet
            const char* e=getenv("SECOND_SEA_CAMERA");if(!e||!*e||!strcmp(e,"none")||!strcmp(e,"eye")||!strcmp(e,"bolex"))return nullptr;            // src/eye.h, src/bolex.h
            for(const Cine& c:all)if(!strcmp(c.name,e))return &c;
            fprintf(stderr,"No camera is called %s\n",e);exit(2);}();
        return one;}
    // How wide what one sees is on the sensor, if the picture is made for a lens of `F`. The one of an action camera lays equal angles on equal lengths.
    float across(float F)const{return lens>0?2*lens*atanf(.5f*WIDTH/F):gate;}
    // The camera as a lens of `F` needs it, and how far away what it sees sharp is. The one that stands still is set so that the distance is sharp too.
    Cine with(float F)const{Cine c=*this;if(lens>0)c.gate=lens*WIDTH/F;return c;}
    float sharp(float metres)const{return lens>0?1.35f:metres;}
};
// One lens at one setting: where the light of a point lands on the film, by how far off the middle it is and how far away. All lengths on
// the film are in units of the picture, 1920 across.
struct Setting {
    static constexpr int AWAY=18,RAYS=512;const float CORNER;             // a little more than half the diagonal
    vector<float> near_;                                               // what distances are asked, as 1/m
    struct Ray {float x[3],y[3],free;};vector<Ray> all;vector<float> light,thin;   // light: how much of what the middle gets; thin: how far the lens draws the picture apart there
    float F,close,wide=0,grow=1;                                             // close: 1/m of what is sharp; wide: how far a point spreads for 1/m beside that
    const Glass& glass;
    Setting(const Cine& c,const Glass& made,float F_,float metres,float corner=1062):CORNER(corner),F(F_),close(1/metres),glass(made){
        const float want=c.gate*F/WIDTH,k=glass.focus().length/want;                      // everything in the size of the published lens
        const float M=1000*k;const auto stop=[&](float y){V p{0,y,-1e4f},d{0,0,1},m;glass.through(p,d,1,1,&m);return m.y;};
        const float full=.5f*glass.stopWide(),r=1.f*.1f*full/stop(.1f)*stopped(c,k)/1;                  // the pupil from before
        // The eye of the picture is the middle of that pupil.
        const auto miss=[&](float z){V d=norm(V{0,.01f,1}),p=V{0,0,z}-d*50,m;glass.through(p,d,1,1,&m);return m.y;};const float m0=miss(0),m1=miss(10),eye=-m0*10/(m1-m0),open=stopped(c,k);
        near_={0,.01f,.03f,.1f,.25f,.6f,1.5f,4};near_.push_back(close);near_.push_back(.5f*close);std::sort(near_.begin(),near_.end());near_.erase(std::unique(near_.begin(),near_.end()),near_.end());
        const auto send=[&](float tan_,float u,P at,int colour,V& p,V& d){const float D=u>0?M/u:1e6f;const V from{0,-D*tan_,eye-D},to{at.x,at.y,eye};d=norm(to-from);p=to-d*(60+eye);return glass.through(p,d,colour,open,nullptr,c.blades);};
        // Where light gets through, seen from so far off the axis: the pupil of a wide lens turns towards what it looks at. The rays are sown there.
        struct Patch {float mid,x,y;};const auto patch=[&](float t){float lo=1e9f,hi=-1e9f,x=0;constexpr int N=48;const float step=6*r/N;
            for(int i=0;i<=N/2;i++)for(int j=0;j<=N;j++){const P at{i*step,(j-N/2)*step};V p,d;if(send(t,close,at,1,p,d)<1)continue;lo=min(lo,at.y);hi=max(hi,at.y);x=max(x,at.x);}
            return lo>hi?Patch{0,0,0}:Patch{.5f*(lo+hi),x+.7f*step,.5f*(hi-lo)+.7f*step};};
        const auto sow=[&](Patch q){vector<P> v(RAYS);for(int i=0;i<RAYS;i++){const float a=i*2.3999632f,l=sqrtf((i+.5f)/RAYS);v[i]={l*cosf(a)*q.x,q.mid+l*sinf(a)*q.y};}return v;};
        vector<P> pupil=sow(patch(0));
        // Where the film is: where the light of what is to be sharp comes nearest together.
        float a=0,b=0,z0=glass.length();for(int i=0;i<RAYS;i++)for(int q=0;q<3;q++){V p,d;if(send(0,close,pupil[i],q,p,d)<1)continue;p+=d*((z0-p.z)/d.z);const P l{p.x,p.y},s{d.x/d.z,d.y/d.z};a+=dot(l,s);b+=dot(s,s);}
        const float film=z0-a/b;
        const auto land=[&](V p,V d){p+=d*((film-p.z)/d.z);return P{p.x,p.y};};
        float mean=0;int n=0;for(int i=0;i<RAYS;i++){V p,d;if(send(.02f,close,pupil[i],1,p,d)==1){mean+=land(p,d).y;n++;}}
        const float size=.02f*F/(mean/n);                               // from mm to units of the picture
        all.resize(near_.size()*AWAY*RAYS);light.resize(near_.size()*AWAY);thin.resize(light.size());
        for(int j=0;j<AWAY;j++){const Patch here=patch(CORNER*j/(AWAY-1)/F);pupil=sow(here);for(size_t u=0;u<near_.size();u++){
            const float rho=CORNER*j/(AWAY-1),t=rho/F;Ray* row=&all[(u*AWAY+j)*RAYS];int got=0;
            for(int i=0;i<RAYS;i++){Ray& o=row[i];o.free=0;for(int q=0;q<3;q++){V p,d;const int w=send(t,near_[u],pupil[i],q,p,d);if(q==1&&w==1){o.free=1;got++;}if(w<0){o.x[q]=0;o.y[q]=0;o.free=0;continue;}const P l=land(p,d);o.x[q]=l.x*size;o.y[q]=l.y*size-rho;}}
            light[u*AWAY+j]=got*here.x*here.y*sq(sq(cosf(atanf(t))));
        }}
        // What the lens draws in at the edges would leave them empty. The picture is taken that much smaller out of it.
        for(int j=1;j<AWAY;j++){const float rho=CORNER*j/(AWAY-1);if(rho<380)continue;const Ray* row=&all[(at(close)*AWAY+j)*RAYS];float y=0;int k_=0;for(int i=0;i<RAYS;i++)if(row[i].free>0){y+=row[i].y[1];k_++;}if(k_)grow=max(grow,rho/(rho+y/k_));}
        for(size_t u=0;u<near_.size();u++)for(int j=0;j<AWAY;j++)for(int i=0;i<RAYS;i++){Ray& o=all[(u*AWAY+j)*RAYS+i];const float rho=CORNER*j/(AWAY-1);for(int q=0;q<3;q++){o.x[q]*=grow;o.y[q]=(o.y[q]+rho)*grow-rho;}}
        // How bright it is there: how much of the pupil is open, how much of the world a piece of the film looks at, and that against the middle.
        for(size_t u=0;u<near_.size();u++){vector<float> to(AWAY);for(int j=0;j<AWAY;j++){const Ray* row=&all[(u*AWAY+j)*RAYS];float y=0;int k_=0;for(int i=0;i<RAYS;i++)if(row[i].free>0){y+=row[i].y[1];k_++;}to[j]=CORNER*j/(AWAY-1)+(k_?y/k_:0);}
            for(int j=1;j<AWAY;j++){const int a=j-1,b=min(j+1,AWAY-1);const float step=CORNER/(AWAY-1),big=(to[b]*to[b]-to[a]*to[a])/sq(step)/float(b*b-a*a);thin[u*AWAY+j]=big;light[u*AWAY+j]/=max(.05f,big/sq(grow));}
            const float first=light[u*AWAY]/sq((to[1])/(CORNER/(AWAY-1))/grow);for(int j=1;j<AWAY;j++)light[u*AWAY+j]/=first;light[u*AWAY]=1;thin[u*AWAY]=sq(to[1]/(CORNER/(AWAY-1)));}
        const Ray* row=&all[(near_.size()-1)*AWAY*RAYS];float far=0;for(int i=0;i<RAYS;i++)if(row[i].free>0)far=max(far,len(P{row[i].x[1],row[i].y[1]}));wide=far/max(.01f,near_.back()-close);
    }
    float stopped(const Cine& c,float)const{return min(1.f,glass.fastest()/c.stop);}
    int at(float u)const{int k=0;while(k+2<int(near_.size())&&near_[k+1]<=u)k++;return k;}
};
// What the one who pulls the focus looks at, if nobody says: what is nearest to the middle of the picture, weighed by how much of it there is.
inline float subject(const vector<float>& u,int w,int h){
    vector<float> all;for(int j=int(.30f*h);j<int(.75f*h);j+=2)for(int i=int(.36f*w);i<int(.64f*w);i+=2)all.push_back(u[size_t(j)*w+i]);
    if(all.empty())return 100;
    const size_t k=all.size()*6/10;std::nth_element(all.begin(),all.begin()+k,all.end());return 1/max(.002f,all[k]);}
// Every point of the picture sends its light through the lens, and it lands where the glass takes it. What is out of focus is kept in
// two sheets of its own, before and behind what is sharp, so that a blurred background does not run over a sharp edge.
// `u` is how near what each pixel shows is, in 1/m, 0 for the sky; `F` how long the lens is, in units of the picture; `metres` what is sharp.
inline void through(const Setting& lens,vector<V>& img,int w,int h,const vector<float>& u,uint32_t tick){
    const float s=w/float(WIDTH),px=1/s;
    struct Sheet {vector<V> c;vector<float> w;};Sheet sheet[3];for(Sheet& q:sheet){q.c.assign(img.size(),{});q.w.assign(img.size(),0);}
    using T=Setting;const float one=lens.wide*s;                     // how many pixels a point spreads for 1/m beside what is sharp
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        const size_t n=size_t(j)*w+i;const V col=img[n];const P o{(i+.5f)*px-960,(j+.5f)*px-(.5f*h*px)};const float rho=len(o);const P out=rho>1e-3f?o*(1/rho):P{0,1},side{-out.y,out.x};
        const float a=min(T::AWAY-1.001f,rho/lens.CORNER*(T::AWAY-1));const int k=int(a);const float fa=a-k;
        const int b=lens.at(u[n]);const float fb=clamp((u[n]-lens.near_[b])/(lens.near_[b+1]-lens.near_[b]));
        const float soft=one*fabsf(u[n]-lens.close),apart=ss(.6f,1.6f,soft),bright=max({col.x,col.y,col.z});
        const int m=std::clamp(int(16+2.2f*soft+(bright>1.5f?2.5f*soft*soft:0)),16,int(T::RAYS));
        const T::Ray* r[4]={&lens.all[(b*T::AWAY+k)*T::RAYS],&lens.all[(b*T::AWAY+k+1)*T::RAYS],&lens.all[((b+1)*T::AWAY+k)*T::RAYS],&lens.all[((b+1)*T::AWAY+k+1)*T::RAYS]};
        const float g[4]={(1-fb)*(1-fa),(1-fb)*fa,fb*(1-fa),fb*fa};
        const float light=g[0]*lens.light[b*T::AWAY+k]+g[1]*lens.light[b*T::AWAY+k+1]+g[2]*lens.light[(b+1)*T::AWAY+k]+g[3]*lens.light[(b+1)*T::AWAY+k+1];
        const uint32_t seed=hash32(uint32_t(n)*2654435761u^tick*83492791u);const int start=seed%T::RAYS;
        // The rays are laid out like the seeds of a sunflower: every so-manieth is a sunflower again.
        int id[T::RAYS];float free[T::RAYS],sum=0;for(int q=0;q<m;q++){id[q]=int((start+(q+.5f)*T::RAYS/m))%T::RAYS;free[q]=0;for(int e=0;e<4;e++)free[q]+=g[e]*r[e][id[q]].free;sum+=free[q];}
        if(sum<=0||light<=0)continue;                                  // the lens does not see so far off its axis
        const int behind=u[n]>lens.close?2:0;const float jx=rnd(seed+1),jy=rnd(seed+2),loose=max(0.f,lens.grow-1);    // drawn apart, it has to close the gaps
        for(int q=0;q<m;q++){if(free[q]<=0)continue;const float w_=free[q]/sum,qx=(fract(jx+.7548777f*q)-.5f)*loose,qy=(fract(jy+.5698403f*q)-.5f)*loose;
            for(int e=0;e<3;e++){
                float x=0,y=0;for(int z=0;z<4;z++){x+=g[z]*r[z][id[q]].x[e];y+=g[z]*r[z][id[q]].y[e];}
                const P to=side*x+out*y;const float ax=i+to.x*s+qx,ay=j+to.y*s+qy;const int gx=int(floorf(ax)),gy=int(floorf(ay));const float lit=light*(e==0?col.x:e==1?col.y:col.z);
                for(int z=0;z<4;z++){                                 // on the four pixels it falls between
                    const int cx=gx+(z&1),cy=gy+(z>>1);if(cx<0||cy<0||cx>=w||cy>=h)continue;const size_t at=size_t(cy)*w+cx;const float part=w_*(z&1?ax-gx:1-ax+gx)*(z>>1?ay-gy:1-ay+gy);
                    for(int layer:{1,behind}){const float share=(layer==1?1-apart:apart)*part;if(share<=0)continue;V& v=sheet[layer].c[at];(e==0?v.x:e==1?v.y:v.z)+=lit*share;if(e==1)sheet[layer].w[at]+=share;}}
            }}
    }
    const float* thin=&lens.thin[lens.at(lens.close)*T::AWAY];
    for(size_t n=0;n<img.size();n++){
        const float a=min(T::AWAY-1.001f,len(P{(int(n%w)+.5f)*px-960,(int(n/w)+.5f-.5f*h)*px})/lens.CORNER*(T::AWAY-1)),full=mix(thin[int(a)],thin[int(a)+1],a-int(a));V sum;float left=1;
        for(int layer:{2,1,0}){const float w_=sheet[layer].w[n];if(w_<=1e-4f)continue;const float over=layer?min(1.f,1.06f*w_*full):1;sum+=sheet[layer].c[n]*(left*over/w_);left*=1-over;}
        img[n]=left<1?sum/(1-left):V{-1,0,0};
    }
    // Where the picture is stretched a pixel may have got nothing by chance: it is what is round it. Beyond what the lens sees it is dark.
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){V& p=img[size_t(j)*w+i];if(p.x>=0)continue;V sum;int got=0;for(int y=max(0,j-1);y<=min(h-1,j+1);y++)for(int x=max(0,i-1);x<=min(w-1,i+1);x++){const V& q=img[size_t(y)*w+x];if(q.x>=0){sum+=q;got++;}}p=got>2?sum/float(got):V{};}
}
inline void expose(vector<V>& img,int w,int h,const vector<float>& u,float F,float metres,uint32_t tick){
    if(const Cine* camera=Cine::on())through(Setting(camera->with(F),camera->glass(1043/F),F,camera->sharp(metres)),img,w,h,u,tick);}
// Then the film in it, a negative and the print that a cinema shows of it, or the sensor. `s` is how many pixels go to a unit of the picture. Out comes
// what the screen is told, 0 to 1.
inline void filmed(vector<V>& img,int w,int h,float s,float F,uint32_t tick){
    const Cine& camera=*Cine::on();const float gate=camera.across(F)*w/(s*WIDTH);
    if(camera.chip){sensor::develop(img,w,h,gate,tick,*camera.chip);return;}
    film::develop(img,w,h,gate,tick);for(V& p:img)p={powf(clamp(p.x),1/2.2f),powf(clamp(p.y),1/2.2f),powf(clamp(p.z),1/2.2f)};}
