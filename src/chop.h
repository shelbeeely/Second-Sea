#pragma once
#include <array>
#include <complex>
#include <map>
#include <memory>
#include <mutex>
#include "core.h"
// The wind sea: the short, steep waves that a storm raises on the back of the swell, and the foam they leave. The baked sea
// has a third of the steepness of a real one (REF-29), and nothing in it comes to a crest. This is a sum of waves as Tessendorf
// has it, worked out for each moment from nothing but the time, so it is the same for every camera and needs no bake.
struct Chop {
    static constexpr int N=512;
    // How steep: the square of the slope in every e-fold of wave length, of the order that Phillips and later Cox and Munk
    // found in a gale. `SHARP` is how far the water is pushed together
    // under the crests, 1 in a sea that does not break. All of them together make a slope of about 0.2; the swell and the smallest ripples do the rest.
    static constexpr float STEEP=.0088f,SHARP=1.2f;
    static constexpr P WIND{-.814f,.581f};                             // where it blows to, as the flames and the rain have it
    // Two tiles that repeat, one for waves from 10 m to 40 cm and one from there to 3 cm.
    struct Tile {float side,longest,shortest,steep;uint32_t seed;};      // the smallest are roughened by rain and gusts besides
    static constexpr Tile TILES[2]={{51.2f,10,.4f,1,911},{6.4f,.4f,.03f,1.9f,3301}};
    struct Cell {float x,z,h,s;};                                      // slope, height in metres, slope squared
    struct Sheet {vector<Cell> cell;vector<float> foam;};
    using Wave=std::complex<float>;

