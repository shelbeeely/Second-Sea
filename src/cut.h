#pragma once
#include "core.h"
// All clocks are absolute. Rendering a cut backwards or on a different worker
// cannot change its state. The edit is quantized to 18-frame beats.
struct Whale {
    P nose;
    float length, pitch, phase, light;
    // Attitude, in the order it is applied. Positive roll shows the belly,
    // positive yaw swings the nose toward the lens, positive tilt looks down
    // on her back. `arch` bends the spine; `depth` is the strength of
    // perspective along her own length.
    float roll=0,yaw=0,tilt=0,arch=0,depth=.052f;
    float fan=0;                 // 0 fins trailing, 1 flung wide of the body
};
// A level camera with lens shift, so towers stay plumb. `center` is the
// principal point: its row is the true horizon.
constexpr float SEA=-368;            // mean sea level in the lighthouse's own frame
constexpr V KEPT={-2.7f,-SEA/47-.05f,-1};    // the lamp in the bottle, in centimetres
struct View {
    V eye={},right={1,0,0},fwd={0,0,-1};
    float F=1600;P center={960,400};
    V ray(float x,float y)const{return norm(right*((x-center.x)/F)+V{0,(center.y-y)/F,0}+fwd);}
    V local(V d)const{return{dot(d,right),d.y,dot(d,fwd)};}
    P project(V p)const{V q=local(p-eye);q.z=max(q.z,1.f);return{center.x+F*q.x/q.z,center.y-F*q.y/q.z};}
};
struct Cut {
    static constexpr int marks[]={0,144,252,360,540,684,864,1044,COUNT};
    static constexpr const char* names[]={"Open water","The call","Undertow","Breach","Iris","Descent","The second sea","The bottle"};
    int frame,shot;
    float t,u,local,skyX=0,skyY=0,horizon=560;
    P lamp={2000,0},moon={-400,0};
    float size=0,lens=1600,yaw=0,beam=0,turn=0,power=0,flash=0,answer=0,clear=0,rain=1;
    float radius=0,foam=0,flood=0;
    V eye;                                          // the last shot's lens, in centimetres
    // Underwater state. `line` is the lens waterline in the split shot.
    float line=-1e4f,city=0,gate=0,drop=0;
    View town;
    vector<Whale> whales;
    float note(float onset,float sustain=.35f)const{
        return ss(onset-.09f,onset+.025f,t)*ss(onset+sustain+.25f,onset+sustain-.11f,t);
    }
    bool under()const{return shot==2||shot==4||shot==5;}
    // The optic turns one panel per beat. A panel is square-on to the lens at
    // every note of the call, so the flash is the mechanism, not an overlay.
    float spin()const{return yaw+(t-6.75f)/.75f*PI/3;}
    Cut(int f):frame(f),shot(0),t(f/float(FPS)){
        while(shot<7&&f>=marks[shot+1])shot++;
        local=t-marks[shot]/float(FPS);
        u=(f-marks[shot])/float(marks[shot+1]-marks[shot]);
        flash=note(6.75f)+note(7.5f)+note(9,.73f)+note(37.5f)+note(38.25f)+note(39.75f,.7f)+note(46.5f)+note(47.25f)+note(48.75f,.7f);
        // Her answer swells into each note and out of it. An iris is not a shutter.
        auto swell=[&](float onset,float sustain){return ss(onset-.30f,onset+.02f,t)*ss(onset+sustain+.45f,onset+sustain-.11f,t);};
        answer=min(1.f,swell(24,.40f)+swell(24.75f,.5f)+swell(26.25f,1.05f));
        clear=ss(10,36,t);rain=1-.98f*ss(14,35,t);
        turn=1.85f*cosf(t*.88f-.2f);
        beam=-.030f+.026f*cosf(t*.54f);
        power=.36f+flash*2.2f+.1f*cosf(1.9f*t);
        float p=t*1.08f;
        switch(shot){
        case 0:
            horizon=508-6*u;skyX=52*u;skyY=10*u;
            size=.90f+.085f*u;lamp={1395-168*u,246-14*u};lens=1650;yaw=-.44f+.05f*u;
            turn=-1.36f+2.72f*u;power=.8f+.22f*cosf(5*u);
            break;
        case 1:{
            // Pull straight back off the optic until the lantern that houses
            // it is revealed, with its gallery, its dome and its tail.
            float k=smooth(clamp((u-.06f)/.90f));
            size=36.f*powf(5.55f/36.f,k);
            lamp={960-20*k,mix(418.f,266.f,k)};lens=2300;yaw=-.36f+.13f*k;
            horizon=lamp.y+mix(7.f,58.f,k)*size;
            skyX=120*u;skyY=-235;power=.42f+flash*1.75f;
            break;}
        case 2:{
            float k=u*u*(1.6f-.6f*u);
            whales.push_back({{640+1010*u+560*k,690-190*u-600*k},1750.f+620*u,-.16f-.52f*ss(.25f,1,u),p*1.5f,.4f,
                .22f+.25f*u,.42f-.30f*u,-.42f+.10f*u,0,.16f});        // seen from below, turning up
            power=1.15f-.55f*u;
            break;}
        case 3:{
            horizon=470;skyX=106*u;skyY=30*u;
            size=.70f-.05f*u;lamp={1585-70*u,horizon-190};lens=1500;yaw=-.30f;
            turn=-.80f-1.45f*u;power=.78f;
            // She never leaves the water entirely. Two thirds of her climbs out,
            // then the free end topples about the waterline and slaps flat on
            // the beat at 19.5 s, and the flukes follow her under.
            const float slap=4.5f;
            float out=640*(1-sq(1-clamp((local-.20f)/1.9f)))+150*smooth((local-2.2f)/2.3f);
            float th=-1.13f+1.17f*powf(clamp((local-1.30f)/(slap-1.30f)),2.9f);
            P nose=P{300+44*local,line_y()+520*max(0.f,.20f-local)}+P{cosf(th),sinf(th)}*out;
            float k=max(0.f,local-slap),dive=smooth(k/1.9f);
            nose=nose+P{150*dive,46*ss(0,.4f,k)+1180*smooth((k-.30f)/2.3f)};
            // A breaching whale twists as she falls and lands on her side,
            // then rolls on through the dive, so the flukes come up broad.
            float twist=mix(.10f,1.05f,ss(1.2f,4.6f,local));
            float bow=.10f*ss(.2f,1.8f,local)-.40f*bell((local-3.3f)/.85f)-.10f*ss(slap,slap+1.2f,local);
            whales.push_back({nose,1090,th+.93f*dive,p*1.4f,.5f,twist,.10f-.22f*ss(2.4f,4.5f,local),.06f,bow,.10f,ss(1.1f,3.2f,local)*ss(slap+.9f,slap-.1f,local)});
            foam=1;
            break;}
        case 4:{
            // Framed on the eye itself, with a slow push in.
            float L=7600.f+4600*smooth(u),tilt=-.10f+.09f*u;
            P eye={835+70*u,470-26*u-10*sinf(u*PI)};
            whales.push_back({eye-rot(P{-.2312f,.0318f},tilt)*L,L,tilt,p,.45f+answer*.8f});
            city=ss(.12f,1,u);power=.5f+flash;
            break;}
        case 5:{
            // The lens falls past her: from above her back, down to the streets.
            float pan=smooth(u*.94f+.03f);
            city=ss(.03f,.55f,u);
            town.F=1420;
            town.eye={-230+300*pan,960-630*pan,980-250*pan};
            town.center={960,130+370*pan};
            float w=-.10f+.13f*pan;town.right={cosf(w),0,sinf(w)};town.fwd={sinf(w),0,-cosf(w)};
            whales.push_back({{1290+430*u,438-196*pan+18*sinf(u*TAU)},1720-600*pan,-.02f+.05f*cosf(5*u),p*1.6f,.5f,
                -.16f+.30f*pan,.42f-.62f*pan,.60f-.86f*pan,0,.10f});
            whales.push_back({{250+610*u,744-170*pan+14*cosf(5*u)},470-130*pan,-.12f+.10f*u,p*2.f+.9f,.8f,
                -.10f+.2f*pan,.36f-.5f*pan,.55f-.75f*pan});
            drop=ss(-.3f,1.25f,u);
            break;}
        case 6:{
            // Open on the farewell above the surface, then sink the lens until
            // the waterline divides the frame.
            const float u=local/9;
            float k=smooth(clamp((t-36.15f)/3.45f)),lift=356*(1-k);
            horizon=286+lift;line=352+lift*1.42f;
            size=.565f+.10f*(1-k);lens=1500;yaw=-.20f+.03f*u;
            lamp={610-8*u,horizon-52*(size/.565f)-(316-52)*size};
            skyX=41*u;skyY=lift*.35f;
            moon={1460-30*u,76+lift*.55f};radius=46;
            power=.62f+flash*1.7f+.55f*bell((t-42)/.13f)+.30f*bell((t-43.5f)/.13f);turn=2.15f-1.30f*u;beam=-.05f+.02f*cosf(5*u);
            flood=sq(ss(43.16f,43.5f,t));                    // the last sweep of the lamp fills the lens
            city=ss(36.8f,39.3f,t);gate=ss(39.2f,40.6f,t);drop=ss(40.4f,45.6f,t);
            town.F=1500;town.eye={40,735,1750};town.center={960,330+lift*1.42f};
            // She turns away and is gone behind the near rank by 41.6 s, which
            // leaves the title alone for two and a half seconds before the fade.
            float q=t-39,stroke=p*2.1f;
            whales.push_back({{1560+346*q+9*sinf(stroke),470+lift*1.42f-14*sinf(q*.7f)},820-24*q,-.05f+.04f*cosf(1.1f*q),stroke,.6f,
                .12f-.05f*q,.10f-.13f*q,-.10f,0,.09f});
            whales.push_back({{800+176*q+4*sinf(p*2.7f),716+14*max(0.f,-q)+lift*1.42f-15*sinf(q*.8f+.6f)},232-7*q,-.07f+.07f*cosf(1.2f*q+1),p*2.7f+.9f,.9f,
                .10f,.10f-.06f*q,-.08f});
            break;}
        case 7:{
            // Out of the light, and straight back: the lantern, the dome, the
            // tower, the sea, and then the glass that holds them. The distance
            // grows by equal ratios, so every scale gets the same time.
            const float s=clamp((t-43.55f)/7.02f),k=mix(smooth(s),1-powf(1-s,2.6f),ss(0,.7f,s)),e=mix(k,1-sq(1-k),.30f);
            const V from=V{.10f,-.10f,1},to=V{15.7f,.9f,93};
            const float d=1.2f*powf(101.5f/1.2f,e)*(1+.012f*ss(46,51.5f,t));       // it never quite stops
            eye=KEPT+norm(mix(from,to*(1/93.f),ss(.35f,.95f,e)))*d;
            lens=2040;lamp={mix(960.f,715.f,ss(.42f,.97f,e)),mix(408.f,306.f,ss(.30f,.90f,e))};
            flood=sq(ss(.85f,0,local));city=1;gate=1;
            power=.62f+.25f*flood+flash*1.5f;turn=2.15f+.42f*(t-43.5f);
            answer=.75f*ss(48.9f,49.6f,t);
            whales.push_back({{1440,400},960,-.05f,p*2.1f,.6f,.05f,-.05f,-.10f,0,.09f});
            whales.push_back({{1120,405},420,.04f,p*2.7f+.9f,.9f,.10f,.05f,-.08f});
            // The one outside the window is larger than the room.
            whales.push_back({{1180+175*(t-48.3f),470-8*(t-48.3f)},2300,-.03f,p*.8f,.5f,.06f,.05f,-.05f,0,.09f});
            break;}
        }
    }
    // Camera about the lighthouse. The lamp is the world origin, so the eye
    // follows from its framing.
    View view()const{
        View v;v.F=lens;v.center={960,horizon};
        if(shot==7){                                 // level lens, shifted to hold the lamp where it is wanted
            const V q=KEPT-eye;
            v.eye=eye;v.center={lamp.x+lens*q.x/q.z,lamp.y-lens*q.y/q.z};return v;
        }
        float d=lens/size;
        v.right={cosf(yaw),0,-sinf(yaw)};v.fwd={-sinf(yaw),0,-cosf(yaw)};
        v.eye=v.fwd*(-d)+v.right*((960-lamp.x)/size)+V{0,-(horizon-lamp.y)/size,0};
        return v;
    }
    float height()const{return 368-(horizon-lamp.y)/size;}
    float base()const{return lamp.y+368*size;}
    static float line_y(){return 640;}               // breach entry point
    float fade()const{return ss(0,1.35f,t)*ss(50.95f,50.10f,t);}
};
