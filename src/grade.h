#pragma once
#include "cut.h"
#include "storm.h"
// The film for screens that show more light than a cinema wall. `--grade` takes the linear
// picture as it is before the curve of the eight-bit film, grades it scene by scene in ACEScg,
// and writes absolute light: BT.2020 primaries, ST 2084 (PQ), 16 bits, full range.
// Wherever nits of a coloured light are given, they are those of the brightest of its
// three channels, the way content light is counted for HDR10.

// Colours. The rows come from the primaries and the white of each space; tests/grade.cpp
// works them out again from there. The film counts as BT.709 (D65). ACEScg has the AP1
// primaries and the ACES white (S-2014-004), reached by Bradford's adaptation. P3 has a
// D65 white (ST 2113): no colour leaves it, though the file is written in BT.2020.
struct Matrix {
    float m[9];
    V operator*(V p)const{return{m[0]*p.x+m[1]*p.y+m[2]*p.z,m[3]*p.x+m[4]*p.y+m[5]*p.z,m[6]*p.x+m[7]*p.y+m[8]*p.z};}
};
constexpr Matrix FILM_ACESCG={{.613097402f,.339523146f,.047379451f, .070193722f,.916353879f,.013452398f, .020615593f,.109569773f,.869814634f}},
    ACESCG_P3={{1.379214128f,-.308864145f,-.070349984f, -.069334858f,1.082296746f,-.012961888f, -.002159010f,-.045459325f,1.047618334f}},
    P3_BT2020={{.753833034f,.198597369f,.047569597f, .045743849f,.941777220f,.012478931f, -.001210340f,.017601717f,.983608623f}};
// SMPTE ST 2084, from nits to a signal of 0 to 1 and back.
inline float toPQ(float nits){const float y=powf(max(nits,0.f)*1e-4f,2610/16384.f);return powf((3424/4096.f+2413/128.f*y)/(1+2392/128.f*y),2523/32.f);}
inline double fromPQ(double code){const double e=pow(code,32/2523.);return 1e4*pow(max(e-3424/4096.,0.)/(2413/128.-2392/128.*e),16384/2610.);}

// What a colourist sets for one scene on one screen. Without a number it is the film as it
// is: up to the middle tones the light of today's picture on an ordinary screen of 100 nits,
// and above that open instead of pressed together. Gains and balances are in stops.
struct Look {
    float exposure=0,edge=0;                        // everything; taken off towards the edges of the frame
    float toe=0,contrast=1;                         // how far up the blacks are drawn down; contrast around a dark grey of .1
    float start=.35f,lights=0,lamps=0,glow=0;       // from this brightness on: gain for all lights, more for warm ones (the two together no less than -.9). For what is green, at any brightness
    float burn=0,knee=.5f,top=1;                    // how far a very bright colour goes white; where the lights begin to roll off, as a share of what they can reach; and that, as a share of the peak
    float sat=1,shade=0,light=0;                    // saturation; warm (+) or cool (-) in the darks and in the lights
    float strike=0;                                 // gain of the lights while lightning strikes, for a bolt of strength 1
};
constexpr int SETTINGS=sizeof(Look)/sizeof(float);
// The scenes, in seconds of the clock. A cut switches at once. Where the camera runs on, the
// grade glides, over one second with the change in its middle.
struct Act {const char* name;float from;bool glide;};
constexpr float opens(int shot){return Cut::marks[shot]/float(FPS);}
constexpr Act SCENES[]={{"Open water",0,false},{"The call",opens(1),false},{"Undertow",opens(2),false},{"Her eye",opens(4),false},
    {"The night sea",opens(6),false},{"Down to the lock",opens(6)+3.5f,true},{"The city",opens(6)+9,true},{"The bottle",opens(7),true}};
