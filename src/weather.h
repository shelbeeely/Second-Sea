#pragma once
#include "plate.h"
// Perspective shutter trails from Blender world-space position and velocity.
// A particle whose center crosses z=0 turns into an expanding impact ring.
void Plate::rain(){
    if(c.rain<.03f)return;
    float horizon=c.shot==1?460:c.shot==4?536:c.horizon;
    float camera=c.shot==2?2.04f:3.8f,F=c.shot==2?1440:1150;
    for(const Drop& d:drops){
        float z=12.2f+d.pos.y,mag=F/z;
        float x=960+d.pos.x*mag,y=horizon+(camera-d.pos.z)*mag;
        float r=d.radius*mag,near=ss(8,2.0f,z);
        float alpha=c.rain*(.092f+.113f*near)*clamp(.34f+r);
        float l=bell((x-c.lamp.x)/156)*bell((y-c.lamp.y)/182);
        V tint=mix(rgb(0x9dcce2),rgb(0xffcf8f)*2,clamp(l*c.power*2));
        if(d.pos.z<0){
            if(c.shot!=2&&c.shot!=0&&c.shot!=3)continue;
            float age=d.pos.z/d.vel.z;
            float shift=d.pos.x-d.vel.x*age;
            P center={960+mag*shift,horizon+mag*camera};
            float radius=mag*(.011f+.89f*age);
            if(center.x<-radius||center.x>WIDTH+radius||center.y>HEIGHT+radius)continue;
            if(abs(center.x-c.lamp.x)<360*c.size&&center.y<c.base()+12)continue;
            float f=c.rain*ss(.21f,.018f,age)*clamp(r*1.93f);
            if(c.shot==2)f*=1.27f;
            for(int i=0;i<2;i++){
                float R=radius*(1-i*.35f);
                P a=center-P{R,0},b=center+P{R,0};
                P v={.15f*R,.18f*R};
                bez(a,a+v,b+P{-.15f*R,v.y},b,1.25f,tint,.32f*f,true,1,8);
                bez(a,a+P{.15f*R,-v.y},b-v,b,1.25f,dark,.4f*f,false,1,8);
            }
            disc(center-P{0,2},1.12f,1.2f+1.9f*r,tint,f*.34f*ss(.10f,.024f,age),true);
        }else{
            if(x< -72||x>WIDTH+120||y< -5||y>HEIGHT+106)continue;
            P movement={d.vel.x*mag-(x-960)*d.vel.y/z,-d.vel.z*mag-(y-horizon)*d.vel.y/z};
            P a={x,y},b=a-movement*.0191f;
            line(a,b,.32f+r*.77f+near*1.81f,tint,alpha*(1-.57f*near),true,.3f);
        }
    }
}

