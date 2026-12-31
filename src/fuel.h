#pragma once
#include "core.h"
#include <filesystem>
#include <fstream>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <unistd.h>
#if defined(__SSE2__)
#include <xmmintrin.h>
#endif
// What burns on the water is the fuel of DF-0301 (owner, 2026-12-30: "it's a liquid burning on the surface, mixed into
// the water"). First the liquid: a film some millimetres thick, seen from above. It wells up out of the wreck, runs apart
// under its own weight, goes with the wind, the swell and the eddies, and is beaten into the water where a crest breaks. What
// is under rises again. It is Jet A-1, a kerosene, of which a 707 carries 71,200 litres; some hundreds of them lie here. A
// pool of it burns down 2.9 millimetres a minute and makes much soot. Where the film is thinner than a millimetre the sea
// puts it out. Then the fire, in three dimensions: vapour comes off the film where it burns and has to find air before it
// can. That heats and lifts it, and tears it into tongues. The soot glows while it is hot and is the black smoke after.
// In metres and seconds; x to the right and z away from him, as he sees it from the water. The time is that of the shot he
// comes up in. Worked out once and kept with the other caches, so every camera and every process has the same.
// A box of air over it, in cells.
struct Air {int x,z,y;float size,from,to;int steps,kept;float left,front;       // steps and pictures a second; where its corner is
    constexpr int n()const{return x*z*y;}constexpr int pictures()const{return int((to-from)*kept+.5f)+1;}
    constexpr float tall()const{return y*size;}};