constexpr int SCENERY=sizeof(SCENES)/sizeof(Act);
// `grain`: the most it adds or takes, in steps of ten bits. The phone's picture is drawn
// twice as wide and high as it is shown, which halves it.
struct Screen {const char* name;float peak,grain;Look look[SCENERY];};
// To set a scene again: `make targets` measures all of this and says what would meet each target.
constexpr Screen SCREENS[]={
//    exposure edge   toe contrast  start lights  lamps  glow  burn  knee   top    sat  shade light strike
    {"tv",300,3,{
    {     .15f,  0,.004f,1.03f,     .90f,  .20f,  .30f,   0,  .5f, .50f,   1,  1.04f,-.15f,-.05f,  2.0f},   // Open water: cold, grey, soft in the rain
    {    -.05f,  0,.006f,1.05f,     .50f,     0, -.85f,   0,    4, .20f,   1,  1.03f,-.12f, .05f,   .5f},   // The call: dark stone against a warm lamp
    {     .90f,2.2f,.05f,1.30f,     .50f, -.30f, -.30f,1.3f,    1, .50f, .90f, 1.05f,    0,    0,     0},   // Undertow: nearly black below, green on her belly
    {     .72f,  0,.004f,1.03f,     .50f,  .20f,  .30f, .2f,  .5f, .50f, .80f, 1.04f,    0,    0,     0},   // Her eye: soft and close, only what is wet sparkles
    {        0,  0,.004f,1.03f,     .35f, -.10f,  .50f, .2f,  .5f, .40f, .90f, 1.05f,-.10f,    0,   .5f},   // The night sea: a silver path of the moon, deep blue sky
    {     .05f,  0,.005f,1.05f,     .22f,  .10f, 1.25f, .3f,     2, .40f, .90f, 1.06f,-.05f, .10f,   .5f},   // Down to the lock: from blue into warm brass and glass
    {     .05f,  0,.005f,1.05f,     .22f,  .10f, 1.05f,.35f,     2, .40f, .90f, 1.08f,    0, .05f,   .5f},   // The city: green haze in layers, warm windows, strong neon
    {     .25f,  0,.004f,1.03f,     .30f,  .80f,  .40f, .3f,     2, .50f, .95f, 1.05f, .05f, .10f,   .5f}}}, // The bottle: a quiet warm room, sharp glints on glass
    {"pixel",2000,6,{
    {     .05f,  0,.008f,1.08f,     .90f,  .50f,  .70f,   0,  .5f, .50f,   1,  1.08f,-.15f,-.05f,  8.8f},
    {    -.05f,  0,.012f,1.12f,     .35f,  .30f, -.90f,   0,    4, .50f,   1,  1.06f,-.12f, .05f,  1.4f},
    {     .80f,2.2f,.036f,1.35f,     .35f,  .20f,     0,1.4f,    1, .50f, .60f, 1.10f,    0,    0,     0},
    {     .25f,  0,.006f,1.06f,     .25f, 1.00f, 1.20f, .3f,  .5f, .50f, .50f, 1.08f,    0,    0,     0},
    {        0,  0,.010f,1.08f,     .30f, 1.20f, 1.20f, .3f,  .5f, .50f, .60f, 1.10f,-.10f,    0,     1},
    {        0,  0,.012f,1.10f,     .22f, 1.10f, 1.30f, .4f,     2, .50f, .60f, 1.12f,-.05f, .10f,     1},
    {        0,  0,.012f,1.10f,     .22f, 1.10f, 1.46f, .5f,     2, .50f, .60f, 1.15f,    0, .05f,     1},
    {     .10f,  0,.008f,1.06f,     .22f, 1.60f,  .80f, .4f,     2, .50f, .60f, 1.10f, .05f, .10f,     1}}},
    {"archive",4000,3,{
    {        0,  0,.004f,1.04f,     .90f,  .40f,  .50f,   0,  .5f, .40f,   1,  1.04f,-.10f,    0,  8.0f},
    {        0,  0,.006f,1.06f,     .35f,  .30f, -.60f,   0,    3, .40f,   1,  1.03f,-.08f,    0,  1.8f},
    {     .80f,2.0f,.04f,1.30f,     .35f,  .20f,     0,1.2f,    1, .40f, .40f, 1.05f,    0,    0,     0},
    {     .40f,  0,.004f,1.04f,     .25f,  .90f, 1.00f, .2f,  .5f, .40f, .40f, 1.04f,    0,    0,     0},
    {        0,  0,.006f,1.05f,     .30f, 1.00f, 1.00f, .2f,  .5f, .40f, .40f, 1.05f,-.06f,    0,     1},
    {        0,  0,.008f,1.06f,     .22f, 1.00f, 1.00f, .3f,     2, .40f, .40f, 1.06f,-.03f, .05f,     1},
    {        0,  0,.008f,1.06f,     .22f, 1.00f, 1.20f, .4f,     2, .40f, .40f, 1.08f,    0, .03f,     1},
    {     .10f,  0,.006f,1.04f,     .22f, 1.40f,  .70f, .3f,     2, .40f, .40f, 1.05f, .03f, .05f,     1}}}};