void Plate::spray(){
    if(c.shot==2){
        RNG r{7716};
        for(int i=0;i<1450;i++){
            float speed=r(.23f,1.21f),offset=r();
            float u=fract(c.local*speed+offset);
            float x=r(170,1140)-59*u,y=r(135,720)+51*u;
            float a=c.foam*c.foam*bell((x-698)/173)*sq(sinf(u*PI));
            float size=r(.3f,2.55f)*(1+u);
            disc({x,y},size,size*.53f,ice,a*r(.1f,2.2f),true);
            if(i%7==0)glow({x,y},size*8,size*5,ice*(a*.7f));
        }
    }
    if(c.shot!=3)return;
    int f=c.frame-360;
    if(f>=9&&f<=160){
        struct Splash {V pos,vel;float birth,size;};
        char name[40];snprintf(name,sizeof name,"/foam%03d.bin",f);
        auto spray=readData<Splash>(cache+name);
        for(auto& d:spray){
            float i=d.birth;
            float e=ss(4,23,i)*ss(136,96,i);
            float cx=572-1.16f*i-1.5f*(f-i);
            float z=(55+13*sinf(i*.14f))*(1+.072f*d.pos.y);
            P pos={cx+z*d.pos.x,c.horizon+30+14*d.pos.y-z*d.pos.z};
            float a=clamp(26*d.size)*(.11f+.37f*ss(0,2,d.pos.z))*e;
            a*=.4f+.6f*ss(1,2.8f,abs(d.pos.x));
            float rad=.19f+30*d.size;
            P vel={d.vel.x*z,-d.vel.z*z};
            V col=mix(rgb(0x99cdd9),ice*1.9f,clamp(d.pos.z*.27f));
            line(pos,pos-vel*.011f,rad,col,.78f*a,true,.36f);
        }
    }
    float A=ss(.015f,.16f,c.u)*ss(1,.65f,c.u);
    float center=563-318*c.u;
    box(0,c.horizon-222,1130,c.horizon+188,[&](V& p,float x,float y){
        float nx=x-center,ny=y-c.horizon;
        float f=field.f(x*1.49f+c.t*92,y*2.82f+c.t*49);
        float g=field.f(x*.46f+c.t*45,y*.89f+c.t*105);
        float m=bell(nx/266)*bell((ny+f*31)/46)*clamp(.82f+g+f*.58f)*ss(1129,800,x)*ss(183,96,abs(ny));
        p=mix(p,rgb(0x98d4dd),A*m*.57f);
    });
    glow({center,c.horizon+16},720,147,ice*(.21f*A));
}

// Refract a copy of the radiance buffer through beads of water on the
// lantern room glazing. A narrow fraction follow gravity and coalesce.
void Plate::glass(){
    if(c.shot!=1)return;
    Canvas dry(w);dry.img=img;
    RNG r{3245};
    for(int i=0;i<3100;i++){
        float size=.61f+sq(sq(r()))*6.64f;
        float speed=r(0,1),ox=r(-83,82),oy=r(-90,72);
        bool trail=i%34==0;
        float fall=(trail?5+speed*14:0)*c.local;
        P drop=c.lamp+P{ox+.23f*sinf(fall*.39f+i),oy+fall}*c.size;
        float a=size*c.size*.088f,b=a*(1.13f+(trail?1.4f:.16f)*speed);
        if(abs(drop.x-c.lamp.x)>c.size*57||drop.y< -24||drop.y>845)continue;
        if(trail)line(drop,drop-P{.2f,fall*c.size*.72f},a*.8f,rgb(0x6a8389),.14f,false,.24f);
        float xS=(c.lamp.x-drop.x)/440;
        box(drop.x-a,drop.y-b,drop.x+a,drop.y+b,[&](V& p,float x,float y){
            float u=(x-drop.x)/a,v=(y-drop.y)/b;
            float r2=u*u+v*v;
            if(r2>=1)return;
            float light=bell((u-.54f*clamp(xS,-1,1))*7)*bell((v-.46f)*11);
            V wet=dry.sample(x-u*56,y-v*76)*(.64f-.22f*v);
            wet+=fire*(light*(c.power+.44f)*bell(xS*1.28f)*2.8f);
            wet+=ice*(.17f*bell((v+.66f)*12));
            p=mix(p,wet,.89f*ss(1,.63f,r2));
        });
    }
}

void Plate::mist(){
    if(c.shot==2||c.horizon>HEIGHT+200)return;
    float h=c.horizon;
    box(0,h-143,WIDTH,h+93,[&](V& p,float x,float y){
        float d=y-h;
        float u=x+c.drift*.7f+c.t*19.f;
        float lift=field.f(u*.31f,y*1.34f+c.t*5);
        float puff=field.f(u*.83f+lift*24,y*3.21f);
        float fog=ss(80,0,abs(d+lift*21))*(.79f+.47f*puff)+.23f*ss(139,0,abs(d));
        V tint=mix(rgb(0x51798b),rgb(0x37566c),c.clear);
        float near=ss(49*c.size,23*c.size,abs(x-c.lamp.x))*ss(279*c.size,236*c.size,y-c.lamp.y);
        p=mix(p,tint,clamp(fog*(.82f-.69f*near)));
    });
}