struct Fuel {
    // ---- the liquid ------------------------------------------------------
    static constexpr int X=224,Z=150,L=X*Z;static constexpr float CELL=.3f,WIDE=X*CELL,DEEP=Z*CELL,CRASH=-14,ENDS=121;
    static constexpr int SLOW=2,OPENS=-7,FILMS=(int(ENDS)-OPENS)*SLOW+1;            // pictures a second, from when he is under it
    static constexpr float LEAST=1;                                    // millimetres that burn
    struct Film {float thick,under,lit;};                              // millimetres on the water, and in it; how much of it burns
    struct Spill {float x,z,r,mm,wells;};                              // where the tanks broke, how much lay there, and what still comes up, in mm a second
    // The first is at the torn end of the tail, the last to the right of the tower as he sees it. Between them he sees the
    // tower, and there he swims through.
    static constexpr Spill SPILLS[]={{-12,24.5f,1.7f,6,.80f},{-18,22,1.8f,6,.75f},{-15.5f,28.5f,2.0f,6,.75f},{-8,33.5f,1.7f,6,.70f},{-2.6f,37,1.4f,5,.70f},{25.5f,30.5f,1.3f,6,.95f}};
    // The swell as the film feels it: how the water goes to and fro, and where it breaks.
    static constexpr float WAVE[][5]={{.21f,.06f,1.45f,.95f,0},{-.12f,.40f,2.02f,.55f,1.7f},{.52f,.22f,2.36f,.34f,4.1f}};      // along x and z, per second, metres a second, where it is at first
    static V moves(float x,float z,float t){
        V u{-.16f,0,.03f};float crest=0;                               // three hundredths of the wind
        for(auto& w:WAVE){const float k=sqrtf(w[0]*w[0]+w[1]*w[1]),a=w[0]*x+w[1]*z-w[2]*t+w[4],s=sinf(a);u.x+=w[3]*s*w[0]/k;u.z+=w[3]*s*w[1]/k;crest+=w[3]*s;}
        auto swirl=[&](float s,float a,float turn){const float e=.4f,p=x/s,q=z/s;auto f=[&](float i,float j){return field.n(i+turn*t,j-.6f*turn*t);};
            u.x+=a*(f(p,q+e)-f(p,q-e))/(2*e);u.z-=a*(f(p+e,q)-f(p-e,q))/(2*e);};
        swirl(5.5f,.55f,.05f);swirl(2.1f,.30f,.11f);
        u.y=ss(1.22f,1.7f,crest+.55f*field.n(.21f*x+3*t*.1f,.23f*z-.4f*t));return u;      // up: how hard it breaks
    }
    struct Liquid {vector<float> thick=vector<float>(L),under=thick,lit=thick;};
    static void step(Liquid& a,float t,float dt){
        static vector<float> vx(L),vz(L),breaks(L);static vector<float> next(L),old(L);
        #pragma omp parallel for
        for(int j=0;j<Z;j++)for(int i=0;i<X;i++){const V u=moves((i+.5f)*CELL-.5f*WIDE,(j+.5f)*CELL,t);vx[j*X+i]=u.x;vz[j*X+i]=u.z;breaks[j*X+i]=u.y;}
        // What leaves one cell comes into the next: nothing is lost on the way but over the edge.
        auto flows=[&](vector<float>& h,float with,bool spreads,float blur){
            old=h;
            #pragma omp parallel for
            for(int j=0;j<Z;j++)for(int i=0;i<X;i++){
                float in=0;
                auto side=[&](int di,int dj,float sign){                // through the side towards di,dj
                    const int n=j*X+i,ni=i+di,nj=j+dj;const bool out=ni<0||nj<0||ni>=X||nj>=Z;const int m=out?n:nj*X+ni;
                    const float v=with*.5f*(di?vx[n]+vx[m]:vz[n]+vz[m])*sign;const int up=v>0?n:m;if(out&&v<=0)return;
                    const int ui=up%X,uj=up/X;const auto at=[&](int x,int z){return old[std::clamp(z,0,Z-1)*X+std::clamp(x,0,X-1)];};
                    const float e=old[up],f=at(ui+di,uj+dj)-e,b=e-at(ui-di,uj-dj),slope=(v>0?1.f:-1.f)*(f*b>0?(fabsf(f)<fabsf(b)?f:b):0);      // steepest that makes no new hill
                    float q=v*(e+.5f*slope*(1-fabsf(v)*dt/CELL));
                    if(!out){const float d=old[m]-old[n],mean=.5f*(old[m]+old[n]);q-=(blur+(spreads&&max(old[m],old[n])>.25f?min(.11f,.0045f*mean*mean):0))*d/CELL;}
                    in-=q*dt/CELL;};
                side(1,0,1);side(-1,0,-1);side(0,1,1);side(0,-1,-1);
                next[j*X+i]=max(0.f,old[j*X+i]+in);
            }
            h.swap(next);
        };
        flows(a.thick,1,true,0);flows(a.under,.6f,false,.05f);
        old=a.lit;
        #pragma omp parallel for
        for(int j=0;j<Z;j++)for(int i=0;i<X;i++){
            const int n=j*X+i;float &h=a.thick[n],&u=a.under[n];
            const float down=h*(1-expf(-2.4f*breaks[n]*dt)),up=u*(1-expf(-.10f*dt));h+=up-down;u+=down-up;u*=1-.004f*dt;
            const float x=(i+.5f)*CELL-.5f*WIDE,z=(j+.5f)*CELL;
            for(auto& s:SPILLS){const float r=len(P{x-s.x,z-s.z});if(r<.6f*s.r)h+=s.wells*dt*3*(1-r/(.6f*s.r))*(1+.6f*ss(28,58,t))*ss(122,84,t);}
            // The fire goes with the film, and from one place to the next where there is enough of it.
            const float bx=clamp(i-vx[n]*dt/CELL,0,X-1.01f),bz=clamp(j-vz[n]*dt/CELL,0,Z-1.01f);const int k=int(bz)*X+int(bx);const float p=bx-int(bx),q=bz-int(bz);
            float b=mix(mix(old[k],old[k+1],p),mix(old[k+X],old[k+X+1],p),q),near=0;
            for(int e=-1;e<=1;e++)for(int f=-1;f<=1;f++)near=max(near,old[std::clamp(j+e,0,Z-1)*X+std::clamp(i+f,0,X-1)]);
            if(h>LEAST)b+=4.5f*near*(1-b)*dt;else b-=3.2f*(1-h/LEAST)*dt;
            b=clamp(b-5*breaks[n]*dt);a.lit[n]=b;h=max(0.f,h-.048f*b*dt);                             // 2.9 millimetres a minute
        }
    }
    void spill(uint8_t* film){
        Liquid a;
        for(int j=0;j<Z;j++)for(int i=0;i<X;i++){const float x=(i+.5f)*CELL-.5f*WIDE,z=(j+.5f)*CELL;for(auto& s:SPILLS){const float r=len(P{x-s.x,z-s.z})/s.r*(1+.45f*field.n(.35f*x,.35f*z)+.2f*field.n(x,z));a.thick[j*X+i]+=s.mm*ss(1.05f,.75f,r);}a.lit[j*X+i]=a.thick[j*X+i]>LEAST;}
        constexpr int PACE=20;const int steps=int((ENDS-CRASH)*PACE);
        for(int k=0;k<=steps;k++){
            const float t=CRASH+k/float(PACE);step(a,t,1.f/PACE);
            if(t>OPENS-.001f&&(k%(PACE/SLOW))==0){const int f=int((t-OPENS)*SLOW+.5f);if(f>=FILMS)break;uint8_t* o=film+size_t(f)*L*3;
                for(int n=0;n<L;n++){o[3*n]=uint8_t(255*sqrtf(clamp(a.thick[n]/14))+.5f);o[3*n+1]=uint8_t(255*sqrtf(clamp(a.under[n]/14))+.5f);o[3*n+2]=uint8_t(255*clamp(a.lit[n]*ss(.6f*LEAST,2.f*LEAST,a.thick[n]))+.5f);}}
        }
    }
    Film at(float x,float z,float t)const{
        const float i=x/CELL+.5f*X-.5f,j=z/CELL-.5f,f=clamp((t-OPENS)*SLOW,0.f,FILMS-1.001f);if(i<0||j<0||i>=X-1||j>=Z-1)return{};
        const int n=int(j)*X+int(i),k=int(f);const float p=i-int(i),q=j-int(j);float v[3]{};
        for(int e=0;e<2;e++){const uint8_t* a=data+4+(size_t(k+e)*L+n)*3;const float w=(e?f-k:1-f+k)/255;for(int c=0;c<3;c++)v[c]+=w*mix(mix(float(a[c]),float(a[3+c]),p),mix(float(a[3*X+c]),float(a[3*X+3+c]),p),q);}
        return{14*v[0]*v[0],14*v[1]*v[1],v[2]};
    }

