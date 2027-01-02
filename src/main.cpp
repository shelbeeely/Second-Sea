#include "pipeline.h"
int main(int argc,char** argv){
#ifdef __AVX2__
    if(!__builtin_cpu_supports("avx2")){fprintf(stderr,"This renderer was built for AVX2. Rebuild it here with make -B ARCH=\n");return 4;}
#endif
    if(argc==3&&!strcmp(argv[1],"--clouds")){cloud.bake(argv[2]);return 0;}
    if(argc==3&&!strcmp(argv[1],"--fuel")){fuel(argv[2]);return 0;}
    if(argc==3&&!strcmp(argv[1],"--shoal")){Fauna::shoal(argv[2]);return 0;}
    if(argc==3&&!strcmp(argv[1],"--aura")){aura(argv[2]);return 0;}
    if(argc==5&&!strcmp(argv[1],"--leader")){                  // film without a picture, WIDTH FIRST END. That before the first picture is black, but the sound of the first second is on it
        const int w=atoi(argv[2]),from=atoi(argv[3]),end=atoi(argv[4]);if(!Bolex::on()||!Strip::whole()||w<160||w>7680||w%8||from<-240||end<=from||end>Bolex::END)return 2;
        for(int f=from;f<end;f++){Gate gate(0,f,w);vector<unsigned char> buf(Gate::bytes(w));if(f==-48)gate.number('3');gate.finish(buf.data());if(fwrite(buf.data(),1,buf.size(),stdout)!=buf.size())return 3;}
        return 0;}
    bool all=argc==2&&!strcmp(argv[1],"--timeline");
    if(all||(argc==3&&!strcmp(argv[1],"--inspect"))){
        int start=all?0:atoi(argv[2]);
        if(start<0||start>=FRAMES)return 2;
        for(int f=start;f<(all?FRAMES:start+1);++f){
            Cut c(onClock(f));
            printf("{\"frame\":%d,\"seconds\":%.6f,\"shot\":\"%s\",\"local\":%.6f,"
                   "\"horizon\":%.3f,\"clouds_x\":%.3f,\"lamp_xy\":[%.3f,%.3f],\"power\":%.4f,\"rain\":%.4f,"
                   "\"tower_scale\":%.4f,\"rotation\":%.5f,\"call\":%.5f,\"reply\":%.5f,\"sun_xy\":[%.3f,%.3f],\"sun_radius\":%.3f,\"mist_clearance\":%.4f,\"fade\":%.4f,\"storm\":%.4f,\"whales\":[",f,f/float(FPS),c.name(),c.opens?c.beat-6:(c.frame-Cut::marks[c.shot])/float(FPS),c.horizon,c.skyX+c.local*5,c.lamp.x,c.lamp.y,c.power,c.rain,c.size,c.turn,c.flash,c.answer,c.sun.x,c.sun.y,c.radius,c.clear,c.fade(),stormlight(c.beat));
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
        fprintf(stderr,"Usage: renderer CACHE WIDTH [--crash-pov wide|jack|follow] [--shape pixel|desktop|phone] [--part X:Y:N] [--rate 24|60|120] [--shutter N] [--grade tv|pixel|archive] [--light FILE] FRAME [FRAME ...]\n");
        return 2;
    }
    if(ask.rate!=FPS){fprintf(stderr,"--rate is not built yet\n");return 2;}
    if(ask.shutter>1&&!Bolex::on()){fprintf(stderr,"--shutter is not built yet\n");return 2;}
    if(!ask.grade.empty()||!ask.light.empty()){fprintf(stderr,"--grade is not built yet\n");return 2;}
    int w=atoi(argv[2]),h=Canvas::tall(w,ask.shape),x0=int(w*ask.left+.5f)&~1,wide=ask.right<1?int(w*(ask.right-ask.left))&~1:w,frames=int(wanted.size());
    if(w<160||w>7680||w%8)return 2;
    if(Eye::on()&&(ask.pov!=Plate::JACK||ask.right<1)){fprintf(stderr,"SECOND_SEA_CAMERA=eye is how Jack sees: only his film has it, and no picture for phones yet\n");return 2;}
    const bool part=ask.part.near!=1;if(part&&(ask.right<1||Cine::on()||Eye::on()||Opening::sign())){fprintf(stderr,"--part is not built yet for phones, real lenses or the sign\n");return 2;}
    // Build what the shots need before the workers start, on every core.
    const bool bolex=Bolex::on();if(bolex&&(ask.shape>0||part)){fprintf(stderr,"SECOND_SEA_CAMERA=bolex has a picture of its own, 4:3\n");return 2;}
    vector<int> order(frames);bool coast=false,city=false,title=false;
    for(int i=0;i<frames;i++){
        const int f=atoi(wanted[i].c_str());
        if(f<0||f>=FRAMES)return 2;
        if(part&&ask.pov==Plate::JACK&&f>=252&&f<504){          // his swim is one wide picture, turned as he looks
            fprintf(stderr,"--part is not built yet for frame %d\n",f);return 2;}
        Cut c(order[i]=onClock(f));coast|=c.size>0||c.shot==4;city|=c.shot==6||c.shot==4;title|=c.shot==2&&Opening::sign();
    }
    // Fail before rendering any bytes, never enter workers without the required rig.
    try { Jack::rig(); } catch(const std::exception& e) { fprintf(stderr,"%s\n",e.what());return 3; }
    if(coast)world();
    if(city)town();
    if(city)sights();
    if(title)sign();
    cloud.load(argv[1]);
    auto t0=std::chrono::steady_clock::now();
    // One frame to a core. Each worker takes the next frame as soon as it is
    // free, and frames leave in the order they were asked for.
    // A worker needs up to 115 bytes a pixel. Leave a third of the memory alone.
    const double room=double(sysconf(_SC_PHYS_PAGES))*sysconf(_SC_PAGESIZE)*.66/(115.*w*h);
    int jobs=max(1,min({frames,omp_get_max_threads(),int(min(room,1e6))})),done=0;bool failed=false;
    #pragma omp parallel for num_threads(jobs) schedule(dynamic,1) ordered
    for(int i=0;i<frames;i++){
        vector<unsigned char> buf(bolex?Gate::bytes(w):size_t(wide)*h*3);
        if(!failed&&bolex){
            Gate gate(ask.pov,atoi(wanted[i].c_str()),w);Gate::open=&gate;
            for(int k=0;k<ask.shutter;k++){                     // so many moments of the world while the shutter is open
                gate.at=(k+.5f)/ask.shutter-.5f;gate.part=1.f/ask.shutter;Tape tape;
                const auto draw=[&](int wide,Crop look){Plate p(sampleClock(gate.when()),wide,argv[1],look);p.pov=Plate::Pov(ask.pov);p.shutterScale=gate.part;p.draw();return p;};
                Crop look;look.tape=&tape;Plate all=draw(std::clamp(w/2,480,960)/8*8,look);const float F=all.reach();
                if(ask.pov==Plate::JACK&&Swim::on(all.c)){draw(gate.whole(F),Crop()).print(nullptr);continue;}       // one wide picture, turned as he looks
                tape.keep(all);int wide;look=gate.needs(F,wide);look.tape=&tape;draw(wide,look).print(nullptr);}
            Gate::open=nullptr;gate.finish(buf.data());}
        else if(!failed){
            Crop look=ask.shape;Tape tape;const auto draw=[&](int wide){Plate p(order[i],wide,argv[1],look);p.pov=Plate::Pov(ask.pov);p.draw();return p;};
            if(part){                                  // first all of it, small, for what shines and mirrors into the part from outside
                look.tape=&tape;Plate all=draw(std::clamp(w,480,960));tape.keep(all);
                look=ask.part;look.shape=ask.shape;look.tape=&tape;}
            Plate plate=draw(w);plate.print(buf.data(),x0,wide);}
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
