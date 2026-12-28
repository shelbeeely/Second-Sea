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
    float among=-440;            // in the farewell, how far north in the city she swims: what stands south of that hides her
    float gone=0;                // how far the haze has taken her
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
    static constexpr float NEAR=8.5f,MID=16.2f,FAR=97; // from the lens to the middle of the bottle: at first, held close, and at the end
    static constexpr float CLOSE=49,LEAVE=51.2f,WHOLE=54.7f;                       // held close from and to; all of the bottle from then on
    // One scale for the lighthouse, the sign and the city, in every frame.
    // Each stands as far behind the glass as makes it the size that it had on the open sea, and
    // from then on nothing moves against the rest. While the walls come in, all of it together goes
    // down to the size that it has in the bottle, about a point on the water in the middle.
    static constexpr float TOWER=NEAR-Kept::PLAN*1500/.565f,SIGN=NEAR-Kept::PLAN*1500/.92f;
    static constexpr P HEART={477,-420};            // the great bell, in the city's own plan
    float F,KT,KC,KS,yaw;                     // lens; the scale; the tower's turn
    P centre,lamp;                                  // the principal point; the lamp in the picture
    V eye,kept,town,street,sign;                    // lens, lamp and city in the bottle; the lens in the city's units; the water under the sign
    float glass,water,traced,shown;                 // what the walls bend so far; the real interior; the room
    float over;                                     // the lens over the sign goes over to where it is above the bottle
    float hung;                                     // how far the sign has gone back down into the sea, from where it hung
    float clock;                                    // the time of the closing walls, for all that hangs on them
    // In the bottle everything but the lamp comes to a stop, just as the lens comes to rest.
    // `still` is the time in there. And while the lens rests, held close (1) and at the end (2),
    // it rests entirely: Plate::bottle draws nothing twice that has not changed.
    static constexpr float CALM=47.2f;
    float still;int rest;
    static float ratio(float a,float b,float f){return a*powf(b/a,f);}
    // How far the lens has drifted since the farewell began, a little at a time.
    static float drift(float seconds){return (seconds-36)/(9+1.2f*RIDE);}
    explicit Pull(float seconds){
        const float now=seconds-RIDE;rest=now>=CLOSE&&now<=LEAVE?1:now>=WHOLE?2:0;
        {const float k=clamp((now-CALM)/(CLOSE-CALM));still=min(seconds,CALM+RIDE)+(CLOSE-CALM)*(k-k*k*k+.5f*k*k*k*k);}
        const float late=rest==1?CLOSE:rest==2?WHOLE:now;seconds=late+RIDE;const float t=clock=late<FROM?late:FROM+(late-FROM)*PACE,u=drift(seconds);
        // Two eases, in equal ratios. The first draws back until sign, lighthouse, mountain
        // and city fill the glass, and rests there to be read. The second lets go of all
        // that, and there is a bottle on a table by a window.
        const float s=clamp((late-FROM)/(CLOSE-FROM)),a=mix(smooth(s),1-powf(1-s,1.8f),ss(0,.9f,s)),q=clamp((late-LEAVE)/(WHOLE-LEAVE)),b=q*q*q*(q*(q*6-15)+10);
        const float f=ss(FROM,46.f,late);                                          // what little still has to settle does so before the lens
        const float ez=NEAR*powf(MID/NEAR,a)*powf(FAR/MID,b);
        F=mix(mix(1500.f,1750.f,a),2040.f,b);const float less=ratio(1,Kept::SMALL,f);KT=KC=KS=Kept::PLAN*less;
        const V bell={1.67337f,0,.21756f},mid=(Kept::place(HEART)-bell*Kept::SMALL)*(1/(1-Kept::SMALL));       // so that the city ends up where it was cut to stand
        auto held=[&](V p){return V{mid.x+(p.x-mid.x)*less,p.y*less,mid.z+(p.z-mid.z)*less};};
        yaw=mix(.20f-.03f*u,.14f,ss(.1f,.95f,a));
        centre={mix(mix(960.f,930.f,ss(.3f,1,a)),900.f,b),mix(mix(286.f,240.f,a),300.f,b)};
        const float above=mix(6.76f+84*powf(a,.75f),186.f+UP*2040/FAR,b);                      // the lens over the water, in pixels at the tower
        kept=held({-2.404f,0,TOWER});kept.y=-SEA*KT-.02f*f;
        const float d=ez-kept.z;
        lamp.x=mix(mix(610-8*u,688.f,ss(.2f,1,a)),721.f,b);
        eye={kept.x+(centre.x-lamp.x)*d/F,above*d/F,ez};
        lamp.y=centre.y+F*(eye.y-kept.y)/d;
        town=held({bell.x,mix(-2.51567f,Kept::GROUND/Kept::SMALL,f),bell.z});town.x-=HEART.x*KC;town.z-=HEART.y*KC;
        // It fits as it hangs, and only eases over from under the lamp.
        sign=held({1.19f,0,SIGN});over=ss(43.5f,44.7f,t);hung=ss(44.3f,46.1f,late);
        street=(eye-town)/KC;
        glass=ss(43.55f,44.5f,t);water=ss(43.7f,45.9f,t);traced=ss(44.8f,45.7f,t);    // by then the tallest roof is under
        shown=ss(11,MID,ez);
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
    V up={0,1,0};
    float F=1600;P center={960,400};
    V ray(float x,float y)const{return norm(right*((x-center.x)/F)+up*((center.y-y)/F)+fwd);}
    V local(V d)const{return{dot(d,right),dot(d,up),dot(d,fwd)};}
    P project(V p)const{V q=local(p-eye);q.z=max(q.z,1.f);return{center.x+F*q.x/q.z,center.y-F*q.y/q.z};}
};
struct Cut {
    // Those without a name stand for stretches of the clock that are not in the film: see core.h.
    static constexpr int marks[]={0,CALL,252,360,540,684,WIDE,1044+RIDE*FPS,COUNT};
    static constexpr const char* names[]={"","The call","Undertow","","Iris","","The second sea","The bottle"};
    bool opens;                                     // the lamp, close up: the storm sea before the lens has drawn back
    int frame,shot;                                 // for the lamp, those of the take it opens
    float beat;                                     // the clock of the strikes and the notes. It is `t` everywhere but at the lamp
    float clockFrame;                               // the same with its fraction
    bool held=false;                                // the farewell still running, for the inside of the glass
    float t,u,local,late,close;                     // `late` leaves the ride out: the clock of the sign. `close` is that of the last seconds
    float skyX=0,skyY=0,horizon=560;
    P lamp={2000,0},sun={-400,0};
    float size=0,lens=1600,yaw=0,beam=0,turn=0,power=0,flash=0,answer=0,clear=0,rain=1;
    float radius=0;
    Pull pull;
    // Underwater state. `line` is the lens waterline in the split shot.
    float line=-1e4f,city=0,gate=0;
    float cover=0;                                  // how far the clouds have drawn over the sun
    float glow=-1;                                  // the light the city sends up, seen before the city is: `city` itself unless a shot says otherwise
    float berth=1;                                  // how bright the lock is: it goes down behind the bathysphere
    float neon=1,mark[2]={.07f,.07f};                 // the names in the city; the lamps on the depth plates
    float arch[5]={.8f,.8f,.8f,.8f,1};                // the words on the four arches of the entrance; its lamps and its chamber
    View town;
    vector<Whale> whales;
    static constexpr float LAMP=36*12.2f;            // the lamp's glass as it is first seen, in pixels from its middle
    float note(float onset,float sustain=.35f)const{
        return ss(onset-.09f,onset+.025f,beat)*ss(onset+sustain+.25f,onset+sustain-.11f,beat);
    }
    float near=0;                                   // how far the lens has gone into her eye
    P iris;                                         // its middle
    float turning=0;                                // how far the eye has become the lamp: first the pupil, then the glass
    float kindle=0;                                 // the small flash with which the lamp takes over
    float day=0;                                    // the grey light of a winter's day over the sea
    float wind=0;                                   // cold wind, that takes the tops off the waves
    float gale=0;                                   // how much of the storm is left over the wide sea
    const char* name()const{return names[opens?1:shot];}
    bool under()const{return shot==2||shot==4;}
    // The optic turns one panel per beat. A panel is square-on to the lens at
    // every note of the call, so the flash is the mechanism, not an overlay.
    // The lamp has one of its lenses square on us when its scene begins, and holds it there until then.
    // `OPENS` is a whole number of beats, so the notes fall on the same panels by either clock.
    float spin()const{return yaw+(max(t,25.5f)-6.75f)/.75f*PI/3;}
    // `as` is 1 for the lamp before its scene begins: her eye turns into it.
    Cut(float f,bool sea=false,int as=-1):opens(as==1||(f>=marks[1]&&f<marks[2])),frame(int(f)+(opens?OPENS:0)),shot(0),beat(f/float(FPS)),clockFrame(f+(opens?OPENS:0)),t(clockFrame/float(FPS)),late(t-RIDE),close(late-DRAW),pull(t){
        while(shot<7&&clockFrame>=marks[shot+1])shot++;
        if(opens)shot=6;
        if(shot==4||opens){
            // In frames from the join. It is up in five frames and gone before the first bolt.
            const float j=(beat-(shot==4?28.5f:6.f))*24;kindle=j<-5?ss(-10,-5,j):expf(-(j+5)/3.3f)*ss(15,8,j);
        }
        if(sea&&shot==7){held=true;shot=6;}
        local=shot==6?t-36:t-marks[shot]/float(FPS);
        u=(clockFrame-marks[shot])/float(marks[shot+1]-marks[shot]);
        flash=note(6.75f)+note(7.5f)+note(9,.73f)+note(37.5f)+note(38.25f)+note(39.75f,.7f)+note(46.5f+RIDE+DRAW)+note(47.25f+RIDE+DRAW)+note(48.75f+RIDE+DRAW,.7f);
        // Her answer swells into each note and out of it. An iris is not a shutter.
        auto swell=[&](float onset,float sustain){return ss(onset-.30f,onset+.02f,beat)*ss(onset+sustain+.45f,onset+sustain-.11f,beat);};
        answer=min(1.f,swell(24,.40f)+swell(24.75f,.5f)+swell(26.25f,1.05f));
        clear=ss(10,36,t);rain=1-.98f*ss(14,35,t);
        if(shot==6){gale=ss(37,32.2f,t);clear=1-gale;rain=.02f+.98f*sq(gale);}      // it moves off while the lens drifts
        turn=1.85f*cosf(t*.88f-.2f);
        beam=-.030f+.026f*cosf(t*.54f);
        power=.36f+flash*2.2f+.1f*cosf(1.9f*t);
        berth=mix(1.f,.2f,ss(41.8f,45.5f,t));
        float p=t*1.08f;
        switch(shot){
        case 2:{
            float k=u*u*(1.6f-.6f*u);
            whales.push_back({{640+1010*u+560*k,690-190*u-600*k},1750.f+620*u,-.16f-.52f*ss(.25f,1,u),p*1.5f,.4f,
                .22f+.25f*u,.42f-.30f*u,-.42f+.10f*u,0,.16f});        // seen from below, turning up
            power=1.15f-.55f*u;
            glow=.20f+.65f*smooth(u);                       // the first of it, long before there is anything to see it come from
            break;}
        case 4:{
            // Framed on the eye itself, with a slow push in.
            float L=7600.f+4600*smooth(u),tilt=-.10f+.09f*u;
            iris={835+70*u,470-26*u-10*sinf(u*PI)};
            // The last note stays alight in it, and the lens goes in until the iris is as large as the
            // lamp of the next scene and stands where that does.
            answer=max(answer,ss(25.95f,26.27f,t));near=ss(25.9f,28.05f,t);turning=ss(27.05f,28.25f,t);
            L*=powf(LAMP/(.70f*.0088f*12200),near);
            {const float a=L*.0088f;const P gaze={(.17f+.055f*cosf(.81f*t)+.05f*answer)*a,(.02f+.030f*sinf(t*.9f))*a};iris=mix(iris,P{960,418}-gaze,near);}
            const P eye=iris;
            whales.push_back({eye-rot(P{-.2312f,.0318f},tilt)*L,L,tilt,p,.45f+answer*.8f});
            city=ss(.12f,1,u);power=.5f+flash;
            glow=mix(.85f,1.f,city);                        // on from there over the cut, until the city itself takes over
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
            // The clouds close over the sun before the walls come in: there is none in the bottle.
            sun={1460-30*u,76+lift*.55f};radius=28;cover=ss(61.5f,64.3f,t);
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
            // among the towers. It dives through the searchlights, passes behind Olympus Heights and is
            // off into the haze over the abyss: no whale is left when it turns out to be a bottle.
            const float q=t-48,by=ss(0,11.5f,q),stroke=1.458f*(t-52.5f)-PI/2,on=t-54.6f,down=ss(1.5f,8.5f,on);
            whales.push_back({{-60+186*q+5*sinf(stroke),560-46*by-14*sinf(q*.42f+.3f)},452-14*by,-.05f+.05f*cosf(.62f*q),stroke,.55f,
                -.14f+.28f*by,.34f-.52f*by,.44f-.62f*by,0,.10f,755,ss(62.4f,65.2f,t)});
            whales.push_back({{600+42*on-1.3f*sq(max(0.f,-4-on))+.5f*max(0.f,on)*on+1.f*sq(max(0.f,on-6.4f))+1.4f*sinf(p*2.7f),449+34*down+6*sinf(on*.5f)},92-3*down,.12f-.06f*ss(5,10.5f,on)+.02f*sinf(.8f*on),p*2.7f+.9f,.9f,
                .10f+.10f*sinf(on*.45f),.42f-.26f*down,.16f-.14f*down,0,.07f,-1010,ss(62.8f,65.6f,t)});
            day=.86f;wind=.62f*ss(61.f,55.f,t);
            if(held)recede();
            // Before that it was a storm. The lens stands higher and closer to the tower, with the open sea on
            // its left, and drifts over to where it will go down. The storm goes off while it does.
            if(t<37){
                const float a=ss(36.9f,31.2f,t),v=t-30;
                horizon=mix(horizon,508-v,a);line=mix(line,1500.f,a);
                size*=powf((.90f+.014f*v)/.665f,a);lens=mix(lens,1650.f,a);
                lamp=mix(lamp,P{1395-28*v,246-2.4f*v},a);
                skyX=mix(skyX,8.7f*v,a);skyY=mix(skyY,1.7f*v,a);
                turn=mix(turn,-1.36f+.45f*v,a);power=mix(power,.8f+.22f*cosf(.83f*v),a);
                cover=max(cover,ss(36.6f,33.4f,t));
                // It opens on the lamp, as large as her iris was, and draws straight back from there past the
                // guardian who carries it to where the whole tower stands in the sea. By equal ratios, on a
                // straight line, and without a halt: it is under way at the end of the lamp's own scene.
                const float b=1-smooth((t-25.75f)/6.65f);
                size*=powf(LAMP/12.2f/size,b);lens=mix(lens,2300.f,b);yaw=mix(yaw,-.36f,b);
                lamp=mix(lamp,P{960,418},b);horizon=mix(horizon,670.f,b);
                skyX+=264*b;skyY+=162*b;                                    // the lens turns while it does, and the clouds stay where they are
                power=mix(power,.42f,b)+(opens?flash*1.75f:0);
            }
            break;}
        case 7:{
            lens=pull.F;lamp=pull.lamp;city=1;gate=1;cover=1;
            power=.62f+flash*1.7f;turn=swung();
            break;}
        }
        if(glow<0)glow=city;
    }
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
    // It begins under water, out of the dark.
    float fade()const{return (shot==2?ss(10.5f,11.85f,t):1)*ss(50.95f,50.10f,close);}
};
