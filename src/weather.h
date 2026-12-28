#pragma once
#include "plate.h"
// Perspective shutter trails from Blender world-space position and velocity.
// A particle whose center crosses z=0 turns into an expanding impact ring.
void Plate::rain(){
    if(c.rain<.03f)return;
    float horizon=c.horizon;
    float camera=3.8f,F=1150;
    for(const Drop& d:drops){
        float z=12.2f+d.pos.y,mag=F/z;
        float x=960+d.pos.x*mag,y=horizon+(camera-d.pos.z)*mag;
        float r=d.radius*mag,near=ss(8,2.0f,z);
        float alpha=c.rain*(.105f+.045f*near)*clamp(.34f+r);
        float l=bell((x-c.lamp.x)/156)*bell((y-c.lamp.y)/182);
        V tint=mix(rgb(0x9dcce2),rgb(0xffcf8f)*2,clamp(l*c.power*2));
        if(d.pos.z<0){
            float age=d.pos.z/d.vel.z;
            float shift=d.pos.x-d.vel.x*age;
            P center={960+mag*shift,horizon+mag*camera};
            float radius=mag*(.011f+.89f*age);
            if(center.x<-radius||center.x>WIDTH+radius||center.y>HEIGHT+radius)continue;
            if(abs(center.x-c.lamp.x)<360*c.size&&center.y<c.base()+12)continue;
            float f=c.rain*ss(.21f,.018f,age)*clamp(r*1.93f);
            for(int i=0;i<2;i++){
                float R=radius*(1-i*.35f);
                P a=center-P{R,0},b=center+P{R,0};
                P v={.15f*R,.18f*R};
                bez(a,a+v,b+P{-.15f*R,v.y},b,.9f,tint,.16f*f,true,1,8);
                bez(a,a+P{.15f*R,-v.y},b-v,b,.9f,dark,.22f*f,false,1,8);
            }
        }else{
            if(x< -72||x>WIDTH+120||y< -5||y>HEIGHT+106)continue;
            P movement={d.vel.x*mag-(x-960)*d.vel.y/z,-d.vel.z*mag-(y-horizon)*d.vel.y/z};
            P a={x,y},b=a-movement*(.0191f*shutterScale);
            line(a,b,.34f+r*.62f+near*.85f,tint,alpha*(1-.62f*near),true,.55f);
        }
    }
}
// The rain of the painting, driven by the wind, from drops at the lens to a veil far off. Down to `floor`, the water line.
void Plate::driven(float t,float flash,P lamp,float floor){
    const float seen=1+2.2f*flash;RNG r{901};
    for(int i=0;i<2600;i++){
        const float z=1/mix(1.f,.09f,sqrtf(r())),fall=fract(r()+t*(1.9f+.5f*r())/z*1.6f),x=r(-100,WIDTH+500)-fall*430,y=-90+fall*(HEIGHT+180);
        const float length=115/z,light=.016f+.10f*bell((x-lamp.x)/330)*bell((y-lamp.y)/330)+.022f*bell((x-lamp.x+80)/420);
        if(y<floor)line({x,y},{x-.46f*length,y+length},.7f+.9f/z,V{.80f,.84f,.88f}*(light*seen),1,true,.6f);
    }
}