    // ---- the fire --------------------------------------------------------
    // Small cells while he is in the midst of it, larger ones for the two minutes after, when it is seen from far off.
    static constexpr Air NEAR{224,150,64,.3f,0,8,48,24,-33.6f,0},FAR{134,90,40,.5f,6,ENDS,24,12,-33.5f,0};
    // And a large one for the smoke, which goes on with the wind when the flames are over. It has the flames from the others.
    static constexpr Air ALOFT{136,64,56,1.25f,0,ENDS,12,3,-136.4f,-17.5f};
    static float wind(float y){return -1.f-4.6f*powf(clamp(y/10,.02f,8.f),.35f);}
    // It never comes from quite the same side for long. For the first half minute it keeps the smoke out of the line
    // from any lens to the lighthouse: in the wide storm the tower has to stand clear.
    static float swings(float t){return -2.f+3.3f*ss(31,50,t)*(.5f-.5f*cosf(TAU*(t-31)/44))+.4f*sinf(TAU*t/17);}
    // How much of what is there comes from the box of the flames, and not from that of the smoke.
    static float within(float x,float y,float z){const float s=FAR.tall();return ss(0,5,min({x+33.5f,33.5f-x,z,DEEP-z}))*ss(s-.6f,s-7,y);}
    // The air on a staggered grid: speeds on the sides of the cells, the rest in their middle. Heat 1 is 1000 degrees.
    struct Flames {
        const Fuel& film;const Air g;const int X,Z,Y,N,W,U;const float h,dt;
        vector<float> u,v,w,heat,soot,gas,p,div,b,cx,cy,cz,curl,dx,dy,dz,tmp;
        Flames(const Fuel& f,const Air& a):film(f),g(a),X(a.x),Z(a.z),Y(a.y),N(a.n()),W(X),U(X*Z),h(a.size),dt(1.f/a.steps),u(N),v(N),w(N),heat(N),soot(N),gas(N),p(N),div(N),b(N),cx(N),cy(N),cz(N),curl(N),dx(N),dy(N),dz(N),tmp(N){for(int n=0;n<N;n++)u[n]=.6f*wind((n/U+.5f)*h);}
        template<class F> void each(F f){
            #pragma omp parallel for schedule(static)
            for(int j=0;j<Y;j++)for(int k=0;k<Z;k++){const int r=(j*Z+k)*X;for(int i=0;i<X;i++)f(i,j,k,r+i);}
        }
        float tap(const vector<float>& q,float x,float y,float z,float* lo=nullptr,float* hi=nullptr)const{
            x=clamp(x,0,X-1.001f);y=clamp(y,0,Y-1.001f);z=clamp(z,0,Z-1.001f);const int i=int(x),j=int(y),k=int(z);const float a=x-i,e=y-j,c=z-k;const float* s=&q[(j*Z+k)*X+i];
            const float o[8]={s[0],s[1],s[W],s[W+1],s[U],s[U+1],s[U+W],s[U+W+1]};if(lo){*lo=*std::min_element(o,o+8);*hi=*std::max_element(o,o+8);}
            return mix(mix(mix(o[0],o[1],a),mix(o[2],o[3],a),c),mix(mix(o[4],o[5],a),mix(o[6],o[7],a),c),e);
        }
        // Most of the air is empty. `span` is where in each row there is something, or may be after the next step.
        struct Span {int from,to;};vector<Span> own=vector<Span>(size_t(Y)*Z),span=own;
        void look(){
            constexpr int FAR_=4;
            #pragma omp parallel for schedule(static)
            for(int r=0;r<Y*Z;r++){Span s{X,0};for(int i=0,n=r*X;i<X;i++,n++)if(heat[n]+soot[n]+gas[n]>1e-3f){s.from=min(s.from,i);s.to=i+1;}else heat[n]=soot[n]=gas[n]=0;own[r]=s;}
            #pragma omp parallel for schedule(static)
            for(int j=0;j<Y;j++)for(int k=0;k<Z;k++){Span s{X,0};for(int e=max(0,j-FAR_);e<=min(Y-1,j+FAR_);e++)for(int f=max(0,k-FAR_);f<=min(Z-1,k+FAR_);f++){s.from=min(s.from,own[e*Z+f].from);s.to=max(s.to,own[e*Z+f].to);}span[j*Z+k]={max(0,s.from-FAR_),s.to?min(X,s.to+FAR_):0};}
        }
        template<class F> void where(vector<float>& q,F f){
            #pragma omp parallel for schedule(dynamic,32)
            for(int r=0;r<Y*Z;r++){float* o=&q[size_t(r)*X];const Span s=span[r];if(s.to<=s.from){std::fill(o,o+X,0.f);continue;}std::fill(o,o+s.from,0.f);std::fill(o+s.to,o+X,0.f);for(int i=s.from;i<s.to;i++)o[i]=f(i,r/Z,r%Z,r*X+i);}
        }
        void carry(vector<float>& q){                                  // there and back: what the way there blurs is put right
            where(tmp,[&](int i,int j,int k,int n){return tap(q,i-dx[n],j-dy[n],k-dz[n]);});
            where(b,[&](int i,int j,int k,int n){float lo,hi;const float there=tap(q,i-dx[n],j-dy[n],k-dz[n],&lo,&hi);return hi<=0?0:clamp(there+.5f*(q[n]-tap(tmp,i+dx[n],j+dy[n],k+dz[n])),lo,hi);});
            q.swap(b);
        }
        // Carrying it that way makes a little soot out of nothing, half a percent a step, and over a hundred metres that is as much again.
        // So it is counted before and after, and what is too much, but for what has blown out of the box, is taken off again.
        double all(const vector<float>& q)const{double sum=0;
            #pragma omp parallel for schedule(static) reduction(+:sum)
            for(int n=0;n<N;n++)sum+=q[n];
            return sum;}
        double leaves(const vector<float>& q)const{double sum=0;const float c=dt/h;
            for(int j=0;j<Y;j++)for(int k=0;k<Z;k++){const int n=(j*Z+k)*X;sum+=q[n]*max(0.f,-u[n])+q[n+X-1]*max(0.f,u[n+X-1]);}
            for(int j=0;j<Y;j++)for(int i=0;i<X;i++){const int n=j*U+i,m=n+(Z-1)*X;sum+=q[n]*max(0.f,-w[n])+q[m]*max(0.f,w[m]);}
            for(int n=N-U;n<N;n++)sum+=q[n]*max(0.f,v[n]);
            return sum*c;}
        void keeps(vector<float>& q){const double was=all(q)-leaves(q);carry(q);const double is=all(q);if(is>1&&was>0){const float part=clamp(float(was/is),.95f,1.05f);each([&](int,int,int,int n){q[n]*=part;});}}
        // Smoke has no fire of its own: where the flames are it is as they are, and past them it only cools and thins.
        void follows(float t){
            each([&](int i,int j,int k,int n){
                heat[n]*=1-dt*(.05f+.85f*heat[n]*heat[n]*heat[n]);soot[n]*=1-.01f*dt;div[n]=0;
                const V p{g.left+(i+.5f)*h,(j+.5f)*h,g.front+(k+.5f)*h};if(const float w=within(p.x,p.y,p.z);w>0){
                    P s;for(int e=0;e<8;e++)s=s+film.fire(p.x+(e&1?.3f:-.3f),p.y+(e&2?.3f:-.3f),p.z+(e&4?.3f:-.3f),t)*.125f;
                    heat[n]=mix(heat[n],s.x,w);soot[n]=mix(soot[n],s.y,w);}});
        }
        void step(float t,float side=0){
            if(h>1)follows(t);else{
            // Vapour off the film, in puffs. It is warm already.
            #pragma omp parallel for schedule(static)
            for(int k=0;k<Z;k++)for(int i=0;i<X;i++){
                const float x=g.left+(i+.5f)*h,z=g.front+(k+.5f)*h,lit=film.at(x,z,t).lit;if(lit<.02f)continue;
                const float puff=clamp(.72f+.6f*field.n(.33f*x+.9f*t,.33f*z-1.7f*t)+.45f*field.n(1.1f*x,1.1f*z+4*t),.05f,1.5f);
                for(int j=0;j*h<.55f;j++){const int n=(j*Z+k)*X+i;gas[n]=max(gas[n],lit*puff);heat[n]=max(heat[n],.46f*lit);if(j)v[n]=max(v[n],1.3f*lit*puff);}
            }
            // It burns where there is air, swells, and cools by its own light. Rich and hot it makes soot, lean and hot it burns that too.
            each([&](int,int,int,int n){
                const float air=max(0.f,1-1.35f*gas[n]);float T=heat[n];const float burns=min(gas[n],dt*gas[n]*(4.5f*air*ss(.12f,.4f,T)+.35f));
                gas[n]-=burns;T+=2.05f*burns;heat[n]=max(0.f,T-dt*(.30f*T+.85f*T*T*T*T));div[n]=1.35f*burns/dt;
                soot[n]=min(2.5f,(soot[n]+1.15f*burns+.5f*dt*gas[n]*ss(.3f,.8f,T))*(1-dt*(.10f+1.5f*air*ss(.75f,1.1f,T))));});}
            #pragma omp parallel for schedule(static)
            for(int n=U;n<N;n++){const float T=.5f*(heat[n]+heat[n-U]);v[n]+=dt*9.8f*((h>1?1.6f:1.f)*3*T/(1+1.2f*T)-.02f*(soot[n]+soot[n-U]));}       // the flames lose more heat on their way here than real ones
            // The small eddies that the grid swallows are given back, and the wind that comes to the flames is never even.
            each([&](int i,int j,int k,int n){
                if(!i||!j||!k||i==X-1||j==Y-1||k==Z-1){curl[n]=0;return;}
                const auto mid=[&](const vector<float>& q,int m,int next){return m+next<N?.5f*(q[m]+q[m+next]):q[m];};const auto a=[&](int m){return mid(u,m,1);};const auto c=[&](int m){return mid(v,m,U);};const auto e=[&](int m){return mid(w,m,W);};
                cx[n]=.5f*(e(n+U)-e(n-U)-c(n+W)+c(n-W));cy[n]=.5f*(a(n+W)-a(n-W)-e(n+1)+e(n-1));cz[n]=.5f*(c(n+1)-c(n-1)-a(n+U)+a(n-U));curl[n]=sqrtf(cx[n]*cx[n]+cy[n]*cy[n]+cz[n]*cz[n]);});
            #pragma omp parallel for schedule(static)
            for(int j=2;j<Y-2;j++)for(int k=2;k<Z-2;k++)for(int i=2;i<X-2;i++){
                const int n=(j*Z+k)*X+i;const float on=min(1.f,1.6f*heat[n]+.5f*soot[n]);if(on<.02f)continue;
                V e{curl[n+1]-curl[n-1],curl[n+U]-curl[n-U],curl[n+W]-curl[n-W]};e=e*(6*h*dt*on/(sqrtf(dot(e,e))+1e-4f));
                const float q=h>1?.4f:1.f,x=.55f*q*i*h,y=.42f*q*j*h-1.9f*q*t,z=.55f*q*k*h,s=9*dt*on;
                u[n]+=e.y*cz[n]-e.z*cy[n]+s*field.n(y+.31f*x,z+.2f*x);v[n]+=e.z*cx[n]-e.x*cz[n]+.5f*s*field.n(x+.41f*z+90,z-.38f*x+1.1f*t);w[n]+=e.x*cy[n]-e.y*cx[n]+s*field.n(x-.27f*z+50,y+.33f*z);
            }
            #pragma omp parallel for schedule(static)
            for(int j=0;j<Y;j++)for(int k=0;k<Z;k++){
                const float y=(j+.5f)*h,blows=wind(y)*(1+.30f*field.n(.10f*k*h+.7f*t,.16f*y+.3f*t));
                for(int i=0,n=(j*Z+k)*X;i<X;i++,n++){const int rim=min({i,X-1-i,k,Z-1-k});u[n]+=(blows-u[n])*(rim<5?(5-rim)*.12f:.25f*dt);if(h>1)w[n]+=(side-w[n])*(rim<5?(5-rim)*.12f:.25f*dt);else if(rim<5)w[n]*=1-(5-rim)*.12f;}
            }
            // No air is made or lost but by the heat. The sides are open, the sea is not.
            each([&](int i,int j,int k,int n){div[n]=(i<X-1?u[n+1]:u[n])-u[n]+(j<Y-1?v[n+U]:v[n])-(j?v[n]:0)+(k<Z-1?w[n+W]:w[n])-w[n]-div[n]*h;});
            for(int pass=0;pass<52;pass++){
                #pragma omp parallel for schedule(static)
                for(int j=0;j<Y;j++)for(int k=0;k<Z;k++){const int r=(j*Z+k)*X;for(int i=(j+k+pass)&1;i<X;i+=2){const int n=r+i;p[n]+=1.7f*(((i?p[n-1]:0)+(i<X-1?p[n+1]:0)+(k?p[n-W]:0)+(k<Z-1?p[n+W]:0)+(j?p[n-U]:p[n])+(j<Y-1?p[n+U]:0)-div[n])/6-p[n]);}}
            }
            each([&](int i,int j,int k,int n){u[n]-=p[n]-(i?p[n-1]:0);v[n]=j?v[n]-p[n]+p[n-U]:0;w[n]-=p[n]-(k?p[n-W]:0);});
            // Everything goes with the air.
            each([&](int i,int j,int k,int n){
                const float c=dt/h,x=i-.25f*c*(u[n]+(i<X-1?u[n+1]:u[n])),y=j-.25f*c*(v[n]+(j<Y-1?v[n+U]:v[n])),z=k-.25f*c*(w[n]+(k<Z-1?w[n+W]:w[n]));dx[n]=c*tap(u,x+.5f,y,z);dy[n]=c*tap(v,x,y+.5f,z);dz[n]=c*tap(w,x,y,z+.5f);});
            look();carry(heat);if(h>1)keeps(soot);else carry(soot);carry(gas);
            each([&](int i,int j,int k,int n){
                const auto side=[&](const vector<float>& q,int m){return tap(q,i-.5f*(dx[n]+dx[m]),j-.5f*(dy[n]+dy[m]),k-.5f*(dz[n]+dz[m]));};b[n]=side(u,i?n-1:n);tmp[n]=j?side(v,n-U):0;cx[n]=side(w,k?n-W:n);});
            u.swap(b);v.swap(tmp);w.swap(cx);
        }
    };
    // What is kept of it: heat and soot, picture by picture. Most of the air is empty, so each upright row of cells has only
    // what lies between the lowest and the highest that is not.
    struct Row {uint16_t at;uint8_t from,to;};
    static constexpr int COLD=6,CLEAN=10;
    // Numbers next to nothing cost a processor a hundred times as much as others. Here they are nothing.
    static void nothing(bool on){
#if defined(__SSE2__)
        #pragma omp parallel
        _mm_setcsr(on?_mm_getcsr()|0x8040:_mm_getcsr()&~0x8040u);
#endif
    }
    void burn(const Air& g,size_t index,vector<uint8_t>& out)const{
        nothing(true);
        Flames f(*this,g);const int every=g.steps/g.kept,last=(g.pictures()-1)*every;
        const int early=g.size>1?24:4;                                 // the smoke has a long way to go before he sees it
        for(int s=-early*g.steps;s<=last;s++){
            const float t=g.from+s*f.dt;f.step(g.size>1&&t<0?early+t:t,swings(max(0.f,t)));if(s<0||s%every)continue;
            const size_t head=out.size();memcpy(&out[index+size_t(s/every)*8],&head,8);out.resize(head+size_t(g.z)*4+size_t(g.x)*g.z*sizeof(Row));
            for(int k=0;k<g.z;k++){
                const uint32_t start=uint32_t(out.size()-head);memcpy(&out[head+k*4],&start,4);
                for(int i=0;i<g.x;i++){
                    uint8_t o[256][2];int lo=g.y,hi=0;for(int j=0;j<g.y;j++){const int n=(j*g.z+k)*g.x+i;o[j][0]=uint8_t(255*clamp(f.heat[n]/HOT)+.5f);o[j][1]=uint8_t(255*sqrtf(clamp(f.soot[n]/2.5f))+.5f);if(o[j][0]>COLD||o[j][1]>CLEAN){lo=min(lo,j);hi=j+1;}}
                    const Row r{uint16_t((out.size()-head-start)/2),uint8_t(min(lo,hi)),uint8_t(hi)};memcpy(&out[head+g.z*4+(size_t(k)*g.x+i)*sizeof(Row)],&r,sizeof r);out.insert(out.end(),o[r.from],o[r.from]+2*(r.to-r.from));
                }
            }
            while(out.size()&7)out.push_back(0);
        }
        nothing(false);
    }
    static constexpr float HOT=1.6f;
    struct Picture {                                                   // one of them
        const uint8_t* a;const Air& g;
        const Row& row(int i,int k)const{return ((const Row*)(a+g.z*4))[size_t(k)*g.x+i];}
        const uint8_t* cells(int i,int k)const{return a+((const uint32_t*)a)[k]+size_t(row(i,k).at)*2;}
        void add(float x,float y,float z,float part,P& v)const{         // in cells
            const int e=int(x),h=int(z),u=int(y);const float p=x-e,r=z-h,q=y-u;
            for(int s=0;s<4;s++){const int i=e+(s&1),k=h+(s>>1);const Row& o=row(i,k);if(u+1<o.from||u>=o.to)continue;const uint8_t* c=cells(i,k)-2*o.from;const float w=part*(s&1?p:1-p)*(s>>1?r:1-r);
                for(int j=u;j<u+2;j++)if(j>=o.from&&j<o.to){const float l=w*(j>u?q:1-q);v.x+=l*c[2*j];v.y+=l*c[2*j+1];}}
        }
    };
    enum Box {CLOSE,WHOLE,SMOKE};
    static const Air& box(int b){return b==SMOKE?ALOFT:b?FAR:NEAR;}
    Picture picture(int b,int k)const{const Air& g=box(b);const uint64_t* at=(const uint64_t*)(data+FIRES)+(b?NEAR.pictures():0)+(b==SMOKE?FAR.pictures():0);return{data+at[std::clamp(k,0,g.pictures()-1)],g};}
    // Heat and soot there. y counts from the water. Between two pictures it goes on its way from the one and to the other.
    P gas(int b,float x,float y,float z,float t)const{
        const Air& g=box(b);const bool aloft=b==SMOKE;const float f=clamp((t-g.from)*g.kept,0.f,g.pictures()-1.001f);const int n=int(f+.004f);const float past=max(0.f,f-n);P v;
        // At the end of the last box the smoke comes apart; the flames give theirs to it before they get to the end of theirs.
        const float fade=aloft?ss(0,45,x-g.left)*ss(0,6,min(z-g.front,g.front+g.z*g.size-z))*ss(g.tall()-1,g.tall()-14,y):1;if(fade<=0)return{};
        const float gx=(aloft?.9f:.8f)*wind(y)/g.kept,gy=(aloft?1.2f+4.8f*expf(-y/22):6)*ss(0,3,y)/g.kept;
        for(int s=0;s<(past>.004f?2:1);s++){
            const float by=s?past-1:past,i=(x-by*gx-g.left)/g.size-.5f,j=max(0.f,(y-by*gy)/g.size-.5f),k=(z-g.front)/g.size-.5f;if(!(i>=0&&k>=0&&i<g.x-1&&k<g.z-1&&j<g.y-1))continue;
            picture(b,n+s).add(i,j,k,s?past:past>.004f?1-past:1,v);}
        return{v.x*(HOT/255)*fade,2.5f*sq(v.y/255)*fade};
    }
    P fire(float x,float y,float z,float t)const{
        const float far=ss(NEAR.to-1.6f,NEAR.to-.2f,t);if(far<=0)return gas(CLOSE,x,y,z,t);const P v=gas(WHOLE,x,y,z,t);return far<1?mix(gas(CLOSE,x,y,z,t),v,far):v;}
    P gas(float x,float y,float z,float t)const{
        const float w=within(x,y,z);if(w<=0)return gas(SMOKE,x,y,z,t);const P v=fire(x,y,z,t);return w<1?mix(gas(SMOKE,x,y,z,t),v,w):v;}

