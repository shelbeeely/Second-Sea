#pragma once
#include "core.h"
// All clocks are absolute. Rendering a cut backwards or on a different worker
// cannot change its state. The edit is quantized to 36-frame beats.
struct Whale {
    P nose;
    float length, pitch, phase, light;
};
struct Cut {
    static constexpr int marks[]={0,144,252,360,540,684,864,COUNT};
    static constexpr const char* names[]={"Headland","The call","Undertow","Breach","Iris","Transit","The second sea"};
    int frame,shot;
    float t,u,local,skyX=0,skyY=0,horizon=560;
    P lamp={2000,0},moon={-400,0};
    float size=0,beam=0,turn=0,power=0,flash=0,answer=0,clear=0,rain=1;
    float radius=0,seaZoom=1,drift=0,foam=0,iris=0,wind=0;
    vector<Whale> whales;
    float note(float onset,float sustain=.35f)const{
        return ss(onset-.09f,onset+.025f,t)*ss(onset+sustain+.25f,onset+sustain-.11f,t);
    }
    Cut(int f):frame(f),shot(0),t(f/float(FPS)){
        while(shot<6&&f>=marks[shot+1])shot++;
        local=t-marks[shot]/float(FPS);
        u=(f-marks[shot])/float(marks[shot+1]-marks[shot]);
        flash=note(6.75f)+note(7.5f)+note(9,.73f)+note(37.5f)+note(38.25f)+note(39.75f,.7f);
        answer=note(24,.46f)+note(24.75f,.5f)+note(26.25f,1.15f);
        clear=ss(10,32,t); rain=1-.98f*ss(14,35,t);
        wind=t*5+12*sinf(.55f*t);
        turn=1.85f*cosf(t*.88f-.2f);
        beam=-.055f+.056f*cosf(t*.54f);
        power=.36f+flash*2.2f+.1f*cosf(1.9f*t);
        float p=t*1.08f;
        switch(shot){
        case 0:
            horizon=523+19*u; skyX=52*u; skyY=18*u;
            lamp={1444-176*u,275-25*u};size=.92f+.115f*u;
            drift=186*u; turn=-1.42f+2.88f*u; power=.8f+.22f*cosf(5*u);
            break;
        case 1:
            horizon=2700; skyX=200*u; skyY=-235;
            size=11.9f+3.11f*u;lamp={1090-240*u,412-21*u};
            turn=-.81f+1.05f*u;power=.24f+flash*1.56f;
            break;
        case 2:
            horizon=103-147*u;skyX=64*u;skyY=-220*u;
            lamp={1460+116*u,horizon-404-32*u}; size=1.35f+.08f*u;
            seaZoom=1.82f+.42f*u;drift=-120*u;
            power=1.25f-.9f*u;turn=-.13f+u*.96f;
            foam=ss(.08f,1,u);
            break;
        case 3:{
            horizon=514+109*u;skyX=106*u;skyY=104*u;
            lamp={1620-92*u,horizon-258+42*u};size=.82f-.139f*u;
            drift=124*u;turn=-1.15f-.58f*u;power=.78f;
            float k=1-sq(1-u);
            whales.push_back({{535+845*u+95*u*u,horizon+59-490*k-27*sinf(u*PI)},
                1215.f-170*u,-.94f+.94f*ss(-.07f,1.3f,u),p,.65f});
            foam=1-.95f*ss(.5f,1,u);
            break;}
        case 4:
            horizon=1700;skyX=195*u;skyY=116*u;
            iris=ss(0,.53f,u)*ss(1,.74f,u);
            whales.push_back({{1450+1280*u,307+74*u-68*sinf(u*PI)},
                  4140.f+670*u,-.103f+.215f*u,p,.45f+answer*.8f});
            break;
        case 5:
            horizon=875-180*u;skyX=118*u;skyY=-135*u;
            lamp={1470-573*u,458-24*u};size=1.48f-.67f*u;
            moon={1636-122*u,347-100*u};radius=192-64*u;
            drift=592*u;turn=-1.14f+2.3f*u;power=.84f;
            whales.push_back({{1720+1140*u,198-21*u+38*sinf(u*TAU)},2060-440*u,-.055f+.13f*cosf(5*u),p,.65f});
            whales.push_back({{49+851*u,563-36*u+24*cosf(5*u)},564-135*u,-.28f+.22f*u,p*1.32f+.9f,1.05f});
            break;
        case 6:
            horizon=629-48*u;skyX=41*u;skyY=-40*u;
            lamp={424-15*u,412+9*u};size=.7f-.17f*u;
            moon={1480-36*u,246-24*u};radius=165-25*u;drift=40*u;
            power=.74f+flash*2.55f;turn=1.48f-.42f*sinf(u*5);beam=-.145f+.058f*cosf(5*u);
            whales.push_back({{1230+535*u,277-92*u+15*cosf(TAU*u)},640-215*u,-.13f+.14f*cosf(6*u),p,.58f});
            whales.push_back({{784+565*u,454-97*u+15*sinf(7*u)},207-45*u,-.265f+.21f*cosf(6*u+1),p*1.32f+.9f,.94f});
            break;
        }
    }
    float base()const{return lamp.y+368*size;}
    float fade()const{return ss(0,1.35f,t)*ss(44.95f,42.65f,t);}
};
