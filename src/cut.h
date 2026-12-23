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
// The last move. The sea of shot 7 does not stop: the lens draws straight back
// from it, and a bottle closes round it from beyond the edges of the frame. The
// move is laid out in the picture first. How large the tower and the city stand
// in the glass follows from that, so the first frame here is the frame before it,
// the world all but holds still while the walls come in, and only then recedes.
// Lengths are centimetres. The bottle stands on the y axis, its sea at y = 0.
struct Pull {
    static constexpr float FROM=43.5f;              // the first frame, on the clock that leaves the ride out
    static constexpr float PACE=.5f;                // how fast the move goes by; the sea and the whales keep their own time
    static constexpr float NEAR=15.5f,FAR=99.6f;    // from the lens to the middle of the bottle
    static constexpr float KT0=.565f*(NEAR+1)/1500,KT1=1/54.f,KC0=(NEAR-.2f)/2170,KC1=1/78.f;
    static constexpr P HEART={477,-420};            // the great bell, in the city's own plan
    float e,F,KT,KC,yaw;                            // share of the way, in equal ratios; lens; the two scales; the tower's turn
    P centre,lamp;                                  // the principal point; the lamp in the picture
    V eye,kept,town,street,moon;                    // lens, lamp and city in the bottle; the lens in the city's units; the moon
    float disc,glass,water,traced,shown;            // the moon's radius; what the walls bend so far; the real interior; the room
    float clock;                                    // the time of the move itself, for all that hangs on it
    static float ratio(float a,float b,float f){return a*powf(b/a,f);}
    // How far the lens has drifted since the farewell began, a little at a time.
    static float drift(float seconds){return (seconds-36)/(9+1.2f*RIDE);}
    explicit Pull(float seconds){
        const float late=seconds-RIDE,t=clock=late<FROM?late:FROM+(late-FROM)*PACE,s=clamp((t-FROM)/6.2f),u=drift(seconds);
        // One ease: away gently, never in a hurry, and a long settling.
        e=mix(smooth(s),1-powf(1-s,1.8f),ss(0,.9f,s));
        const float x=1.25f*e,k=.15f,f=x<1-k?x:x<1+k?x-sq(x-1+k)/(4*k):1;       // the scales settle before the lens does
        const float ez=ratio(NEAR,FAR,e),d=ez+1;
        F=mix(1500.f,2040.f,e);KT=ratio(KT0,KT1,f);KC=ratio(KC0,KC1,f);
        yaw=mix(.20f-.03f*u,.30f,ss(.1f,.95f,e));
        centre={960+94*ss(.5f,1,e),286};
        const float above=6.76f+150.4f*powf(e,.75f);                              // the lens over the water, in pixels at the tower
        kept={mix(-3.92f,-2.7f,f),-SEA*KT-.05f*f,-1};
        lamp.x=mix(610-8*u,715.f,ss(.2f,1,e));
        eye={kept.x+(centre.x-lamp.x)*d/F,above*d/F,ez};
        lamp.y=centre.y+F*(eye.y-kept.y)/d;
        town={mix(3.08f,2.3f,f)-HEART.x*KC,mix(-4.66f,-8.68f,ss(0,.5f,e)),.2f-HEART.y*KC};
        // The moon keeps its place in the frame at first, then in the bottle.
        const float far=NEAR+2.6f;
        moon=mix(V{(500-30*u)/1500*far,.0744f+210.f/1500*far,-2.6f},V{3.6f,8.8f,-2.6f},ss(.02f,.9f,e));
        disc=mix(46.f/1500*far,.76f,ss(.02f,.9f,e));
        eye=kept+(eye-kept)*(1+.012f*ss(46,51.5f,t));                              // it never quite stops
        street=(eye-town)/KC;
        glass=ss(43.55f,44.5f,t);water=ss(43.7f,45.9f,t);traced=ss(44.8f,45.7f,t);    // by then the tallest roof is under
        shown=ss(17.5f,46,ez);
    }
    // The row where the water in the glass ends, against its far wall.
    float brink()const{return centre.y+F*eye.y/(eye.z+8.7f);}
    // Where the water meets the near wall, down a column of the picture.
    float shore(float x)const{
        constexpr float R=8.74f;
        const float a=(x-centre.x)/F,A=1+a*a,B=eye.x*a-eye.z,D=B*B-A*(eye.x*eye.x+eye.z*eye.z-R*R);
        return centre.y+F*eye.y/((-B-sqrtf(max(0.f,D)))/A);
    }
};
struct View {
    V eye={},right={1,0,0},fwd={0,0,-1};
    float F=1600;P center={960,400};
    V ray(float x,float y)const{return norm(right*((x-center.x)/F)+V{0,(center.y-y)/F,0}+fwd);}
    V local(V d)const{return{dot(d,right),d.y,dot(d,fwd)};}
    P project(V p)const{V q=local(p-eye);q.z=max(q.z,1.f);return{center.x+F*q.x/q.z,center.y-F*q.y/q.z};}
};
struct Cut {
    static constexpr int marks[]={0,144,252,360,540,684,864,1044+RIDE*FPS,COUNT};
    static constexpr const char* names[]={"Open water","The call","Undertow","Breach","Iris","The passing","The second sea","The bottle"};
    int frame,shot;
    bool held=false;                                // shot 7 still running, for the inside of the glass in shot 8
    float t,u,local,late,close;                     // `late` leaves the ride out: the clock of the sign. `close` is that of the last seconds
    float skyX=0,skyY=0,horizon=560;
    P lamp={2000,0},moon={-400,0};
    float size=0,lens=1600,yaw=0,beam=0,turn=0,power=0,flash=0,answer=0,clear=0,rain=1;
    float radius=0,foam=0;
    Pull pull;
    // Underwater state. `line` is the lens waterline in the split shot.
    float line=-1e4f,city=0,gate=0;
    float berth=1;                                  // how bright the lock is: it goes down behind the bathysphere
    float neon=1,mark[2]={.07f,.07f};                 // the names in the city; the lamps on the depth plates
    float front=1e9f,teal=0;                        // how far from the great bell the lamps are lit; the first light, before them
    View town;
    vector<Whale> whales;
    float note(float onset,float sustain=.35f)const{
        return ss(onset-.09f,onset+.025f,t)*ss(onset+sustain+.25f,onset+sustain-.11f,t);
    }
    bool under()const{return shot==2||shot==4||shot==5;}
    // The optic turns one panel per beat. A panel is square-on to the lens at
    // every note of the call, so the flash is the mechanism, not an overlay.
    float spin()const{return yaw+(t-6.75f)/.75f*PI/3;}
    Cut(int f,bool sea=false):frame(f),shot(0),t(f/float(FPS)),late(f/float(FPS)-RIDE),close(late-DRAW),pull(f/float(FPS)){
        while(shot<7&&f>=marks[shot+1])shot++;
        if(sea&&shot==7){held=true;shot=6;}
        local=t-marks[shot]/float(FPS);
        u=(f-marks[shot])/float(marks[shot+1]-marks[shot]);
        flash=note(6.75f)+note(7.5f)+note(9,.73f)+note(37.5f)+note(38.25f)+note(39.75f,.7f)+note(46.5f+RIDE+DRAW)+note(47.25f+RIDE+DRAW)+note(48.75f+RIDE+DRAW,.7f);
        // Her answer swells into each note and out of it. An iris is not a shutter.
        auto swell=[&](float onset,float sustain){return ss(onset-.30f,onset+.02f,t)*ss(onset+sustain+.45f,onset+sustain-.11f,t);};
        answer=min(1.f,swell(24,.40f)+swell(24.75f,.5f)+swell(26.25f,1.05f));
        clear=ss(10,36,t);rain=1-.98f*ss(14,35,t);
        turn=1.85f*cosf(t*.88f-.2f);
        beam=-.030f+.026f*cosf(t*.54f);
        power=.36f+flash*2.2f+.1f*cosf(1.9f*t);
        berth=mix(1.f,.2f,ss(41.8f,45.5f,t));
        float p=t*1.08f;
        switch(shot){
        case 0:
            horizon=508-6*u;skyX=52*u;skyY=10*u;
            size=.90f+.085f*u;lamp={1395-168*u,246-14*u};lens=1650;yaw=-.44f+.05f*u;
            turn=-1.36f+2.72f*u;power=.8f+.22f*cosf(5*u);
            break;
        case 1:{
            // Pull straight back off the optic until the guardian who carries
            // it is revealed, seen from the height of her girdle.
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
            break;}
        case 6:{
            // Open on the farewell above the surface, then sink the lens until
            // the waterline divides the frame.
            const float u=Pull::drift(t);
            float k=smooth(clamp((t-36.15f)/3.45f)),lift=356*(1-k);
            horizon=286+lift;line=352+lift*1.42f;
            size=.565f+.10f*(1-k);lens=1500;yaw=-.20f+.03f*u;
            lamp={610-8*u,horizon-52*(size/.565f)-(316-52)*size};
            skyX=41*u;skyY=lift*.35f;
            moon={1460-30*u,76+lift*.55f};radius=46;
            power=.62f+flash*1.7f+.55f*bell((late-42)/.13f);turn=swung();beam=-.05f+.02f*cosf(5*u);
            gate=ss(39.2f,40.6f,t);
            // The city keeps dark until the bathysphere has come round the rock.
            // Turquoise first, in the water; then the lamps, from the bell outward.
            city=.025f*ss(37,39.5f,t)+.255f*ss(50.8f,54.0f,t)+.72f*ss(53.2f,58.2f,t);
            front=t<59.5f?2900*smooth((t-52.8f)/5.8f)*ss(52.6f,53.2f,t)-1:1e9f;teal=ss(50.9f,53,t)*ss(58,54.4f,t);
            neon=clamp((t-55.7f)/2.2f);
            for(int k=0;k<2;k++){const float on=k?46.15f:43.35f;mark[k]=t<on?0:(t<on+.09f||(t>on+.17f&&t<on+.22f)?.5f:1.f)*mix(1.f,.07f,ss(on+3,on+5.5f,t));}
            town.F=1500;town.eye={40,735,1750};town.center={960,330+lift*1.42f};
            // She passes behind the bathysphere, right across the frame, and is
            // gone behind the near rank before the sign comes up. The calf is
            // slower, and crosses the great bell under the title.
            const float q=t-52.9f,stroke=p*2.1f,on=t-63,far=1328+104*on+72*ramp(-1,1,on);
            whales.push_back({{1340+318*q+9*sinf(stroke),500-26*sinf(q*.42f+.3f)},860-14*q,-.04f+.05f*cosf(.8f*q),stroke,.6f,
                .16f-.05f*q,.12f-.06f*q,-.10f,0,.09f});
            whales.push_back({{far+4*sinf(p*2.7f),706-15*sinf(on*.55f+.6f)},232+5*clamp(-on,0,9),-.07f+.07f*cosf(.8f*on+1),p*2.7f+.9f,.9f,
                .10f,.10f-.03f*on,-.08f});
            if(held)recede();
            break;}
        case 7:{
            lens=pull.F;lamp=pull.lamp;city=1;gate=1;
            power=.62f+flash*1.7f;turn=swung();
            answer=.75f*ss(48.9f,49.6f,close);
            whales.push_back({{1440,400},960,-.05f,p*2.1f,.6f,.05f,-.05f,-.10f,0,.09f});
            whales.push_back({{1120,405},420,.04f,p*2.7f+.9f,.9f,.10f,.05f,-.08f});
            break;}
        }
    }
    // The beam goes once round while the bathysphere is on its way, and is across
    // the letters on the title chord. A little faster once the walls are in.
    float swung()const{const float s=max(0.f,late-43.5f);return 2.15f-(t-36)*((.867f+TAU)/(6+RIDE))-.16f*(s-1+expf(-s));}
    // Shot 7 seen from the lens of shot 8, for as long as it shows in the glass.
    void recede(){
        const float a=ss(43.5f,44.6f,pull.clock),d=pull.eye.z-pull.kept.z;
        lens=pull.F;size=lens*pull.KT/d;lamp=pull.lamp;horizon=pull.centre.y;yaw=-pull.yaw;
        const float shore=pull.shore(960);
        line=.5f*(352+shore+sqrtf(sq(352-shore)+sq(20*a*ss(45.25f,44.55f,pull.clock))));                       // it stays until the real one has come down to it
        town.F=pull.F;town.eye=pull.street;town.center=pull.centre;
        town.center.y+=44*(1-a);town.eye.y+=44*(1-a)*(pull.street.z+420)/pull.F;
        const V q=pull.moon-pull.eye;
        moon={pull.centre.x-pull.F*q.x/q.z,pull.centre.y+pull.F*q.y/q.z};radius=-pull.F*pull.disc/q.z;
    }
    // Camera about the lighthouse. The lamp is the world origin, so the eye
    // follows from its framing.
    View view()const{
        View v;v.F=lens;v.center={960,horizon};
        if(shot==7){                                 // level lens, shifted to hold the lamp where it is wanted
            v.eye=pull.eye;v.center=pull.centre;return v;
        }
        float d=lens/size;
        v.right={cosf(yaw),0,-sinf(yaw)};v.fwd={-sinf(yaw),0,-cosf(yaw)};
        v.eye=v.fwd*(-d)+v.right*((960-lamp.x)/size)+V{0,-(horizon-lamp.y)/size,0};
        return v;
    }
    float height()const{return 368-(horizon-lamp.y)/size;}
    float base()const{return lamp.y+368*size;}
    static float line_y(){return 640;}               // breach entry point
    float fade()const{return ss(0,1.35f,t)*ss(50.95f,50.10f,close);}
};
