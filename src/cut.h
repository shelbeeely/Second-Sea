#pragma once
#include "storm.h"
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
constexpr float PILE=8;              // and how much higher it stands at the island: a storm heaps the water up against a shore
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
    static constexpr int marks[]={0,CALL,252,360,540,684,WIDE,COUNT};
    static constexpr const char* names[]={"","The call","Undertow","","City below","","The second sea"};
    bool opens;                                     // the first stretch of the wide storm
    int frame,shot;                                 // for the lamp, those of the take it opens
    float beat;                                     // the clock of the strikes and the notes. It is `t` everywhere but at the lamp
    float clockFrame;                               // the same with its fraction
    float t,u,local,late;                           // `late` leaves the ride out: the clock of the sign
    // The time that really passes, for all that lives by itself: waves, clouds, rain, flakes, the lamp's
    // round and the lightning. It is `t`, unless the film dwells somewhere. `tick` counts its frames, `part` is what is left over.
    float now;int tick;float part;
    // Seconds since the bathysphere came round the rock, for what swims and travels in the city. The story takes its
    // 24 seconds of that at a very uneven pace, and by that clock an animal would hang in the water. Without the
    // ride the story is taken evenly.
    float ride;
    float skyX=0,skyY=0,horizon=560;
    P lamp={2000,0},sun={-400,0};
    float size=0,lens=1600,yaw=0,beam=0,turn=0,power=0,flash=0,answer=0,clear=0,rain=1;
    float radius=0;
    // Underwater state. `line` is the lens waterline in the split shot.
    float line=-1e4f,city=0,gate=0;
    float cover=0;                                  // how far the clouds have drawn over the sun
    float glow=-1;                                  // the light the city sends up, seen before the city is: `city` itself unless a shot says otherwise
    float berth=1;                                  // how bright the lock is: it goes down behind the bathysphere
    float neon=1,mark[2]={.07f,.07f};                 // the names in the city; the lamps on the depth plates
    float arch[5]={.8f,.8f,.8f,.8f,1};                // the words on the four arches of the entrance; its lamps and its chamber
    View town;
    vector<Whale> whales;
    static constexpr float STAYS=1.f;                // how much of the storm stands over the wide shot to the end: it is to look like the owner's painting
    float note(float onset,float sustain=.35f)const{
        return ss(onset-.09f,onset+.025f,beat)*ss(onset+sustain+.25f,onset+sustain-.11f,beat);
    }
    float near=0;                                   // how far the lens has gone into her eye
    P iris;                                         // its middle
    float turning=0;                                // how far the eye has become the lamp: first the pupil, then the glass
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
    // `as` is 1 for the lamp before its scene begins: used by the storm camera.
    // `passed` is the time that really passes, in seconds, where that is not the clock of the story.
    Cut(float f,int as=-1,float passed=-1):opens(as==1||(f>=marks[1]&&f<marks[2])),frame(int(f)+(opens?OPENS:0)),shot(0),beat(f/float(FPS)),clockFrame(f+(opens?OPENS:0)),t(clockFrame/float(FPS)),late(t-RIDE),now(passed<0?t:passed),tick(frame),part(clockFrame-frame){
        if(passed>=0){tick=int(now*FPS+.01f);part=now*FPS-tick;if(part<.01f)part=0;}
        ride=passed<0?(t-40.5f)*3.01f:passed-107;
        // The sign is hauled up as the bathysphere goes in, and then hangs there for as long as it takes to write under it.
        if(passed>=0&&ride>64)late=38+ride-64;

        while(shot<6&&clockFrame>=marks[shot+1])shot++;
        if(opens)shot=6;
        else if(shot==6)beat=now;                    // out on the open sea a strike takes as long as a strike takes
        local=shot==6?t-36:t-marks[shot]/float(FPS);
        u=(clockFrame-marks[shot])/float(marks[shot+1]-marks[shot]);
        flash=note(6.75f)+note(7.5f)+note(9,.73f)+note(37.5f)+note(38.25f)+note(39.75f,.7f);
        // Her answer swells into each note and out of it. An iris is not a shutter.
        auto swell=[&](float onset,float sustain){return ss(onset-.30f,onset+.02f,beat)*ss(onset+sustain+.45f,onset+sustain-.11f,beat);};
        answer=min(1.f,swell(24,.40f)+swell(24.75f,.5f)+swell(26.25f,1.05f));
        clear=ss(10,36,t);rain=1-.98f*ss(14,35,t);
        if(shot==6){gale=mix(STAYS,1.f,ss(37,32.2f,t));clear=.6f*(1-gale);rain=.02f+.98f*sq(gale);}      // it eases while the lens drifts, and stays
        turn=1.85f*cosf(t*.88f-.2f);
        beam=-.030f+.026f*cosf(t*.54f);
        power=.36f+flash*2.2f+.1f*cosf(1.9f*t);
        berth=mix(1.f,.2f,ss(41.8f,45.5f,t));
        switch(shot){
        case 2:{
            power=1.15f-.55f*u;
            glow=.20f+.65f*smooth(u);                       // the first of it, long before there is anything to see it come from
            break;}
        case 4:{
            city=ss(.12f,1,u);power=.5f+flash;
            glow=mix(.85f,1.f,city);                        // on from there over the cut, until the city itself takes over
            break;}
        case 6:{
            // Open on the farewell above the surface, then sink the lens until
            // the waterline divides the frame.
            const float u=drift(t);
            float k=smooth(clamp((t-36.15f)/3.45f)),lift=356*(1-k);
            horizon=286+lift;line=352+lift*1.42f;
            size=.565f+.10f*(1-k);lens=1500;yaw=-.20f+.03f*u;
            lamp={610-8*u,horizon-52*(size/.565f)-(316-52)*size};
            skyX=41*u;skyY=lift*.35f;
            power=.62f+flash*1.7f+.55f*bell((late-42)/.13f);turn=swung();beam=-.05f+.02f*cosf(5*u);
            gate=ss(39.2f,40.6f,t);
            // The city glimpsed through the wreckage is alight down there from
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
            // off into the haze over the abyss.
            const float q=.254f*(ride-20.3f),by=ss(0,11.5f,q),stroke=.9f*ride-PI/2,on=.45f*(ride-47.9f),beat=2*ride,down=ss(1.5f,8.5f,on);
            whales.push_back({{-60+186*q+5*sinf(stroke),560-46*by-14*sinf(q*.42f+.3f)},452-14*by,-.05f+.05f*cosf(.62f*q),stroke,.55f,
                -.14f+.28f*by,.34f-.52f*by,.44f-.62f*by,0,.10f,755,ss(62.4f,65.2f,t)});
            whales.push_back({{600+42*on-1.3f*sq(max(0.f,-4-on))+.5f*max(0.f,on)*on+1.f*sq(max(0.f,on-6.4f))+1.4f*sinf(beat),449+34*down+6*sinf(on*.5f)},92-3*down,.12f-.06f*ss(5,10.5f,on)+.02f*sinf(.8f*on),beat+.9f,.9f,
                .10f+.10f*sinf(on*.45f),.42f-.26f*down,.16f-.14f*down,0,.07f,-1010,ss(62.8f,65.6f,t)});
            cover=veiled(now);                                            // the moon comes and goes in the cloud
            day=0;wind=.62f*ss(61.f,55.f,t);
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
                // Stay wide through all three lightning cues.
                if(opens)power+=flash*1.75f;
            }
            // Seen from outside: the whole tower under its three strokes of lightning, then in over the water to the
            // steps, where he swims in and climbs out. Once he is inside, the lens draws back to where it waits for him.
            const float out=t<36?0:passed<0?1:ss(36.6f,52,now);
            if(out<1){
                const float in=ss(28.45f,32.f,t);
                auto way=[&](float a,float b,float c){return mix(mix(a,b,in),c,out);};
                const float far=expf(way(logf(1000.f),logf(142.f),logf(lens/size))),H=expf(way(logf(64.f),logf(25.f),logf(height())));
                horizon=way(600,560,horizon);lens=way(1290,1330,lens);yaw=way(-.17f,-.10f,yaw);lamp.x=way(1260,470,lamp.x);line=mix(1500.f,line,out);
                size=lens/far;lamp.y=horizon-(368-H)*size;
                // The wreck lies across its way in and back (slick.h), so it goes round it on the west. On the long way back the sky turns with it.
                const float round=.66f*ss(0,.26f,out)*ss(1.02f,.5f,out);yaw-=round+.18f*ss(34.8f,28.45f,t);skyX+=lens*tanf(round);
            }
            // It begins turned to the tail in its fire, and from the cut on it turns to the tower, slowly and evenly, 3.8 degrees
            // a second. The beams stay where they are.
            const float left=clamp(29.65f-t,0,4.15f),a=out>0?0:.067f*(left>1.25f?left-.625f:left*left/2.5f);
            if(a>0){
                const V eye=view().eye;yaw-=a;turn+=a;size=lens/(eye.x*sinf(yaw)+eye.z*cosf(yaw));
                lamp={960-(eye.x*cosf(yaw)-eye.z*sinf(yaw))*size,horizon+eye.y*size};
            }
            moonrise();
            break;}
        }
        if(glow<0)glow=city;
    }
    // Where the moon is in the picture, for the way the lens looks.
    void moonrise(){
        const V m=moonwards(),r={cosf(yaw),0,-sinf(yaw)},f={-sinf(yaw),0,-cosf(yaw)};const float far=dot(m,f);
        if(far<.05f){radius=0;return;}
        sun={960+lens*dot(m,r)/far,horizon-lens*m.y/far};radius=lens*.0047f;
    }
    // The beam goes round by the time that really passes, however long the lens dwells.
    float swung()const{return 2.15f-(now-36)*((.867f+TAU)/(6+RIDE));}
    // How far the lens has drifted since the farewell began, a little at a time.
    static float drift(float seconds){return (seconds-36)/(9+1.2f*RIDE);}
    // Camera about the lighthouse. The lamp is the world origin, so the eye
    // follows from its framing.
    View view()const{
        View v;v.F=lens;v.center={960,horizon};
        float d=lens/size;
        v.right={cosf(yaw),0,-sinf(yaw)};v.fwd={-sinf(yaw),0,-cosf(yaw)};
        v.eye=v.fwd*(-d)+v.right*((960-lamp.x)/size)+V{0,-(horizon-lamp.y)/size,0};
        return v;
    }
    float height()const{return 368-(horizon-lamp.y)/size;}
    float base()const{return lamp.y+368*size;}
    // It begins under water, out of the dark.
    float fade()const{return (shot==4?ss(22.5f,23.1f,t):1);}
};