    // ---- once for all ----------------------------------------------------
    static constexpr uint32_t MADE=0x46553135;                         // change it with anything above
    static constexpr size_t FIRES=(4+size_t(FILMS)*L*3+7)/8*8,HEAD=FIRES+size_t(NEAR.pictures()+FAR.pictures()+ALOFT.pictures())*8;      // the film, then where each picture is
    const uint8_t* data=nullptr;
    bool open(const std::string& path){
        const int f=::open(path.c_str(),O_RDONLY);if(f<0)return false;
        uint32_t made=0;const off_t size=lseek(f,0,SEEK_END);if(size>off_t(HEAD)&&pread(f,&made,4,0)==4&&made==MADE){void* p=mmap(nullptr,size,PROT_READ,MAP_SHARED,f,0);if(p!=MAP_FAILED)data=(const uint8_t*)p;}
        close(f);return data;}
    explicit Fuel(const std::string& cache){
        const std::string path=cache+"/fuel.bin",part=path+"."+std::to_string(getpid());if(open(path))return;
        const int lock=::open((path+".lock").c_str(),O_CREAT|O_RDWR,0644);if(lock>=0)flock(lock,LOCK_EX);      // several may start at once: one works it out
        struct Done {int f;~Done(){if(f>=0)::close(f);}} done{lock};if(open(path))return;
        fprintf(stderr,"The fuel on the water, once: %s\n",path.c_str());
        static vector<uint8_t> all;all.reserve(size_t(1)<<30);all.resize(HEAD);data=all.data();const uint32_t made=MADE;memcpy(all.data(),&made,4);
        spill(all.data()+4);burn(NEAR,FIRES,all);burn(FAR,FIRES+NEAR.pictures()*8,all);burn(ALOFT,FIRES+(NEAR.pictures()+FAR.pictures())*8,all);data=all.data();
        {std::ofstream f(part,std::ios::binary);f.write((const char*)all.data(),all.size());if(!f)return;}
        std::error_code failed;std::filesystem::rename(part,path,failed);
    }
};
inline const Fuel& fuel(const std::string& cache){static const Fuel f(cache);return f;}