// The owner's targets in nits, and where each is read: a frame of the film, a box in units of
// the film, and how many hundredths of its pixels are darker (50 is the median, under 0 the
// mean). MEET within 15 %. REACH 85 % of it. Glints may go UP_TO it. No sky is without rain and no
// lamp without a rim, so the two flashes and the glints are read over the whole frame.
struct Goal {const char* name;int frame;float x0,y0,x1,y1,share;enum {MEET,REACH,UP_TO} how;float tv,pixel;};
constexpr float ALL=1e4f;
constexpr Goal GOALS[]={
    {"Lightning, the first",88,-ALL,-ALL,ALL,ALL,99.98f,Goal::REACH,300,2000},
    {"Beam: the core of the lamp",180,760,130,1100,590,99,Goal::MEET,250,1200},
    {"Lightning, the big one",216,-ALL,-ALL,ALL,ALL,99.98f,Goal::REACH,300,2000},
    {"Ocean abyss: open water at the left edge",330,0,420,120,540,-1,Goal::MEET,.05f,.05f},
    {"Underwater ambient: the light on her skin",380,-ALL,-ALL,ALL,ALL,99,Goal::MEET,15,10},
    {"Moonlit ocean: the path and its edges",576,1312,320,1602,386,50,Goal::MEET,40,80},
    {"Art Deco interior: the wall of the lock",680,602,357,623,378,50,Goal::MEET,100,200},
    {"Lit windows: the great one of Hephaestus",1060,551,732,582,766,50,Goal::MEET,160,500},
    {"Glints on glass",1340,-ALL,-ALL,ALL,ALL,99.98f,Goal::UP_TO,300,1200}};

