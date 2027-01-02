#pragma once
#include "camera.h"
#include "strip.h"
// A Paillard-Bolex H16 De Luxe of 1951-52 in the hands of somebody who stands where the camera of the film stands, loaded with Kodachrome:
// SECOND_SEA_CAMERA=bolex. The picture is then 4:3, 2048 x 1536 if it is 2048 wide. As with every camera here, it changes how the picture
// is taken and never what is there: one film, one length, the same events. Off, it changes no byte.
// The camera, its three lenses and its spring are those of the catalogue of Paillard Products, New York, November 1952.
struct Bolex {
    static bool on(){static const bool b=[]{const char* e=getenv("SECOND_SEA_CAMERA");return e&&!strcmp(e,"bolex");}();return b;}
    static constexpr int SPOOL=4000,WOUND=720;                           // a spool holds 100 feet, 40 pictures to the foot: 2:46.7. One winding of the spring runs 18 feet
    static constexpr float OPEN=180/360.f;                               // of its turn the shutter is open for so much, as the owner set it: 1/48 s. In the real one it is 190 degrees
    // The turret: Yvar 16 mm f/2.8, Switar 25 mm f/1.4, Yvar 75 mm f/2.8. Kern never published how they are made. The Yvars have three
    // elements, as Brendel's triplet of 1953 has; for the Switar stands the lens Schneider made for the same mount, as fast and as long.
    struct Lens {float mm,stop;const Glass& glass;int faces;};           // stop: what it is set to, open but for the Switar, which melts at the edges wide open; faces: how many of its surfaces stand in air
    static const Lens& lens(int k){static const Lens all[]={{16,2.8f,Glass::triplet(),6},{25,2,Glass::cine(),8},{75,2.8f,Glass::triplet(),6}};return all[k];}
    // What the one behind it does. A take is one run of the spring: it ends with a cut, or when the spring is down and has to be wound. They
    // aim at a place in the picture of the film, 1920 x 816, guess how far it is and set the iris: stops over what a grey card asks for.
    enum {WIDE=1,JACK=2,FOLLOW=4,ALL=7};
    struct Take {int film,from,lens;float x,y,metres,over;bool splice;};  // splice: this piece is cemented to the one before; else the camera just ran on
    struct Turn {int film,from;float metres,over;};                       // and during a take they see that one of the two was wrong
    static const vector<Take>& takes(){static const vector<Take> t={
        {ALL,0,0,960,408,8,.5f,false},{ALL,144,0,1320,400,60,.4f,false},
        {WIDE,252,0,1290,440,200,.4f,true},{WIDE,344,0,930,470,40,.5f,false},
        {WIDE,504,0,1000,408,100,.5f,true},{WIDE,1072,1,640,560,100,.5f,true},{WIDE,1640,0,1200,450,100,.5f,true},
        {WIDE,2208,1,1340,595,14,.5f,true},{WIDE,2786,0,900,470,100,.5f,true},{WIDE,3364,2,846,605,60,.5f,true},{WIDE,3943,0,960,420,40,.5f,true},{WIDE,4042,0,1000,330,30,.5f,true},{WIDE,4167,0,790,320,26,.5f,true},
        {JACK,252,0,960,408,20,.8f,true},{JACK,504,0,960,450,1.3f,.5f,true},{JACK,1072,0,960,408,.62f,.5f,true},{JACK,1640,0,960,408,.62f,-.9f,true},
        {JACK,2208,0,920,430,60,.5f,true},{JACK,2786,0,1170,420,30,.6f,true},{JACK,3364,0,900,440,26,.7f,true},{JACK,3943,0,960,410,9,1,true},
        {FOLLOW,252,0,930,560,7,.5f,true},{FOLLOW,504,0,1020,560,6,.6f,true},{FOLLOW,594,0,955,340,7,.9f,true},{FOLLOW,1080,0,930,460,10,.5f,true},{FOLLOW,1640,0,930,460,11,.4f,true},
        {FOLLOW,2208,0,930,470,11,.3f,true},{FOLLOW,2786,0,930,460,10,.4f,true},{FOLLOW,3364,0,940,470,10,.5f,true},{FOLLOW,3943,0,870,410,20,.1f,true},
        {JACK,4042,0,960,330,12,.5f,true},{JACK,4167,0,880,260,12,.5f,true},{FOLLOW,4042,0,870,540,2.4f,1,true},{FOLLOW,4167,0,620,500,3.2f,.4f,true}};return t;}
    static const vector<Turn>& turns(){static const vector<Turn> t={
        {ALL,88,60,.8f},{WIDE,604,160,.3f},{WIDE,2222,260,.5f},{WIDE,2500,260,.7f},{WIDE,3378,190,.4f},
        {JACK,372,2,1.4f},{JACK,516,2,.5f},{JACK,670,30,.9f},{JACK,1112,.62f,-.9f},{FOLLOW,262,7,.7f},{FOLLOW,2240,11,.5f},{FOLLOW,3640,10,.2f}};return t;}
    static constexpr int END=4279;
    struct Run {Take take;int to;bool cut;};                              // cut: the next piece is cemented to this one
    static Run run(int film,int f){Run r{takes()[0],END,false};for(const Take& t:takes())if(t.film&(1<<film)){if(t.from<=f)r.take=t;else{r.to=t.from;r.cut=t.splice;break;}}return r;}
    // The spring. The governor hunts a little, slower and faster again; the first picture is taken before the motor is up to speed, and towards
    // the end of the spring it gives way. `slow`: how much longer than it should be a picture is open, and the time to the next one.
    static float slow(const Run& r,int f){
        const int n=f-r.take.from;const float t=n/float(FPS),p=r.take.from*.37f;float v=1+.006f*sinf(TAU*1.7f*t+p)+.004f*sinf(TAU*.43f*t+2*p)+.006f*(rnd(hash32(f*7919u))-.5f)-.03f*sq(ss(23,30,t));
        if(n==0)v*=.55f;else if(n==1)v*=.93f;return 1/v;}
    // So the camera does not keep time with the world. Over a take the two agree, and within it the picture shows what was there this many frames later.
    static float drift(const Run& r,int f){float sum=0,here=0,all=0;for(int k=r.take.from;k<r.to;k++){if(k==f)here=sum;all+=sum;sum+=slow(r,k)-1;}
        return std::clamp(here-all/(r.to-r.take.from),float(r.take.from-f),r.to-.999f-f);}
    // The hand that holds it, in degrees: breath and balance, and the shiver of the muscles. There is no stand.
    static V sway(float t,int run){const float p=run*1.7f;const auto wave=[&](float hz,float q){return sinf(TAU*hz*t+p*q+q);};
        return {.11f*wave(.31f,1.3f)+.07f*wave(.83f,2.1f)+.03f*wave(1.9f,3.7f)+.010f*wave(7.3f,5.3f),.12f*wave(.27f,1.9f)+.06f*wave(.74f,2.9f)+.035f*wave(2.1f,4.1f)+.012f*wave(8.1f,6.1f),.12f*wave(.23f,2.3f)+.05f*wave(.71f,3.1f)};}
    // The claw has no pin to help it: each picture stands a few microns from where it should, in mm. A splice is thicker and goes through the gate with a jump.
    static P weave(const Run& r,int f){
        const auto by=[&](uint32_t k){return sqrtf(-2*logf(max(1e-6f,rnd(hash32(f*40503u+k)))))*cosf(TAU*rnd(hash32(f*30011u+k+9)));};const float t=f/float(FPS);
        P p{.005f*by(1)+.006f*sinf(TAU*.9f*t)+.004f*sinf(TAU*.37f*t+1),.008f*by(2)+.005f*sinf(TAU*1.3f*t+2)};
        const int n=f-r.take.from;if(r.take.splice&&n<3){p.y+=(n==0?.075f:n==1?-.03f:.012f);p.x+=n==0?.03f:0;}return p;}
    // Iris and focus at a moment: from where they were to where they are turned to. The iris goes by clicks; one turns the focus too far and comes back.
    struct Set {float metres,over;};
    static Set set(int film,const Run& r,int f){
        Set s{r.take.metres,r.take.over};for(const Turn& t:turns())if((t.film&(1<<film))&&t.from>=r.take.from&&t.from<=f){const float a=(f-t.from)/float(FPS);
            s.over=mix(s.over,t.over,ss(0,.4f,a));const float k=1.14f*ss(0,.7f,a)-.14f*ss(.7f,1.15f,a);s.metres=1/max(.004f,mix(1/s.metres,1/t.metres,k));}return s;}
};
// One picture on the film while the shutter is open. Whatever draws the world lays its light in here, once or for several moments.
struct Gate {
    static inline thread_local Gate* open=nullptr;
    int film,frame,w,h;float mm,F=0;                                     // w and h: of the picture in the gate; mm: one pixel of it, on the film
    Bolex::Run run;const Bolex::Lens& lens;Bolex::Set set;P off;int shown;
    vector<V> light;vector<float> close;bool asks=false;float sum=0,at=0,part=1;          // at: this moment, in frames from the middle of the exposure; part: how long it lasts
    // `shown` is how many pixels wide the picture is that a projector makes of it.
    Gate(int film,int frame,int shown):film(film),frame(frame),w(2*int(shown*Strip::GATE.x/Strip::SHOWN/2+2)),h(2*int(shown*Strip::GATE.y/Strip::SHOWN/2+2)),mm(Strip::SHOWN/shown),run(Bolex::run(film,frame)),lens(Bolex::lens(run.take.lens)),set(Bolex::set(film,run,frame)),off(Bolex::weave(run,frame)),shown(shown),light(size_t(w)*h),close(light.size(),0){}
    // How many units of the picture of the film, 1920 across, this lens sees from side to side in the gate, if the picture is made for a lens of `F`.
    float across(float F)const{return w*mm*F/lens.mm;}
    P aim(float F)const{const float a=.5f*across(F)*1.02f,b=a*h/w;return {a<960?std::clamp(run.take.x,a,WIDTH-a):960,b<.5f*HEIGHT?std::clamp(run.take.y,b,HEIGHT-b):.5f*HEIGHT};}
    // The moment of the world for this picture, counted in frames: where the motor is, and where in the exposure.
    float when()const{const float s=Bolex::slow(run,frame);return frame+Bolex::drift(run,frame)+at*min(s,1.3f)*Bolex::OPEN;}
    // What has to be drawn for it: the part of the picture that the lens sees and a little round it, for the hand that holds it, `wide` pixels across.
    // Neither this lens nor this film shows more than seven tenths of the pixels of the finished picture (Kodachrome: a tenth of the contrast at 75 cycles to a mm).
    Crop needs(float F,int& wide)const{const float a=min(float(WIDTH),across(F)*1.06f);Crop c(h/float(w));const P m=aim(F);c.x=m.x;c.y=m.y;c.near=WIDTH/a;wide=std::clamp(int(.7f*1.06f*w/8+.5f)*8,160,7680);return c;}
    // And how wide all of it, where no part can be drawn. At 3840 that is still 95 pixels to a mm of film.
    int whole(float F)const{return std::clamp(int(.7f*w*WIDTH/across(F)/8+.5f)*8,160,3840);}
    // `img` is light, s pixels to a unit; ox and oy as in Canvas. u is how near each pixel is, 1/m.
    void add(const vector<V>& img,const vector<float>& u,int iw,int ih,float s,float ox,float oy,float F_,float share=1){
        F=F_;if(asks)return;
        const P mid=aim(F);const float unit=F/lens.mm,wide=max(1.f,mm*unit*s),deg=PI/180;constexpr int HOLDS=3;const bool first=sum==0;
        // Mitchell and Netravali's filter: soft enough not to ring round a lamp.
        const auto bell=[](float x){x=fabsf(x);return x<1?(7*x*x*x-12*x*x+16/3.f)/6:x<2?(-7/3.f*x*x*x+12*x*x-20*x+32/3.f)/6:0;};
        for(int k=0;k<HOLDS;k++){
            const V hand=Bolex::sway((frame+(at+part*((k+.5f)/HOLDS-.5f))*Bolex::OPEN)/FPS,run.take.from%97);const float c=cosf(hand.z*deg),q=sinf(hand.z*deg);const P go{lens.mm*hand.x*deg,lens.mm*hand.y*deg};
            #pragma omp parallel for schedule(static)
            for(int j=0;j<h;j++)for(int i=0;i<w;i++){
                const P m{(i+.5f-.5f*w)*mm,(j+.5f-.5f*h)*mm};const float x=(mid.x+(c*m.x-q*m.y+go.x)*unit+ox)*s-.5f,y=(mid.y+(q*m.x+c*m.y+go.y)*unit+oy)*s-.5f;
                const int x0=int(ceilf(x-2*wide)),x1=int(floorf(x+2*wide)),y0=int(ceilf(y-2*wide)),y1=int(floorf(y+2*wide));V sum_;float all=0;
                for(int b=y0;b<=y1;b++){const float gy=bell((b-y)/wide);const V* row=&img[size_t(std::clamp(b,0,ih-1))*iw];for(int a=x0;a<=x1;a++){const float g=gy*bell((a-x)/wide);sum_+=row[std::clamp(a,0,iw-1)]*g;all+=g;}}
                const size_t n=size_t(j)*w+i;V& to=light[n];const V got=sum_*(share/(HOLDS*all));to+=V{max(0.f,got.x),max(0.f,got.y),max(0.f,got.z)};
                if(first&&k==HOLDS/2&&!u.empty())close[n]=u[size_t(std::clamp(int(y+.5f),0,ih-1))*iw+std::clamp(int(x+.5f),0,iw-1)];
            }}
        sum+=share;}
    // The leader of the Academy counts down in feet of 35 mm film, sixteen pictures to the foot; its last number is a 3, and 47 black pictures follow it.
    void number(char c){const auto g=Letters::glyph(c);constexpr float CAP=3.4f;sum=1;
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){const P q{(i+.5f-.5f*w)*mm/CAP+.5f*g.wide,.5f-(j+.5f-.5f*h)*mm/CAP};float d=9;for(const auto& l:g.stroke)for(size_t k=1;k<l.size();k++){const P e=l[k]-l[k-1],f=q-l[k-1];d=min(d,len(f-e*clamp(dot(f,e)/max(1e-9f,dot(e,e)))));}light[size_t(j)*w+i]=V{1,1,1}*(1.2f*ss(.06f,.055f,d));}}
    // Through the lens, on to the film, to Rochester and back. sRGB, three bytes a pixel: what a projector shows, or the piece of film.
    void finish(unsigned char* out){
        const float slow=Bolex::slow(run,frame);V mean;for(V& p:light){p*=1/max(1e-6f,sum);mean+=p;}mean=mean/float(light.size());
        const Cine cine{"bolex",w*mm,10,lens.stop};if(sum>0)through(Setting(cine,lens.glass,lens.mm/(w*mm)*WIDTH,set.metres,1210),light,w,h,close,frame);
        // Each surface in air throws back 1.5 % even with the one coat these lenses have. What is thrown back twice lies over all of the picture.
        const float veil=lens.faces*(lens.faces-1)/2*sq(.015f);for(V& p:light)p+=mean*veil;
        // The picture lies on the film where the claw has left it, with the edge of the gate round it.
        const int W=Strip::wide(shown),H=Strip::high(shown);vector<V> film_(size_t(W)*H);const float stops=exp2f(set.over)*slow;
        #pragma omp parallel for
        for(int j=0;j<H;j++)for(int i=0;i<W;i++){
            const P at{.5f*Strip::WIDTH_+(i+.5f-.5f*W)*mm-Strip::PICTURE.x-off.x,(j+.5f-.5f*H)*mm-off.y};const float in=ss(.014f,-.014f,Strip::box(at,Strip::GATE*.5f,Strip::ROUND));if(in<=0)continue;
            const float x=clamp(at.x/mm+.5f*w-.5f,0,w-1.001f),y=clamp(at.y/mm+.5f*h-.5f,0,h-1.001f);const int a=int(x),b=int(y);const V* p=&light[size_t(b)*w+a];
            film_[size_t(j)*W+i]=mix(mix(p[0],p[1],x-a),mix(p[w],p[w+1],x-a),y-b)*(in*stops);}
        if(Strip::whole())Strip::print(film_,W,H,mm,frame,double(frame)*Strip::PITCH+run.take.from*31.7);
        film::reverse(film_,W,H,W*mm,uint32_t(frame)*4u+film);
        splice(film_,W,H);
        // Through the holes the lamp of the light box shines as it is.
        #pragma omp parallel for
        for(int j=0;j<H;j++)for(int i=0;i<W;i++){const float d=Strip::hole({.5f*Strip::WIDTH_+(i+.5f-.5f*W)*mm,.5f*Strip::PITCH+(j+.5f-.5f*H)*mm});if(d>.05f)continue;V& p=film_[size_t(j)*W+i];p=mix(p*(1-.5f*expf(-sq(d/.018f))),V{1,1,1},ss(.003f,-.003f,d));}
        const bool all=Strip::whole();const int w_=all?W:shown,h_=all?H:shown*3/4,x0=all?0:int((Strip::PICTURE.x-.5f*Strip::WIDTH_)/mm+.5f*(W-w_)+.5f),y0=(H-h_)/2;
        for(int j=0;j<h_;j++)for(int i=0;i<w_;i++){const V p=film_[size_t(j+y0)*W+i+x0];unsigned char* o=out+3*(size_t(j)*w_+i);o[0]=byte(p.x);o[1]=byte(p.y);o[2]=byte(p.z);}}
    static unsigned char byte(float v){return (unsigned char)(255*powf(clamp(v),1/2.2f)+.5f);}
    static size_t bytes(int shown){return Strip::whole()?size_t(3)*Strip::wide(shown)*Strip::high(shown):size_t(3)*shown*(shown*3/4);}
    // The splice of an amateur is 2.54 mm wide and lies evenly over the line between two pictures (SMPTE RP 149). The older piece is scraped
    // down to its base and the new one is cemented on it. So the foot of the last picture shows the new piece before its camera ran: dark.
    // The head of the next one lies double, with the edge of the old piece under it and the cement between, and the gate cannot hold it flat.
    // The sound is put on the finished reel, so the track runs on.
    void splice(vector<V>& film_,int W,int H)const{
        const bool last=run.cut&&frame==run.to-1,next=run.take.splice&&frame==run.take.from;if(!last&&!next)return;
        vector<V> soft=film_;for(int c=0;c<3;c++){vector<float> p(soft.size());for(size_t n=0;n<p.size();n++)p[n]=c==0?soft[n].x:c==1?soft[n].y:soft[n].z;film::spread(p,W,H,.016f/mm);for(size_t n=0;n<p.size();n++)(c==0?soft[n].x:c==1?soft[n].y:soft[n].z)=p[n];}
        #pragma omp parallel for
        for(int j=0;j<H;j++)for(int i=0;i<W;i++){
            const float x=(i+.5f)*mm,from=(last?H-j-.5f:j+.5f)*mm,edge=1.27f+.012f*(noise3({x*3.1f,frame*1.f,0})-.5f)+.0004f*x,d=from-edge;if(x>13.2f)continue;V& p=film_[size_t(j)*W+i];
            p=mix(p,soft[size_t(j)*W+i],ss(2.2f,0,d));const float blot=fbm3({x*2.3f+frame,from*2.3f,0});
            if(d<0&&last)p=V{.0034f,.0016f,.0011f}+p*(.02f+.10f*ss(.62f,.8f,blot));
            if(d<0&&next)p*=.90f+.08f*blot;
            p*=1-.75f*expf(-sq(d/.014f));if(next)p+=V{1,1,1}*(.10f*expf(-sq((d-.03f)/.012f)));}}
};
