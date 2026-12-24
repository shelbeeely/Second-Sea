#pragma once
#include "plate.h"
// Perspective shutter trails from Blender world-space position and velocity.
// A particle whose center crosses z=0 turns into an expanding impact ring.
// It is drawn once for a whole picture, after the shutter: the trail is what an open
// shutter makes of it. One open for less time has shorter trails, and as much light in them.
void Plate::rain(float open){
    if(c.shot>1||c.rain<.03f)return;
    float horizon=c.shot==1?460:c.horizon;
    float camera=3.8f,F=1150;
    for(const Drop& d:drops){
        float z=12.2f+d.pos.y,mag=F/z;
        float x=960+d.pos.x*mag,y=horizon+(camera-d.pos.z)*mag;
        float r=d.radius*mag,near=ss(8,2.0f,z);
        float alpha=c.rain*(.105f+.045f*near)*clamp(.34f+r);
        float l=bell((x-c.lamp.x)/156)*bell((y-c.lamp.y)/182);
        V tint=mix(rgb(0x9dcce2),rgb(0xffcf8f)*2,clamp(l*c.power*2));
        if(d.pos.z<0){
            if(c.shot==1)continue;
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
            P a={x,y},b=a-movement*(.0191f*open);
            line(a,b,.34f+r*.62f+near*.85f,tint,alpha*(1-.62f*near)/open,true,.55f);
        }
    }
}
