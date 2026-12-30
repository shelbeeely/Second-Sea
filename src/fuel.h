#pragma once
#include "core.h"
#include <filesystem>
#include <fstream>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <unistd.h>
// What burns on the water is the fuel of DF-0301 (owner, 2026-12-30: "it's a liquid burning on the surface, mixed into
// the water"). First the liquid: a film some millimetres thick, seen from above. It wells up out of the wreck, runs apart
// under its own weight, goes with the wind, the swell and the eddies, and is beaten into the water where a crest breaks. What
// is under rises again. Then the fire, in three dimensions: vapour comes off the film where it burns, and burns in the air
// as fast as it is hot, which lifts it. Where the film is thinner than a millimetre the sea puts it out.
// In metres and seconds; x to the right and z away from him, as he sees it from the water. The time is that of the shot he
// comes up in. Worked out once and kept with the other caches, so every camera and every process has the same.
// A box of air over it, in cells.
struct Air {int x,z,y;float size,from,to;int steps,kept;              // steps and pictures a second
    constexpr int n()const{return x*z*y;}constexpr int pictures()const{return int((to-from)*kept)+1;}
    constexpr size_t bytes()const{return size_t(pictures())*n()*2;}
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
            b=clamp(b-5*breaks[n]*dt);a.lit[n]=b;h=max(0.f,h-.067f*b*dt);                             // four millimetres a minute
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
    // Small cells while he is in the midst of it, large ones for the two minutes after, when it is seen from far off.
    static constexpr Air NEAR{112,75,38,.6f,0,8,24,12},FAR{56,38,19,1.2f,6,ENDS,12,6};
    static float wind(float y){return -1.3f-5.6f*powf(clamp(y/10,.02f,2.f),.35f);}
    void burn(const Air& g,uint8_t* out)const{                          // heat and soot, picture by picture, from the water up
        const int GX=g.x,GZ=g.z,GY=g.y,G=g.n(),W=GX,U=GX*GZ;const float SIZE=g.size,dt=1.f/g.steps;
        auto id=[&](int i,int j,int k){return (j*GZ+k)*GX+i;};
        struct Gas {vector<float> x,y,z,heat,soot,gas;explicit Gas(int n):x(n),y(n),z(n),heat(n),soot(n),gas(n){}};
        Gas a(G),b(G);vector<float> press(G),div(G),curl(G),cx(G),cy(G),cz(G),swells(G);
        #pragma omp parallel for
        for(int j=0;j<GY;j++)for(int n=j*U;n<(j+1)*U;n++)a.x[n]=.5f*wind((j+.5f)*SIZE);
        const int every=g.steps/g.kept,last=(g.pictures()-1)*every;
        for(int f=-5*g.steps;f<=last;f++){
            const float t=g.from+f*dt;
            // Vapour off the film, in puffs. It is alight already.
            #pragma omp parallel for
            for(int k=0;k<GZ;k++)for(int i=0;i<GX;i++){
                float lit=0;for(int e=0;e<2;e++)for(int h=0;h<2;h++)lit+=.25f*at((i+.25f+.5f*e-.5f*GX)*SIZE,(k+.25f+.5f*h)*SIZE,t).lit;
                if(lit<.02f)continue;
                const float x=i*SIZE/.6f,z=k*SIZE/.6f,puff=clamp(.80f+.75f*field.n(.31f*x+.7f*t,.31f*z-2.1f*t)+.35f*field.n(.9f*x,.9f*z+5*t),.1f,1.8f);
                for(int j=0;j<2;j++){const int n=id(i,j,k);a.gas[n]=max(a.gas[n],1.25f*lit*puff);a.heat[n]=max(a.heat[n],.55f*lit);a.y[n]=max(a.y[n],2.2f*lit*puff);}
            }
            // It burns, swells, cools by its own light, and leaves soot.
            #pragma omp parallel for
            for(int n=0;n<G;n++){
                const float burns=min(a.gas[n],a.gas[n]*(1.1f+3.2f*clamp(a.heat[n]))*dt);a.gas[n]-=burns;
                float h=a.heat[n]+1.15f*burns;h-=dt*(.42f*h+1.15f*h*h*h*h);a.heat[n]=max(0.f,h);a.soot[n]=min(2.f,(a.soot[n]+.42f*burns)*(1-.10f*dt));
                swells[n]=.55f*burns/dt;a.y[n]+=dt*(17*a.heat[n]+.5f*a.soot[n]);
            }
            // Keep the small eddies that the grid would swallow.
            #pragma omp parallel for
            for(int j=1;j<GY-1;j++)for(int k=1;k<GZ-1;k++)for(int i=1;i<GX-1;i++){const int n=id(i,j,k);
                cx[n]=.5f*(a.z[n+U]-a.z[n-U]-a.y[n+W]+a.y[n-W]);cy[n]=.5f*(a.x[n+W]-a.x[n-W]-a.z[n+1]+a.z[n-1]);cz[n]=.5f*(a.y[n+1]-a.y[n-1]-a.x[n+U]+a.x[n-U]);curl[n]=sqrtf(cx[n]*cx[n]+cy[n]*cy[n]+cz[n]*cz[n]);}
            #pragma omp parallel for
            for(int j=2;j<GY-2;j++)for(int k=2;k<GZ-2;k++)for(int i=2;i<GX-2;i++){const int n=id(i,j,k);
                V e{curl[n+1]-curl[n-1],curl[n+U]-curl[n-U],curl[n+W]-curl[n-W]};e=e*(1/(sqrtf(dot(e,e))+1e-4f));const V c=cross(e,V{cx[n],cy[n],cz[n]})*(dt*10*SIZE*min(1.f,2*a.heat[n]+.6f*a.soot[n]+.12f));a.x[n]+=c.x;a.y[n]+=c.y;a.z[n]+=c.z;}
            // No air is made or lost but by the heat.
            #pragma omp parallel for
            for(int j=0;j<GY;j++)for(int k=0;k<GZ;k++)for(int i=0;i<GX;i++){const int n=id(i,j,k);
                const auto v=[&](const vector<float>& q,int e,int u,int h){return q[id(std::clamp(e,0,GX-1),std::clamp(u,0,GY-1),std::clamp(h,0,GZ-1))];};
                div[n]=.5f*(v(a.x,i+1,j,k)-v(a.x,i-1,j,k)+v(a.y,i,j+1,k)-(j?a.y[n-U]:-a.y[n])+v(a.z,i,j,k+1)-v(a.z,i,j,k-1))-swells[n]*SIZE;}
            for(int pass=0;pass<(SIZE<1?36:24);pass++)for(int odd=0;odd<2;odd++){
                #pragma omp parallel for
                for(int j=0;j<GY;j++)for(int k=0;k<GZ;k++)for(int i=(j+k+odd)&1;i<GX;i+=2){const int n=id(i,j,k);      // the sides are open, the sea is not
                    const float s=(i?press[n-1]:0)+(i<GX-1?press[n+1]:0)+(k?press[n-W]:0)+(k<GZ-1?press[n+W]:0)+(j?press[n-U]:press[n])+(j<GY-1?press[n+U]:0);
                    press[n]+=1.55f*((s-div[n])/6-press[n]);}
            }
            #pragma omp parallel for
            for(int j=0;j<GY;j++)for(int k=0;k<GZ;k++)for(int i=0;i<GX;i++){const int n=id(i,j,k);
                a.x[n]-=.5f*((i<GX-1?press[n+1]:0)-(i?press[n-1]:0));a.z[n]-=.5f*((k<GZ-1?press[n+W]:0)-(k?press[n-W]:0));a.y[n]-=.5f*((j<GY-1?press[n+U]:0)-(j?press[n-U]:press[n]));
                const float blows=wind((j+.5f)*SIZE);const int rim=min({i,GX-1-i,k,GZ-1-k});if(rim<5){const float s=(5-rim)*.10f;a.x[n]=mix(a.x[n],blows,s);a.z[n]*=1-s;}
                a.x[n]=mix(a.x[n],blows*(1+.35f*field.n(.15f*SIZE*k+.8f*t,.2f*SIZE*j)),.24f*dt);}
            // Everything goes with the air.
            #pragma omp parallel for
            for(int j=0;j<GY;j++)for(int k=0;k<GZ;k++)for(int i=0;i<GX;i++){const int n=id(i,j,k);const float c=dt/SIZE;
                auto taps=[&](V p,auto&& use){const float x=clamp(p.x,0,GX-1.f),y=clamp(p.y,0,GY-1.f),z=clamp(p.z,0,GZ-1.f);const int e=min(int(x),GX-2),u=min(int(y),GY-2),h=min(int(z),GZ-2);const float p1=x-e,q=y-u,r=z-h;const int m=id(e,u,h);
                    const int o[8]={0,1,W,W+1,U,U+1,U+W,U+W+1};const float w[8]={(1-p1)*(1-q)*(1-r),p1*(1-q)*(1-r),(1-p1)*(1-q)*r,p1*(1-q)*r,(1-p1)*q*(1-r),p1*q*(1-r),(1-p1)*q*r,p1*q*r};for(int s=0;s<8;s++)use(m+o[s],w[s]);};
                const V here{float(i),float(j),float(k)};V mid;taps(here-V{a.x[n],a.y[n],a.z[n]}*(.5f*c),[&](int m,float w){mid+=V{a.x[m],a.y[m],a.z[m]}*w;});
                float v[6]{};taps(here-mid*c,[&](int m,float w){v[0]+=w*a.x[m];v[1]+=w*a.y[m];v[2]+=w*a.z[m];v[3]+=w*a.heat[m];v[4]+=w*a.soot[m];v[5]+=w*a.gas[m];});
                b.x[n]=v[0];b.y[n]=v[1];b.z[n]=v[2];b.heat[n]=v[3];b.soot[n]=v[4];b.gas[n]=v[5];}
            std::swap(a,b);
            if(f>=0&&f%every==0){uint8_t* o=out+size_t(f/every)*G*2;
                #pragma omp parallel for
                for(int n=0;n<G;n++){o[2*n]=uint8_t(255*clamp(a.heat[n]/1.2f)+.5f);o[2*n+1]=uint8_t(255*clamp(a.soot[n]/1.2f)+.5f);}}
        }
    }
    const uint8_t* fire(bool far)const{return data+4+size_t(FILMS)*L*3+(far?NEAR.bytes():0);}
    // Heat and soot there. y counts from the water.
    P gas(bool far,float x,float y,float z,float t)const{
        const Air& g=far?FAR:NEAR;const float i=x/g.size+.5f*g.x-.5f,j=max(0.f,y/g.size-.5f),k=z/g.size-.5f,f=clamp((t-g.from)*g.kept,0.f,g.pictures()-1.001f);if(!(i>=0&&k>=0&&i<g.x-1&&k<g.z-1&&j<g.y-1))return{};
        const int e=int(i),u=int(j),h=int(k),w=int(f),W=2*g.x,U=W*g.z;const float p=i-e,q=j-u,r=k-h;P v;
        for(int s=0;s<2;s++){const uint8_t* a=fire(far)+size_t(w+s)*g.n()*2+size_t(u)*U+h*W+2*e;const float part=(s?f-w:1-f+w)*(1.2f/255);
            for(int c=0;c<2;c++){const float low=mix(mix(float(a[c]),float(a[2+c]),p),mix(float(a[W+c]),float(a[W+2+c]),p),r),top=mix(mix(float(a[U+c]),float(a[U+2+c]),p),mix(float(a[U+W+c]),float(a[U+W+2+c]),p),r);
                (c?v.y:v.x)+=part*mix(low,top,q);}}
        const float fade=ss(0,2.4f,min({x+.5f*g.x*g.size,.5f*g.x*g.size-x,z,g.z*g.size-z}))*ss(g.tall()-.6f,g.tall()-5,y);return{v.x*fade,v.y*fade};
    }
    P gas(float x,float y,float z,float t)const{
        const float far=ss(NEAR.to-1.6f,NEAR.to-.2f,t);if(far<=0)return gas(false,x,y,z,t);const P v=gas(true,x,y,z,t);return far<1?mix(gas(false,x,y,z,t),v,far):v;}

