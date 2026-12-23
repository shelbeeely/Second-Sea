#pragma once
#include "flask.h"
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
    float among=-440;            // in the farewell, how far north in the city she swims: what stands south of that hides her
};
// A level camera with lens shift, so towers stay plumb. `center` is the
// principal point: its row is the true horizon.
constexpr float SEA=-368;            // mean sea level in the lighthouse's own frame
// The last move. The sea of the farewell does not stop: the lens draws straight back
// from it, and a bottle closes round it from beyond the edges of the frame. The
// move is laid out in the picture first. How large the tower and the city stand
// in the glass follows from that, so the first frame here is the frame before it,
// the world all but holds still while the walls come in, and only then recedes.
// Lengths are centimetres; for the bottle itself see flask.h.
struct Pull {
    static constexpr float FROM=43.5f;              // the first frame, on the clock that leaves the ride out
    static constexpr float PACE=.5f;                // how fast the walls come in; the sea and the whales keep their own time
    static constexpr float NEAR=8.5f,MID=21,FAR=97; // from the lens to the middle of the bottle: at first, held close, and at the end
    static constexpr float CLOSE=49,LEAVE=51.2f,WHOLE=54.7f;                       // held close from and to; all of the bottle from then on
    static constexpr float KT0=.565f*(NEAR+1)/1500,KT1=Kept::TOWER,KC0=(NEAR-.2f)/2170,KC1=Kept::CITY;
    static constexpr float KS0=.92f*(NEAR-3)/1500,KS1=.0046f;                      // a unit of the sign, which hangs close behind the front pane
    static constexpr P HEART={477,-420};            // the great bell, in the city's own plan
    float F,KT,KC,KS,yaw;                           // lens; the three scales; the tower's turn
    P centre,lamp;                                  // the principal point; the lamp in the picture
    V eye,kept,town,street,moon,sign;               // lens, lamp and city in the bottle; the lens in the city's units; the moon; the water under the sign
    float disc,glass,water,traced,shown;            // the moon's radius; what the walls bend so far; the real interior; the room
    float hung;                                     // the sign hangs over the water as the bottle has it, and not as the open sea had it
    float clock;                                    // the time of the closing walls, for all that hangs on them
    static float ratio(float a,float b,float f){return a*powf(b/a,f);}
    // How far the lens has drifted since the farewell began, a little at a time.
    static float drift(float seconds){return (seconds-36)/(9+1.2f*RIDE);}
    explicit Pull(float seconds){
        const float late=seconds-RIDE,t=clock=late<FROM?late:FROM+(late-FROM)*PACE,u=drift(seconds);
        // Two eases, in equal ratios. The first draws back until sign, lighthouse, mountain
        // and city fill the glass, and rests there to be read. The second lets go of all
        // that, and there is a bottle on a table by a window.
        const float s=clamp((late-FROM)/(CLOSE-FROM)),a=mix(smooth(s),1-powf(1-s,1.8f),ss(0,.9f,s)),q=clamp((late-LEAVE)/(WHOLE-LEAVE)),b=q*q*q*(q*(q*6-15)+10);
        const float f=ss(FROM,47.6f,late);                                         // the scales settle before the lens does
        const float ez=NEAR*powf(MID/NEAR,a)*powf(FAR/MID,b);
        F=mix(mix(1500.f,1750.f,a),2040.f,b);KT=ratio(KT0,KT1,f);KC=ratio(KC0,KC1,f);KS=ratio(KS0,KS1,f);
        yaw=mix(.20f-.03f*u,.14f,ss(.1f,.95f,a));
        centre={mix(mix(960.f,930.f,ss(.3f,1,a)),900.f,b),mix(mix(286.f,240.f,a),300.f,b)};
        const float above=mix(6.76f+84*powf(a,.75f),186.f,b);                      // the lens over the water, in pixels at the tower
        kept={mix(-2.257f,-2.60f,f),-SEA*KT-.02f*f,mix(-1.f,-1.55f,f)};
        const float d=ez-kept.z;
        lamp.x=mix(mix(610-8*u,688.f,ss(.2f,1,a)),700.f,b);
        eye={kept.x+(centre.x-lamp.x)*d/F,above*d/F,ez};
        lamp.y=centre.y+F*(eye.y-kept.y)/d;
        const V end=Kept::place(HEART);
        town={mix(1.671f,end.x,ss(FROM,46.4f,late))-HEART.x*KC,mix(-2.528f,end.y,f),mix(.2f,end.z,f)-HEART.y*KC};
        // It fits as it hangs, and only eases over from under the lamp.
        sign={mix(1.05f,1.25f,f),0,3};hung=ss(43.5f,44.7f,t);
        // The moon keeps its place in the frame at first, then in the bottle.
        const float far=NEAR+2;
        moon=mix(V{(500-30*u)/1500*far,6.76f*(NEAR+1)/1500+210.f/1500*far,-2},V{2.75f,3.65f,-2},ss(.02f,.9f,a));
        disc=mix(46.f/1500*far,.40f,ss(.02f,.9f,a));
        eye=kept+(eye-kept)*(1+.035f*ss(CLOSE-1.5f,LEAVE+1,late)+.012f*ss(WHOLE-1,57.5f,late));      // it never quite stops
        street=(eye-town)/KC;
        glass=ss(43.55f,44.5f,t);water=ss(43.7f,45.9f,t);traced=ss(44.8f,45.7f,t);    // by then the tallest roof is under
        shown=ss(11,21,ez);
    }
    // The row where the water in the glass ends, against its far wall.
    float brink()const{return centre.y+F*eye.y/(eye.z+Flask::BODY.front(0)-WALL);}
    // Where the water meets the near wall, down a column of the picture.
    float shore(float x)const{
        const float a=(x-centre.x)/F,w=Flask::BODY.side(0)-WALL,d=Flask::BODY.front(0)-WALL,c=w+d-Flask::BODY.cut;
        float far=eye.z-d;                                                        // the front pane, the sides and the corners between them
        for(int s:{-1,1})if(a*s<0){far=max(far,(w-eye.x*s)/(a*s));far=max(far,(c-eye.x*s-eye.z)/(a*s-1));}
        return centre.y+F*eye.y/min(far,eye.z);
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
    // The fifth stands for the gap the film steps over: see core.h.
    static constexpr int marks[]={0,144,252,360,540,GAP,GAP+SKIPPED,1044+RIDE*FPS,COUNT};
    static constexpr const char* names[]={"Open water","The call","Undertow","Breach","Iris","","The second sea","The bottle"};
    int frame,shot;
    bool held=false;                                // the farewell still running, for the inside of the glass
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
    float arch[5]={.8f,.8f,.8f,.8f,1};                // the words on the four arches of the entrance; its lamps and its chamber
    View town;
    vector<Whale> whales;
    float note(float onset,float sustain=.35f)const{
        return ss(onset-.09f,onset+.025f,t)*ss(onset+sustain+.25f,onset+sustain-.11f,t);
    }
    bool under()const{return shot==2||shot==4;}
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
            // The city that stood in her eye a moment ago is alight down there from
            // the first frame. It comes up to its full strength, and the names in it
            // come on, once the bathysphere is round the rock.
            city=.70f+.30f*ss(50.8f,58.2f,t);
            neon=t<52.5f?.246f*clamp((t-47.9f)/1.4f):min(1.f,.252f+.3365f*(t-52.5f));    // FINLEY as it comes by, the others a beat apart as it turns at the statue
            for(int k=0;k<2;k++){const float on=k?44.95f:42.75f;mark[k]=t<on?0:(t<on+.09f||(t>on+.17f&&t<on+.22f)?.5f:1.f)*mix(1.f,.07f,ss(on+3,on+5.5f,t));}
            // Each arch lights as it comes to it, a beat apart, and stays: at the end the whole sentence stands there.
            for(int k=0;k<4;k++){const float on=55.5f+.75f*k-.12f;arch[k]=t<on?0:(t<on+.08f||(t>on+.15f&&t<on+.19f)?.45f:1.f)*(1+.5f*expf(-(t-on)/.35f))*mix(1.f,.8f,ss(60,63,t));}
            arch[4]=.16f+.30f*ss(52.8f,55.2f,t)+.54f*ss(56.8f,57.7f,t)+.30f*bell((t-59)/.45f);
            town.F=1500;town.eye={40,735,1750};town.center={960,330+lift*1.42f};
            // The one time she is seen whole. She goes right across the frame behind
            // the bathysphere, turning from her back to her belly, and the city
            // lights up under her. She is gone behind the near rank before the sign
            // comes up. The calf comes out from behind the mountain when she has gone, high up
            // among the towers. It dives through the searchlights and passes behind Olympus Heights.
            const float q=t-48,by=ss(0,11.5f,q),stroke=1.458f*(t-52.5f)-PI/2,on=t-54.6f,down=ss(1.5f,8.5f,on);
            whales.push_back({{267*q+9*sinf(stroke),526-12*by-20*sinf(q*.42f+.3f)},1230-60*by,-.05f+.05f*cosf(.62f*q),stroke,.55f,
                -.14f+.28f*by,.34f-.52f*by,.44f-.62f*by,0,.10f});
            whales.push_back({{752+66*on+1.1f*max(0.f,on)*on+4*sinf(p*2.7f),418+58*down+9*sinf(on*.5f)},268-10*down,.27f-.21f*ss(5,10.5f,on)+.03f*sinf(.8f*on),p*2.7f+.9f,.9f,
                .10f+.10f*sinf(on*.45f),.42f-.26f*down,.16f-.14f*down,0,.07f,0,-1010});
            if(held)recede();
            break;}
        case 7:{
            lens=pull.F;lamp=pull.lamp;city=1;gate=1;
            power=.62f+flash*1.7f;turn=swung();
            answer=.75f*ss(48.9f,49.6f,close);
            for(int k=0;k<2;k++){                                                 // drawn as they lie to the lens; bottle.h hangs them where they swim
                const V a=swims(k,late),go=swims(k,late+.05f)-a;const float yaw=atan2f(go.z,go.x),climb=-.7f*go.y/go.x;
                whales.push_back(k?Whale{{1120,405},420,.03f+climb,p*2.7f+.9f,.9f,.10f,yaw,-.08f}:Whale{{1440,400},960,-.03f+climb,p*2.1f,.6f,.05f,yaw,-.10f,0,.09f});
            }
            break;}
        }
    }
    // Where the mother and the calf have their noses in the bottle: out from behind
    // the rock, a little nearer all the time, and over the city.
    static constexpr float SWIM=330;                 // a centimetre of them, in the pixels they are drawn in
    static V swims(int k,float late){
        const float w=late-47;
        return k?V{-2.3f+(.42f-.009f*w)*w,-.62f+.05f*sinf(w*.9f+2),-1.9f+(.13f-.005f*w)*w}:V{-1.35f+(.60f-.018f*w)*w,-1.12f+.06f*sinf(w*.55f+.6f),-1.55f+(.10f-.004f*w)*w};}
    // The beam goes once round while the bathysphere is on its way, and is across
    // the letters on the title chord. A little faster once the walls are in.
    float swung()const{const float s=max(0.f,late-43.5f);return 2.15f-(t-36)*((.867f+TAU)/(6+RIDE))-.16f*(s-1+expf(-s));}
    // The farewell seen from the lens of the last shot, for as long as it shows in the glass.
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