struct Grade {
    static constexpr float PIVOT=.1f,OPEN=.3f,SPAN=1.5f;
    struct Dot {V film;float dist,left;};           // what comes in for one pixel
    const Screen* screen=nullptr;
    Look look;
    int scene=0;
    float struck=0;                                 // how bright a strike is now
    vector<Dot>* kept=nullptr;                      // `make targets` tries other settings on the same pixels
    vector<uint32_t> count;                         // pixels by the code of their brightest channel
    int most[3]={};
    float top=0;
    uint32_t seed[8]={};                            // its own grain for every picture, at any rate
    Grade()=default;
    Grade(const Screen* s,float t):screen(s),scene(when(t)),struck(strike(t)){
        if(!s)return;
        look=blend(*s,t);count.assign(65536,0);top=floorf(65535*toPQ(s->peak));
        for(int k=0;k<8;k++)seed[k]=hash32(uint32_t(lroundf(t*960))*8+k);
    }
    explicit operator bool()const{return screen;}
    static const Screen* named(const std::string& name){for(const Screen& s:SCREENS)if(name==s.name)return &s;return nullptr;}
    static int when(float t){int k=SCENERY-1;while(k&&t<SCENES[k].from)k--;return k;}
    static Look blend(const Screen& s,float t){
        int k=when(t);while(SCENES[k].glide)k--;
        Look out=s.look[k];
        while(++k<SCENERY&&SCENES[k].glide){
            const float f=ss(SCENES[k].from-.5f,SCENES[k].from+.5f,t);
            for(int i=0;i<SETTINGS;i++){float a,b;memcpy(&a,(char*)&out+4*i,4);memcpy(&b,(const char*)&s.look[k]+4*i,4);a=mix(a,b,f);memcpy((char*)&out+4*i,&a,4);}
        }
        return out;
    }
    // It is there in 1/24 s and dies away in a quarter of one. By the square of the strength, so
    // that the small ones far off leave the picture round them alone.
    static float strike(float t){float a=0;for(Strike s:STORM)a+=sq(s.power)*ss(s.at-1/24.f,s.at,t)*expf(-10*max(0.f,t-s.at));return a;}
    // The curve of today's film, as nits on its own screen (gamma 2.4). From OPEN on it no longer
    // bends over but keeps the slope it has there.
    static float film(float x){x=x*x/(x+.0050f);return 100*powf(x*(1.34f*x+.76f)/(x*(1.34f*x+1.05f)+.66f)+.0003f,1.2f);}
    static float open(float x){static const float at=film(OPEN),slope=log2f(film(OPEN*1.01f)/film(OPEN/1.01f))/log2f(1.01f*1.01f);return x<OPEN?film(x):at*powf(x/OPEN,slope);}
    // The light of one pixel in nits, BT.2020. `dist` is how far out in the frame it lies, as
    // print() has it, and `left` what a fade leaves of it. That works on light: as much as it did on a screen.
    V nits(V p,float dist,float left)const{
        const Look& l=look;
        p=FILM_ACESCG*p;float a[3]={p.x,p.y,p.z};
        const float gain=exp2f(l.exposure-l.edge*dist);
        for(float& x:a){x=max(x*gain,0.f);if(l.toe>0)x=x*x/(x+l.toe);if(l.contrast!=1)x=PIVOT*powf(x/PIVOT,l.contrast);}
        const float m=max({a[0],a[1],a[2],1e-9f}),stops=log2f(m);
        for(float& x:a)x=max(x/m,1e-6f);
        // How far a colour is that of a flame, or green. Fire is rich as it is: more saturation would only turn it red.
        const float flame=ss(.15f,.55f,1-a[2]/a[0])*ss(.75f,1.05f,a[0]/a[1]),green=ss(-.05f,.25f,1-max(a[0],a[2])/a[1]),rich=mix(l.sat,1.f,flame);
        for(float& x:a)if(rich!=1&&x<1)x=powf(x,rich);
        const float lit=ss(-6.32f,-1.82f,stops),warm=exp2f(.5f*mix(l.shade,l.light,lit));
        a[0]*=warm;a[2]/=warm;
        if(const float k=l.burn*ss(-2,3,stops);k>.001f)for(float& x:a)x=(1-expf(-k*x))/(1-expf(-k));
        const float on=log2f(l.start),level=m*exp2f(ss(on,on+SPAN,stops)*(l.lights+l.lamps*flame+l.strike*struck)+ss(-6,-2,stops)*l.glow*green);
        const float reach=screen->peak*l.top,knee=reach*l.knee,fade=left<1?powf(max(left,0.f),2.4f):1;
        for(float& x:a){x=open(x*level);if(x>knee)x=knee+(reach-knee)*(1-expf((knee-x)/(reach-knee)));x*=fade;}
        // Into P3. The last fifth of the way out to its edge takes up all that lies beyond.
        p=ACESCG_P3*V{a[0],a[1],a[2]};
        const float full=max({p.x,p.y,p.z});
        auto fit=[&](float x){const float z=((full-x)/full-.8f)*5;return z>0?full*(.2f-.2f*z/powf(1+powf(z,1.2f),1/1.2f)):x;};
        if(full>0)p={fit(p.x),fit(p.y),fit(p.z)};
        p=P3_BT2020*(p*min(1.f,screen->peak/max(full,1e-9f)));
        return{clamp(p.x,0,screen->peak),clamp(p.y,0,screen->peak),clamp(p.z,0,screen->peak)};
    }
    // Grain goes on the signal, where the eye sees it alike in dark and in bright. Most of it is
    // grey, and a little is each channel's own, so that ten bits show no steps in a dark blue either. It is
    // never more than there is room for below and above: so it is even about the light it lies on, and black stays black.
    void put(unsigned char* to,uint32_t id,V film,float dist,float left){
        if(kept)kept->push_back({film,dist,left});
        const V n=nits(film,dist,left);const float light[3]={n.x,n.y,n.z},size=screen->grain*64;
        auto noise=[&](int k){return rnd(id+seed[2*k])+rnd(id+seed[2*k+1])-1;};
        const float grey=.75f*noise(3);int peak=0;
        for(int k=0;k<3;k++){
            const float code=min(65535*toPQ(light[k]),top);
            const int c=int(code+(grey+.25f*noise(k))*min({size,code,top-code})+.5f);
            const uint16_t out=uint16_t(c);memcpy(to+2*k,&out,2);
            most[k]=max(most[k],c);peak=max(peak,c);
        }
        count[peak]++;
    }
    // The figures of the picture for HDR10 and HDR10+, as one line of JSON. A percentile is
    // the least light that so many hundredths of the pixels do not exceed.
    std::string line(int frame)const{
        double all=0,sum=0;for(int c=0;c<65536;c++)if(count[c]){all+=count[c];sum+=count[c]*fromPQ(c/65535.);}
        char s[160];std::string out;
        auto add=[&](const char* form,auto... v){snprintf(s,sizeof s,form,v...);out+=s;};
        auto of=[&](int k){return fromPQ(most[k]/65535.);};
        add("{\"frame\":%d,\"max\":%.6g,\"mean\":%.6g,\"scene\":\"%s\",",frame,max({of(0),of(1),of(2)}),sum/all,SCENES[scene].name);
        add("\"maxscl\":[%.6g,%.6g,%.6g],\"average\":%.6g,\"percentiles\":{",of(0),of(1),of(2),sum/all);
        double seen=0;int c=-1;const char* sep="";
        for(double p:{1.,5.,10.,25.,50.,75.,90.,95.,99.,99.98}){
            while(c<65535&&seen<all*p/100)seen+=count[++c];
            add("%s\"%g\":%.6g",sep,p,fromPQ(max(c,0)/65535.));sep=",";
        }
        return out+"}}\n";
    }
};
