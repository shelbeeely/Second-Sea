#include "sky.h"
#include "lighthouse.h"
#include "sea.h"
#include "abyss.h"
#include "cetacean.h"
#include "weather.h"
#include "title.h"
#include "bottle.h"
#include "optics.h"
#include <omp.h>
#include <unistd.h>
#include <chrono>

// One function per shot layer, in depth order. Nothing is cached between
// frames, so any frame can be rendered alone.
void Plate::draw(unsigned char* buf){
    auto open=[&]{sky();mirror();shaft(false);water();lighthouse();};
    switch(c.shot){
    case 0:birds();open();shaft(true);glare();rain();break;
    case 1:sky();lighthouse();glare();rain();break;
    case 2:abyss();whale(c.whales[0]);snow(900,1);break;
    case 3:open();birds();spray(false);whale(c.whales[0]);runoff();spray(true);shaft(true);glare();rain();break;
    case 4:abyss();whale(c.whales[0]);focus({835+70*c.u,470-26*c.u},300,1150,11);snow(700,1);break;
    case 5:
        skyline();
        shoal({1500-240*c.u,600-60*c.u},120,130,77,V{.05f,.22f,.19f},-1);
        for(const Whale& a:c.whales)whale(a);
        curtain();
        shoal({420+260*c.u,250},70,80,78,V{.05f,.24f,.22f},1);
        snow(1000,.9f);break;
    case 6:
        open();birds();shaft(true);glare();
        skyline();drowned();
        shoal({1500-60*c.local,c.line+330},74,90,81,V{.03f,.20f,.13f},-1);
        hoist();
        for(const Whale& a:c.whales)whale(a);
        curtain();snow(800,.75f);meniscus();break;
    case 7:bottle();break;
    }
    flood();
    print(buf);
}
int main(int argc,char** argv){
#ifdef __AVX2__
    if(!__builtin_cpu_supports("avx2")){fprintf(stderr,"This renderer was built for AVX2. Rebuild it here with make -B ARCH=\n");return 4;}
#endif
    if(argc==3&&!strcmp(argv[1],"--clouds")){cloud.bake(argv[2]);return 0;}
    bool all=argc==2&&!strcmp(argv[1],"--timeline");
    if(all||(argc==3&&!strcmp(argv[1],"--inspect"))){
        int start=all?0:atoi(argv[2]);
        if(start<0||start>=COUNT)return 2;
        for(int f=start;f<(all?COUNT:start+1);++f){
            Cut c(f);
            printf("{\"frame\":%d,\"seconds\":%.6f,\"shot\":\"%s\",\"local\":%.6f,"
                   "\"horizon\":%.3f,\"lamp_xy\":[%.3f,%.3f],\"power\":%.4f,\"rain\":%.4f,"
                   "\"tower_scale\":%.4f,\"rotation\":%.5f,\"call\":%.5f,\"reply\":%.5f,\"moon_xy\":[%.3f,%.3f],\"moon_radius\":%.3f,\"mist_clearance\":%.4f,\"fade\":%.4f,\"whales\":[",f,c.t,Cut::names[c.shot],c.local,c.horizon,c.lamp.x,c.lamp.y,c.power,c.rain,c.size,c.turn,c.flash,c.answer,c.moon.x,c.moon.y,c.radius,c.clear,c.fade());
            for(size_t i=0;i<c.whales.size();i++){
                Whale a=c.whales[i];
                printf("%s{\"nose\":[%.3f,%.3f],\"length\":%.3f,\"pitch\":%.5f,\"phase\":%.5f}",i?",":"",a.nose.x,a.nose.y,a.length,a.pitch,a.phase);
            }
            printf("]}\n");
        }
        return 0;
    }
    if(argc<4){fprintf(stderr,"Usage: renderer CACHE WIDTH FRAME [FRAME ...]\n");return 2;}
    int w=atoi(argv[2]),h=w*HEIGHT/WIDTH,frames=argc-3;
    if(w<160||w>7680||w%80)return 2;
    // Build what the shots need before the workers start, on every core.
    vector<int> order(frames);bool coast=false,city=false,title=false;
    for(int i=0;i<frames;i++){
        int f=order[i]=atoi(argv[i+3]);
        if(f<0||f>=COUNT)return 2;
        Cut c(f);coast|=c.size>0||c.shot==7;city|=c.shot>=5;title|=c.shot==7||(c.shot==6&&c.t>=Hoist::FROM);
    }
    if(coast)world();
    if(city)town();
    if(title)sign();
    cloud.data=readData<V>(std::string(argv[1])+"/sky.bin",Cloud::W*Cloud::H);
    auto t0=std::chrono::steady_clock::now();
    // One frame to a core. Each worker takes the next frame as soon as it is
    // free, and frames leave in the order they were asked for.
    // A worker needs up to 95 bytes a pixel. Leave a third of the memory alone.
    const double room=double(sysconf(_SC_PHYS_PAGES))*sysconf(_SC_PAGESIZE)*.66/(95.*w*h);
    int jobs=max(1,min({frames,omp_get_max_threads(),int(min(room,1e6))})),done=0;bool failed=false;
    #pragma omp parallel for num_threads(jobs) schedule(dynamic,1) ordered
    for(int i=0;i<frames;i++){
        vector<unsigned char> buf(size_t(w)*h*3);
        if(!failed){Plate plate(order[i],w,argv[1]);plate.draw(buf.data());}
        #pragma omp ordered
        {
            if(!failed&&fwrite(buf.data(),1,buf.size(),stdout)!=buf.size())failed=true;
            double dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
            done++;
            fprintf(stderr,"%d/%d frames, %.2f s, %.2f fps\r",done,frames,dt,done/dt);
        }
    }
    if(failed)return 3;
    fprintf(stderr,"\n");
}