    static int id(int x,int y,int n){return (y&(n-1))*n+(x&(n-1));}
    template<class T> static T tap(const vector<T>& a,int n,float x,float y){
        const int i=int(floorf(x)),j=int(floorf(y));x-=i;y-=j;
        return (a[id(i,j,n)]*(1-x)+a[id(i+1,j,n)]*x)*(1-y)+(a[id(i,j+1,n)]*(1-x)+a[id(i+1,j+1,n)]*x)*y;
    }
    static void line(Wave* a,int n,const Wave* turn){
        for(int i=1,j=0;i<n;i++){int b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j)std::swap(a[i],a[j]);}
        for(int m=2;m<=n;m<<=1)for(int i=0;i<n;i+=m)for(int k=0;k<m/2;k++){
            const Wave w=turn[k*(n/m)],u=a[i+k],q=a[i+k+m/2];const Wave v(q.real()*w.real()-q.imag()*w.imag(),q.real()*w.imag()+q.imag()*w.real());
            a[i+k]=u+v;a[i+k+m/2]=u-v;}
    }
    static void transform(vector<Wave>& a,int n){
        vector<Wave> turn(n/2);for(int k=0;k<n/2;k++)turn[k]=std::polar(1.f,TAU*k/n);
        for(int pass=0;pass<2;pass++){
            #pragma omp parallel for
            for(int j=0;j<n;j++)line(&a[size_t(j)*n],n,turn.data());
            for(int j=0;j<n;j++)for(int i=0;i<j;i++)std::swap(a[size_t(j)*n+i],a[size_t(i)*n+j]);
        }
    }
    // What is drawn by lot, once: how high each wave is, where it is at first, and its pace in deep water, the smallest by surface tension.
    struct Lot {
        vector<Wave> high;vector<float> pace;vector<P> way;
        Lot(const Tile& t,P wind){
            high.resize(N*N);pace.resize(N*N);way.resize(N*N);const float dk=TAU/t.side;
            for(int j=0;j<N;j++)for(int i=0;i<N;i++){
                const P k={(i<N/2?i:i-N)*dk,(j<N/2?j:j-N)*dk};const float l=len(k);if(l<=0||i==N/2||j==N/2)continue;
                const float along=(k.x*wind.x+k.y*wind.y)/l,size=TAU/l;
                const float spread=(.05f+.95f*(along>0?along*along:0))/(TAU*.05f+.95f*PI/2);              // all round makes one
                const float band=ss(t.longest*1.25f,t.longest*.8f,size)*ss(t.shortest*.8f,t.shortest*1.25f,size);
                const float power=STEEP*t.steep*band*spread/(l*l*l*l)*dk*dk;
                const uint32_t q=hash32(t.seed+uint32_t(j)*N+i);
                const float r=sqrtf(-2*logf(max(1e-6f,rnd(q))))*sqrtf(power);
                high[j*N+i]=std::polar(r,TAU*rnd(q+1));pace[j*N+i]=sqrtf(9.81f*l+7.3e-5f*l*l*l);way[j*N+i]={k.x/l,k.y/l};
            }
        }
    };
    // The heights at one moment and how far the water has moved aside, which is what makes the crests sharp and the troughs wide.
    // `n` smaller than N leaves out the shortest waves.
    static void moment(const Lot& lot,float t,int n,vector<P>& aside,vector<float>* height){
        vector<Wave> d(n*n),h(height?n*n:0);
        auto at=[&](int i,int j){return size_t((j<n/2?j:j+N-n)&(N-1))*N+((i<n/2?i:i+N-n)&(N-1));};
        #pragma omp parallel for
        for(int j=0;j<n;j++)for(int i=0;i<n;i++){
            if(i==n/2||j==n/2)continue;
            const size_t a=at(i,j),b=at((n-i)&(n-1),(n-j)&(n-1));
            const Wave p=lot.high[a]*std::polar(1.f,-lot.pace[a]*t),q=std::conj(lot.high[b]*std::polar(1.f,-lot.pace[b]*t));
            const Wave I(0,1);
            // Two real sheets go through as one complex one.
            const Wave x=.5f*(I*lot.way[a].x*p-I*lot.way[b].x*q),z=.5f*(I*lot.way[a].y*p-I*lot.way[b].y*q);
            d[j*n+i]=x+I*z;if(height)h[j*n+i]=.5f*(p+q);
        }
        transform(d,n);aside.resize(n*n);for(int i=0;i<n*n;i++)aside[i]={d[i].real(),d[i].imag()};
        if(height){transform(h,n);height->resize(n*n);for(int i=0;i<n*n;i++)(*height)[i]=h[i].real();}
    }
    // Where the water is pushed together until it folds over itself, the wave breaks.
    static constexpr int COARSE=256;static constexpr float EVERY=.25f;static constexpr int BACK=9;
    static vector<float> breaks(const Lot& lot,float side,int beat){
        vector<P> d;moment(lot,beat*EVERY,COARSE,d,nullptr);vector<float> f(COARSE*COARSE);const float e=COARSE/(2*side);
        #pragma omp parallel for
        for(int j=0;j<COARSE;j++)for(int i=0;i<COARSE;i++){
            auto g=[&](int x,int y){return d[id(x,y,COARSE)];};
            const P x=(g(i+1,j)-g(i-1,j))*(e*SHARP),y=(g(i,j+1)-g(i,j-1))*(e*SHARP);
            f[j*COARSE+i]=ss(.74f,.40f,(1+x.x)*(1+y.y)-x.y*y.x);
        }
        return f;
    }
    std::array<Sheet,2> sheet;
    // Every layer of a frame wants the same moment: it is worked out once.
    static std::shared_ptr<const Chop> at(float t,const std::array<P,2>& wind){
        static std::mutex door;static std::shared_ptr<const Chop> last;static float when=0;
        const std::lock_guard<std::mutex> hold(door);
        if(!last||when!=t){last=std::make_shared<const Chop>(t,wind);when=t;}
        return last;
    }
    // `wind[k]` is the wind as tile k lies.
    Chop(float t,const std::array<P,2>& wind){
        static const std::array<Lot,2> lots{Lot(TILES[0],wind[0]),Lot(TILES[1],wind[1])};
        // The foam stays where it was made and thins out. What broke at each quarter of a second is kept: the next pictures want it too.
        static std::mutex door;static std::map<int,vector<float>> kept;
        vector<float> foam(COARSE*COARSE);const int now=int(floorf(t/EVERY))+1;
        {
            const std::lock_guard<std::mutex> hold(door);
            while(!kept.empty()&&kept.begin()->first<now-BACK)kept.erase(kept.begin());
            for(int b=now-BACK;b<=now;b++){
                auto& f=kept[b];if(f.empty())f=breaks(lots[0],TILES[0].side,b);
                const float age=t-b*EVERY,much=age<0?1+age/EVERY:expf(-age/1.1f)*ss(BACK*EVERY,(BACK-3)*EVERY,age);
                for(size_t i=0;i<f.size();i++)foam[i]=max(foam[i],f[i]*much);
            }
            while(kept.size()>64)kept.erase(std::prev(kept.end()));
        }
        for(int k=0;k<2;k++){
            const Tile& tile=TILES[k];Sheet& s=sheet[k];vector<P> aside;vector<float> h,flat(N*N);moment(lots[k],t,N,aside,&h);
            const float m=N/tile.side;s.cell.resize(N*N);if(!k)s.foam.resize(N*N);
            // The water that stands over a place now came from somewhere else. Four steps find it.
            #pragma omp parallel for
            for(int j=0;j<N;j++)for(int i=0;i<N;i++){
                P q{float(i),float(j)};for(int n=0;n<4;n++){const P d=tap(aside,N,q.x,q.y);q={i-SHARP*m*d.x,j-SHARP*m*d.y};}
                flat[j*N+i]=tap(h,N,q.x,q.y);
                if(!k)s.foam[j*N+i]=tap(foam,COARSE,q.x*COARSE/N,q.y*COARSE/N);
            }
            #pragma omp parallel for
            for(int j=0;j<N;j++)for(int i=0;i<N;i++){
                const float x=clamp((flat[id(i+1,j,N)]-flat[id(i-1,j,N)])*.5f*m,-1.1f,1.1f),z=clamp((flat[id(i,j+1,N)]-flat[id(i,j-1,N)])*.5f*m,-1.1f,1.1f);
                s.cell[j*N+i]={x,z,flat[j*N+i],x*x+z*z};
            }
        }
    }
};
