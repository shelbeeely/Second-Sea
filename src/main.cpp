#include "rocks.h"
#include "type.h"
#include "weather.h"
#include "cetacean.h"
#include "beacon.h"
#include "architecture.h"
#include "sea.h"
#include "sky.h"
#include "optics.h"
#include <omp.h>
#include <chrono>

void Plate::draw(unsigned char* buf){
    sky();
    land();
    for(size_t i=0;i<c.whales.size();i++){
        runoff(c.whales[i],i);
        whale(c.whales[i],i);
    }
    shaft(false);
    crown();
    beacon();
    island();
    architecture();
    shaft(true);
    water();
    mist();
    if(c.shot!=2&&c.base()>c.horizon)island();
    stacks();
    buoy();
    spray();
    rain();
    glass();
    lettering();
    print(buf);
}
int main(int argc,char** argv){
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
    int jobs=min({frames,omp_get_max_threads(),max(1,15000000/(w*h))});
    cloud.data=readData<V>(std::string(argv[1])+"/sky.bin",Cloud::W*Cloud::H);
    auto t0=std::chrono::steady_clock::now();
    for(int off=0;off<frames;off+=jobs){
        int n=min(frames-off,jobs);
        vector<unsigned char> buf(size_t(n)*w*h*3);
        #pragma omp parallel for num_threads(jobs) schedule(static)
        for(int i=0;i<n;i++){
            int f=atoi(argv[off+i+3]);
            if(f<0||f>=COUNT)std::exit(2);
            Plate plate(f,w,argv[1]);
            plate.draw(buf.data()+size_t(i)*w*h*3);
        }
        if(fwrite(buf.data(),1,buf.size(),stdout)!=buf.size())return 3;
        double dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
        fprintf(stderr,"%d/%d frames, %.2f s, %.2f fps\r",off+n,frames,dt,(off+n)/dt);
    }
    fprintf(stderr,"\n");
}
