#include "sky.h"
#include "lighthouse.h"
#include "sea.h"
#include "abyss.h"
#include "cetacean.h"
#include "weather.h"
#include "title.h"
#include "bottle.h"
#include "optics.h"
#include "options.h"
#include "storm.h"
#include <omp.h>
#include <unistd.h>
#include <chrono>

// One function per shot layer, in depth order. Nothing is cached between
// frames, so any frame can be rendered alone. Rain and print come after the shutter.
void Plate::draw(){
    switch(c.shot){
    case 0:birds();scene();shaft(true);glare();break;
    case 1:sky();lighthouse();glare();break;
    case 2:abyss();whale(c.whales[0]);snow(900,1);break;
    case 4:abyss();whale(c.whales[0]);focus({835+70*c.u,470-26*c.u},300,1150,11);snow(700,1);break;
    case 6:split();break;
    case 7:bottle();break;
    }
}
// One picture: the mean of the light at so many moments while the shutter is open. The
// moment the picture stands for comes last. It is the one that brings the rain and is printed.
static void expose(unsigned char* buf,int n,int w,const char* cache,const Options& ask){
    vector<V> sum;const int many=ask.shutter;
    for(int k=many-1;k>=0;k--){
        Plate plate(Moment::of(n,ask.rate,k/float(many)),w,cache);
        plate.many=many;plate.turn=k;if(many>1)plate.lasts=.5f/(ask.rate*many);
        plate.draw();
        if(many>1){sum.resize(plate.img.size());for(size_t i=0;i<sum.size();i++)sum[i]+=plate.img[i]/many;}
        if(k)continue;
        if(many>1){plate.img.swap(sum);vector<V>().swap(sum);}
        plate.rain(many>1?FPS/float(ask.rate):1);plate.print(buf);
    }
}
int main(int argc,char** argv){
#ifdef __AVX2__
    if(!__builtin_cpu_supports("avx2")){fprintf(stderr,"This renderer was built for AVX2. Rebuild it here with make -B ARCH=\n");return 4;}
#endif
    if(argc==3&&!strcmp(argv[1],"--clouds")){cloud.bake(argv[2]);return 0;}
    bool all=argc==2&&!strcmp(argv[1],"--timeline");
    if(all||(argc==3&&!strcmp(argv[1],"--inspect"))){
        int start=all?0:atoi(argv[2]);
        if(start<0||start>=FRAMES)return 2;
        for(int f=start;f<(all?FRAMES:start+1);++f){
            Cut c(onClock(f));
            printf("{\"frame\":%d,\"seconds\":%.6f,\"shot\":\"%s\",\"local\":%.6f,"
                   "\"horizon\":%.3f,\"lamp_xy\":[%.3f,%.3f],\"power\":%.4f,\"rain\":%.4f,"
                   "\"tower_scale\":%.4f,\"rotation\":%.5f,\"call\":%.5f,\"reply\":%.5f,\"moon_xy\":[%.3f,%.3f],\"moon_radius\":%.3f,\"mist_clearance\":%.4f,\"fade\":%.4f,\"storm\":%.4f,\"whales\":[",f,f/float(FPS),Cut::names[c.shot],c.local,c.horizon,c.lamp.x,c.lamp.y,c.power,c.rain,c.size,c.turn,c.flash,c.answer,c.moon.x,c.moon.y,c.radius,c.clear,c.fade(),stormlight(c.t));
            for(size_t i=0;i<c.whales.size();i++){
                Whale a=c.whales[i];
                printf("%s{\"nose\":[%.3f,%.3f],\"length\":%.3f,\"pitch\":%.5f,\"phase\":%.5f}",i?",":"",a.nose.x,a.nose.y,a.length,a.pitch,a.phase);
            }
            printf("]}\n");
        }
        return 0;
    }
    vector<std::string> wanted(argv+min(argc,3),argv+argc);Options ask;
    if(!ask.take(wanted)||wanted.empty()){
        fprintf(stderr,"Usage: renderer CACHE WIDTH [--shape pixel] [--rate 24|60|120] [--shutter N] [--grade tv|pixel|archive] [--light FILE] FRAME [FRAME ...]\n");
        return 2;
    }
    if(ask.pixel){fprintf(stderr,"--shape is not built yet\n");return 2;}
    if(!ask.grade.empty()||!ask.light.empty()){fprintf(stderr,"--grade is not built yet\n");return 2;}
    int w=atoi(argv[2]),h=w*HEIGHT/WIDTH,frames=int(wanted.size());
    if(w<160||w>7680||w%80)return 2;
    // Build what the shots need before the workers start, on every core.
    vector<int> order(frames);bool coast=false,city=false,title=false,last=false;
    for(int i=0;i<frames;i++){
        const int f=atoi(wanted[i].c_str());
        if(f<0||f>=FRAMES*ask.rate/FPS)return 2;
        Cut c(Moment::of(order[i]=f,ask.rate));coast|=c.size>0||c.shot==7;city|=c.shot==6||(c.shot==7&&c.pull.traced<1);last|=c.shot==7;title|=c.shot==7||(c.shot==6&&c.late>=Hoist::FROM);
    }
    if(coast)world();
    if(city)town();
    if(last)kept();
    if(city||last)sights();
    if(title)sign();
    cloud.data=readData<V>(std::string(argv[1])+"/sky.bin",Cloud::W*Cloud::H);
    auto t0=std::chrono::steady_clock::now();
    // One frame to a core. Each worker takes the next frame as soon as it is
    // free, and frames leave in the order they were asked for.
    // A worker needs up to 95 bytes a pixel, or 125 while the last shot still has
    // the sea of the one before it to draw. A shutter keeps the sum of its moments, 12
    // more. Leave a third of the memory alone.
    const double room=double(sysconf(_SC_PHYS_PAGES))*sysconf(_SC_PAGESIZE)*.66/((last?125.:95.)+(ask.shutter>1?12:0))/(double(w)*h);
    int jobs=max(1,min({frames,omp_get_max_threads(),int(min(room,1e6))})),done=0;bool failed=false;
    #pragma omp parallel for num_threads(jobs) schedule(dynamic,1) ordered
    for(int i=0;i<frames;i++){
        vector<unsigned char> buf(size_t(w)*h*3);
        if(!failed)expose(buf.data(),order[i],w,argv[1],ask);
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
