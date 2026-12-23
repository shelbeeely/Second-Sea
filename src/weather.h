#pragma once
#include "plate.h"
// Perspective shutter trails from Blender world-space position and velocity.
// A particle whose center crosses z=0 turns into an expanding impact ring.
void Plate::rain(){
    if(c.rain<.03f)return;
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
            P a={x,y},b=a-movement*.0191f;
            line(a,b,.34f+r*.62f+near*.85f,tint,alpha*(1-.62f*near),true,.55f);
        }
    }
}

// The breach. FLIP particles from Blender supply both impacts: the burst she
// climbs out of, and a second, heavier one when she comes back down. Each
// particle is a parcel of water that shreds into finer drops as it ages, over
// a density layer that carries the white mass and the hanging mist.
void Plate::spray(bool front){
    if(c.shot!=3)return;
    struct Splash {V pos,vel;float birth,size;};
    struct Impact {float x,start,burst,scale,wide,strength,last;};
    // She meets the water from the waist outward, so the slap runs along her
    // before the last and heaviest of it goes up under her head.
    const Impact impact[]={{320,-.12f,0,76,1,1.9f,118},{600,4.06f,6,62,1.3f,1.1f,58},{730,4.24f,12,88,1.5f,1.5f,68},{865,4.39f,24,118,1.6f,2.1f,80}};
    const float level=Cut::line_y()+16;
    const int N=44;const auto turn=[](P q){return P{-q.y,q.x};};
    vector<V> cloud(img.size());bool any=false;
    struct Drop {P at,vel;float r,a;V ink;};vector<Drop> fine;
    for(const Impact& I:impact){
        float age=c.local-I.start,clock=9+I.burst*(1-expf(-6*max(0.f,age)))+age*FPS*1.25f;int f=int(clock);
        if(age<=0||f<9||f>159)continue;
        // The slap goes off all at once, sideways first, and then hangs.
        any=true;float part=clock-f,wide=I.wide*(1+(I.burst>0)*.45f*expf(-3*age));
        char name[40];snprintf(name,sizeof name,"/foam%03d.bin",f);
        for(const Splash& d:readData<Splash>(cache+name)){
            if((d.pos.y>0)!=front)continue;
            float e=ss(8,12,d.birth)*ss(I.last,I.last*.45f,d.birth)*I.strength;
            // Water leaves in fingers, not a dome: thin it by launch direction.
            float dir=atan2f(d.pos.x,d.pos.z+.55f);
            float finger=field.n(dir*3.3f+I.x,d.birth*.11f)+.7f*field.n(dir*8.1f+40,d.birth*.23f+d.pos.y*.7f);
            e*=.06f+1.15f*ss(-.12f,.75f,finger);if(front)e*=.62f;
            if(e<=.01f)continue;
            uint32_t id=hash32(uint32_t(d.birth*4099)+uint32_t(d.size*1e6f));
            float old=clock-d.birth,z=I.scale*(1+.06f*d.pos.y);
            V q=d.pos+d.vel*(part/31);
            P pos={I.x+z*wide*q.x*(.80f+.25f*rnd(id)),level+13*q.y-z*q.z*(.82f+.42f*rnd(id+1))};
            P vel={d.vel.x*z*wide,-d.vel.z*z};
            // At this scale a drop is far smaller than a pixel, so the water is
            // a density: every parcel sheds fragments, each smeared over the
            // shutter, and only the rare heavy gout is drawn on its own.
            RNG r{id};float spread=(1.1f+.34f*old)*I.scale/74,mass=e*sq(d.size*30)*sq(z/60)*s*s/N;
            P way=vel/(len(vel)+1e-3f),side=turn(way);float pull=1.1f+min(3.4f,len(vel)/210);
            for(int k=0;k<N;k++){
                float a=r(0,TAU),l=spread*sqrtf(-2*logf(max(1e-3f,r()))),heavy=.12f+7*powf(r(),7);
                // Sheets tear along their own flight into ligaments.
                P o=pos+way*(cosf(a)*l*pull)+side*(sinf(a)*l*.8f),v=vel*r(.7f,1.2f);if(o.y>level+22)continue;
                for(int q=0;q<4;q++){
                    P at=(o-v*(.0042f*q))*s;
                    if(at.x<1||at.y<1||at.x>=w-2||at.y>=h-2)continue;
                    int i=int(at.x),j=int(at.y);float u=at.x-i,t=at.y-j,m=mass*heavy/4;
                    cloud[j*w+i].x+=m*(1-u)*(1-t);cloud[j*w+i+1].x+=m*u*(1-t);
                    cloud[(j+1)*w+i].x+=m*(1-u)*t;cloud[(j+1)*w+i+1].x+=m*u*t;
                }
                if(k||r()>.05f)continue;
                V ink=mix(V{.20f,.30f,.34f},V{.62f,.78f,.84f},sq(r()));
                fine.push_back({o,v,.25f+.55f*sq(r()),min(1.f,e)*r(.2f,.6f),ink});
            }
        }
    }
    if(!any)return;
    Pyramid soft;soft.build(cloud,w,h,s,8);
    box(0,60,WIDTH,level+60,[&](V& p,float x,float y){
        float n=field.f(x*1.7f+c.t*31,y*1.7f+c.t*66),g=field.f(x*4.9f-c.t*50,y*4.9f+c.t*160);
        P q={x+9*n,y+9*g};
        float d=soft.tap(0,x,y).x*5.5f+soft.tap(1,x,y).x*4.6f+soft.tap(2,x,y).x*3.4f+soft.tap(3,q.x,q.y).x*3.6f+soft.tap(4,q.x,q.y).x*2.4f+soft.tap(5,q.x,q.y).x*.9f;
        d*=clamp(1.f+.9f*n+.7f*g,.15f,2.f)*ss(level+50,level+6,y)*(1+1.1f*ss(level-330,level-20,y));
        float a=1-expf(-d*.46f);
        // Lit from the break in the cloud, shaded where the sheet is thick.
        // What stands between here and the light darkens it, so it has volume.
        float shade=expf(-.34f*soft.tap(4,x-26,y-44).x)*.6f+expf(-1.1f*soft.tap(2,x-7,y-11).x)*.4f;
        float lit=.17f+.80f*shade+.20f*ss(level,level-260,y)+.24f*g+.12f*n;
        p=mix(p,V{.47f,.62f,.68f}*max(.22f,lit),a*.95f);
    });
    for(const Drop& d:fine)line(d.at,d.at-d.vel*.0085f,d.r*2,d.ink,d.a,false,.4f);
}