    // ---- once for all ----------------------------------------------------
    static constexpr uint32_t MADE=0x46553039;                         // change it with anything above
    static constexpr size_t SIZE_=4+size_t(FILMS)*L*3+NEAR.bytes()+FAR.bytes();
    const uint8_t* data=nullptr;
    bool open(const std::string& path){
        const int f=::open(path.c_str(),O_RDONLY);if(f<0)return false;
        uint32_t made=0;if(lseek(f,0,SEEK_END)==off_t(SIZE_)&&pread(f,&made,4,0)==4&&made==MADE){void* p=mmap(nullptr,SIZE_,PROT_READ,MAP_SHARED,f,0);if(p!=MAP_FAILED)data=(const uint8_t*)p;}
        close(f);return data;}
    explicit Fuel(const std::string& cache){
        const std::string path=cache+"/fuel.bin",part=path+"."+std::to_string(getpid());if(open(path))return;
        const int lock=::open((path+".lock").c_str(),O_CREAT|O_RDWR,0644);if(lock>=0)flock(lock,LOCK_EX);      // several may start at once: one works it out
        struct Done {int f;~Done(){if(f>=0)::close(f);}} done{lock};if(open(path))return;
        fprintf(stderr,"The fuel on the water, once: %s\n",path.c_str());
        static vector<uint8_t> all;all.resize(SIZE_);data=all.data();const uint32_t made=MADE;memcpy(all.data(),&made,4);
        spill(all.data()+4);burn(NEAR,all.data()+(fire(false)-data));burn(FAR,all.data()+(fire(true)-data));
        {std::ofstream f(part,std::ios::binary);f.write((const char*)all.data(),all.size());if(!f)return;}
        std::error_code failed;std::filesystem::rename(part,path,failed);
    }
};
inline const Fuel& fuel(const std::string& cache){static const Fuel f(cache);return f;}
