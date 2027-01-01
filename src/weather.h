#pragma once
#include "plate.h"
// Perspective shutter trails from Blender world-space position and velocity.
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
        if(d.pos.z<0||x< -72||x>WIDTH+120||y< -5-over||y>HEIGHT+106+over)continue;          // what has struck the sea is in patter()
        P movement={d.vel.x*mag-(x-960)*d.vel.y/z,-d.vel.z*mag-(y-horizon)*d.vel.y/z};
        P a={x,y},b=a-movement*(.0191f*shutterScale);
        streak(a,b,(.34f+r*.62f+near*.85f)*.8f,tint*(alpha*(1-.62f*near)),40*d.radius+x);
    }
}
// The rain of the painting, driven by the wind, from drops at the lens to a veil far off. Down to `floor`, the water line.
void Plate::driven(float t,float flash,P lamp,float floor){
    const float seen=1+2.2f*flash,tall=1+2*over/HEIGHT;RNG r{901};if(floor==HEIGHT)floor+=over;
    for(int i=0;i<2600*tall;i++){
        const float z=1/mix(1.f,.09f,sqrtf(r())),fall=fract(r()+t*(1.9f+.5f*r())/z*1.6f/tall),x=r(-100,WIDTH+500*tall)-fall*430*tall,y=-90-over+fall*(HEIGHT*tall+180);
        const float length=115/z,light=.016f+.022f*bell((x-lamp.x+80)/420),lit=.10f*bell((x-lamp.x)/330)*bell((y-lamp.y)/330);
        if(y>=floor)continue;
        // A drop streaks over as much of the picture as it is near: this one is some two metres away for each z.
        const V d=cam.ray(x-.23f*length,y+.5f*length);
        streak({x,y},{x-.46f*length,y+length},(.7f+.9f/z)*.8f,(V{.80f,.84f,.88f}*light+V{.95f,.82f,.62f}*lit)*seen+sparkles(cam.eye+d*(18.5f*z),d)*.075f,2.4f*i);
    }
}
// Where the drops strike the sea near the lens: a crown of water, then a stalk with a drop on it. The rings are in water().
void Plate::patter(){
    if(c.rain<.03f||!ocean.ready()||c.size<=0)return;
    constexpr float FAR=230;const P eye={cam.eye.x,cam.eye.z};const auto& q=Patter::KINDS[0];const int n=int(FAR/q.cell)+1;
    const V sky=haze*.8f+rig.key*.25f+V{.45f,.40f,.55f}*(.5f*squall);
    for(int m=0;m<q.sheets;m++){
        const float turn=Patter::turned(0,m);const P o=rot(eye,turn);const int x=int(floorf(o.x/q.cell)),y=int(floorf(o.y/q.cell));
        for(int j=y-n;j<=y+n;j++)for(int i=x-n;i<=x+n;i++){
            const P mid=rot({(i+.5f)*q.cell,(j+.5f)*q.cell},-turn);const float z=(mid.x-eye.x)*cam.fwd.x+(mid.y-eye.y)*cam.fwd.z;if(z<7||z>FAR)continue;
            const auto d=Patter::drop(0,m,i,j,c.now,c.rain*Patter::gust(mid,Chop::WIND,c.now));if(!d.id||d.age>.19f)continue;
            const P at=rot(P{i*q.cell,j*q.cell}+d.at,-turn);const V p={at.x,SEA+ocean.height(at,3),at.y};const float far=dot(p-cam.eye,cam.fwd),unit=cam.F/far;
            const P b=cam.project(p);if(b.x<-20||b.x>WIDTH+20||b.y>HEIGHT+20+over||b.y<-over||deep.empty()||deep[spot(b.x,b.y)]<.93f*far-2)continue;
            const float size=mix(.35f,1.f,sq(rnd(d.id+9))),burst=d.age/.06f,stalk=(d.age-.05f)/.14f,faint=ss(FAR,.4f*FAR,far);
            const V light=(sky+fires.on(p+V{0,.4f,0},norm(cam.eye-p))*.5f+V{1,.62f,.28f}*(c.power*.10f*230000/(dot(p,p)+130000)))*(.9f*faint);
            // Thinner than a pixel is fainter.
            if(burst<1){const float r=.30f*size*(.4f+burst)*unit,up=.17f*size*unit;glow(b-P{0,.4f*up},max(1.f,r),max(.8f,up),light*(1.3f*(1-burst)*min(1.f,r)*min(1.f,up/.8f)));}
            if(stalk>0&&stalk<1){const float high=.30f*size*4*stalk*(1-stalk),wide=.05f*size*unit;line(b,b+P{.25f*high*unit*(rnd(d.id+11)-.5f),-high*unit},max(.8f,wide),light,.8f*min(1.f,wide/.8f),true,.4f);}
        }
    }
}
