#pragma once
#include "bolt.h"
// The clouds of the owner's painting: great soft masses, teal and nearly black overhead. Low down, behind the tower, pale vapour
// billows up in the light, and the rain draws all of it out aslant. `v` and `a` lie on the clouds, `up` is 0 at the horizon and 1 at the top.
V Plate::gloom(float v,float a,float up,float x,float share)const{
    const float glare=share*.40f*(1-expf(-squall/.40f)),now=c.now,p=field.f(v*.36f+now*2,a*.46f+20),q=field.f(v*.36f+310,a*.46f-now*1.4f);
    // Everything leans with the rain and is drawn out along it.
    const float s=v+.34f*a,mass=field.f(s*.40f+70*p+now*3,a*.50f+60*q),puff=1-2.0f*abs(field.f(s*.72f+95*p-now*4,a*.80f+85*q+now*3)),fine=field.f(s*1.7f+90*q-now*7,a*1.5f+80*p);
    const float slant=field.f((v+.46f*a)*2.3f+now*6,a*.13f-now*26);                       // the veils of the rain
    const float low=ss(.95f,.02f,up-.34f*mass),back=bell((x-c.lamp.x-10)/(300+240*c.gale));
    V out=mix(V{.0045f,.0125f,.0175f},V{.0260f,.0640f,.0690f},clamp(.08f+.66f*low+.80f*mass+.22f*slant+.12f*fine));
    const float vapour=ss(.0f,1.35f,.36f*puff+.60f*mass+.12f*fine+.95f*low+.45f*back-.34f)*(.84f+.42f*slant);
    const float lit=(.13f+1.0f*back*ss(1.05f,.12f,up))*(1+6.5f*glare);
    out+=mix(V{.045f,.098f,.102f},V{.128f,.121f,.146f},clamp(.10f+.75f*back+1.5f*glare))*(vapour*lit*(.35f+.65f*low));
    return out*(1+1.8f*glare);
}
void Plate::sky(){
    const float weather=c.clear;
    float dusk=weather;
    float sx=c.skyX+c.local*5+5,sy=c.skyY;
    float band=c.horizon;
    V zenith=mix(rgb(0x0e263b),rgb(0x061225),dusk);
    V mist=mix(rgb(0x78a0b2),rgb(0x4f8da8),dusk);
    // The sea covers everything under the horizon, so stop just below it.
    const float floor=ocean.ready()&&c.size>0?min(float(HEIGHT),c.horizon+4*px+4):HEIGHT;
    // The first strike lights the cloud that was always lit from behind, the others the
    // cloud round their own channel.
    const int now=striking(c.beat);P top,foot,arm[14];
    if(now>=0){channel(now);span(now,top,foot);for(int k=0;k<14;k++){const float r=STAND[now].soft*sqrtf((k+.5f)/14),q=k*2.39996f;arm[k]={r*cosf(q),r*sinf(q)};}}
    const P heart=mix(top,foot,.3f),wide={380,190};const float all=now==3?.18f:.05f,near=now==3?.20f:mix(2.2f,1.1f,c.gale);
    box(0,0,WIDTH,floor,[&](V& out,float x,float y){
        float v=x+sx,a=y-sy;
        float f=field.f(v*.89f+c.now*3,a*1.14f),g=field.f(v*.25f,a*.48f+.8f*c.now);
        V vol=cloud.at(v+f*6,a+g*14+f*3);
        float d=max(0.f,band-y);
        float h=bell(d*.0028f);
        float scatter=bell((v-706)/476)*bell((a-268)/290);
        float rim=bell((v-1193)/690)*bell((a-495)/210);
        const float flash=now>0?squall*(all+near*bell((x-heart.x)/wide.x)*bell((y-heart.y)/wide.y)):squall*scatter;
        float mx=(x-c.sun.x)/max(1.f,c.radius),my=(y-c.sun.y)/max(1.f,c.radius);
        float mr=sqrtf(mx*mx+my*my);
        float skyLight=(.38f+1.35f*scatter+.56f*rim)*(1-.67f*weather);
        float veil=max(ss(1.05f,3.6f,mr),c.cover);
        float open=ss(-.21f,.64f,g+.26f*(1-h))*.78f;
        float cover=mix(1.f,(1-open)*(.13f+.87f*veil),dusk);
        float storm=(1-vol.x)*cover;
        float transmit=1-storm;
        V transmitSky=zenith+mist*(h*h*.74f)+rgb(0x8fc5d6)*(skyLight*.47f+flash*1.52f);
        V light=rgb(0x6698ac)*(.145f+.64f*skyLight+flash*1.4f);
        V indirect=rgb(0x315069)*(.32f+.52f*h+.37f*scatter);
        out=transmitSky*transmit+(light*vol.y+indirect*vol.z+rgb(0x08111e)*(1-vol.x))*cover;
        out+=rgb(0x52879f)*(.26f*rim+.16f*scatter+flash*.62f);
        out=out*mix(V{.40f,.63f,.66f},V{.42f,.62f,.62f},c.gale)*((.37f+.25f*h+.23f*scatter+.14f*weather)*(1-.55f*c.gale));      // a black storm, and teal: the owner's painting
        const V bare=out;
        if(mr<7&&c.cover<1){
            const float shows=1-c.cover;
            float albedo=1;
            if(mr<1.08f){
                float z=sqrtf(max(0.f,1-mr*mr));
                float rock=field.f(mx*246+492+z*71,my*236+735+z*18);
                float crater=field.f(mx*867+z*112,my*830);
                float detail=field.n(mx*104,my*104);
                albedo=(.92f-.62f*ss(-.225f,.08f,rock+.24f*crater)+.28f*crater+.10f*detail)*(.8f+.2f*z);
                albedo=mix(albedo,1.25f*powf(z,.35f)*(.42f+.58f*ss(-.25f,.45f,f*.7f+g+.35f*vol.x)),c.day);        // the winter sun, with thin cloud going over it
            }
            out+=rgb(0xffefd2)*(albedo*1.05f*transmit*ss(1.005f,mix(.994f,.90f,c.day),mr)*sq(shows));
            out+=rgb(0xc3ecff)*((.25f*bell(mr*1.48f)+.125f*bell(mr*.73f))*(.65f+.35f*transmit)*ss(7,3.2f,mr)*shows);
        }
        const V moon=out-bare;
        float fog=ss(400,0,d)*clamp(.84f+g*.73f+f*.23f);
        fog=max(fog*.60f,.86f*ss(150,0,d+34*f));
        out=mix(out,mist*mix(V{.66f,.70f,.66f},V{.62f,.55f,.56f},c.gale)*(.46f+.31f*scatter),fog);
        out*=clamp(1+f*.18f+g*.21f,.54f,1.45f);
        if(c.gale>0)out*=mix(1.f,.77f+.32f*bell((v-725)/400),c.gale);
        if(c.gale>0)out=mix(out,gloom(v,a,d/max(260.f,band),x,now<0?1.f:.18f+1.02f*bell((x-heart.x)/400))+moon*(1-.5f*fog),ss(0,.6f,c.gale));
        if(c.day>0){
            // A winter day out here: bleak cloud of silver and grey, one bank under another, and the sun
            // behind it. Through the gaps its light comes down slantwise, now in one place and now in another.
            const float l=luma(out);
            V grey=V{.93f,1.f,1.06f}*(l*1.30f+.030f+.045f*h)*(.80f+.55f*ss(.05f,.75f,vol.y)+.30f*rim);
            const float dx=x-c.sun.x,dy=y-c.sun.y,far=len(P{dx,dy}),way=dx/max(40.f,dy+70);
            const float gap=ss(.02f,.46f,field.n(way*5.1f+c.now*.05f,c.now*.10f)+.6f*field.n(way*14.3f+4,c.now*.16f+7))*(.55f+.9f*clamp(.5f+f+g));
            const float down=ss(40,230,dy)*ss(1300,260,far)*ss(2.1f,.7f,abs(way));
            grey+=V{1.f,.94f,.80f}*(.125f*gap*down*(1-.75f*c.gale)*(1-.55f*c.cover));
            grey+=V{1.f,.95f,.85f}*((.17f*bell(far/330)+.30f*bell(far/75))*(1-c.cover)*(.4f+.6f*transmit));
            out=mix(out,grey,c.day);
        }
        if(now<0)return;
        // Its light soaks into the cloud round about. The channel itself is dimmer where
        // the cloud is thick, and in the haze over the water.
        out+=halo.tap(0,x,y)*(.22f+.55f*vol.y+.75f*vol.z);
        if(now==3||now==6)return;                 // one comes forward, see hits(); one stays in the cloud
        float core=0;const float soft=STAND[now].soft;
        if(soft>0){const float l=arc.depth(soft*.45f);for(int k=0;k<14;k++)core+=arc.blend(x+arm[k].x,y+arm[k].y,l).x/14;}
        else core=arc.tap(0,x,y).x;
        out+=V{1,.84f,1}*(core*(.34f+.66f*transmit)*(1-.45f*fog));
    });
    if(now!=3)arc={};
    if(weather>.3f&&c.day<=0){
        RNG r{5611};
        for(int i=0;i<3900;i++){
            float x=r(-50,2200)-c.skyX*.37f,y=r(-95,655)+sy*.38f;
            float z=r(),br=r(.12f,1.f);
            float strength=ss(.38f,1,weather)*ss(band-90,band-510,y)*ss(2,4,len(P{x,y}-c.sun)/max(1.f,c.radius));
            if(x<0||x>=WIDTH||y<0||y>HEIGHT||strength<.001f)continue;
            strength*=sq(ss(.35f,.95f,cloud.at(x+sx,y-sy).x));if(strength<.004f)continue;
            V col=mix(rgb(0x87ceff),rgb(0xffe4af),r())*(br*strength*(.7f+.3f*sinf(c.now*2+i)));
            disc({x,y},.3f+.85f*sq(z*z),.31f+.83f*sq(z*z),col,.9f,true);
            if(z>.984f)glow({x,y},7,7,col*.3f);
        }
    }
}

void Plate::bird(P o,float size,float phase){
    float a=sinf(phase),b=sinf(phase-.83f);
    for(int k:{-1,1}){
        float d=size*k;
        bez(o,o+P{d*.33f,-size*(.18f+a*.32f)},o+P{d*.7f,-size*(.28f+b*.53f)},o+P{d,-size*(.1f+b*.74f)+d*.14f},size*.135f,rgb(0x17283a),.94f,false,.07f,8);
    }
    disc(o,size*.16f,size*.095f,dark);
}
// A loose flock around the light, each bird on its own slow circuit.
void Plate::birds(){
    if(c.shot!=6)return;
    RNG r{714};
    for(int i=0;i<17;i++){
        float a=r(0,TAU),q=r(.35f,1),rate=r(.16f,.30f),z=r(.6f,1.5f),up=r(-1,1),beat=r(4.2f,6.f);
        P home=c.lamp+P{-130*c.size,-40*c.size};
        P p=home+P{q*430*cosf(a+rate*c.now),q*96*sinf(a+rate*c.now)+up*70}*(.45f+.62f*c.size);
        // Flap in bursts, then glide.
        float glide=ss(-.1f,.5f,sinf(c.now*.9f+i*2.3f));
        bird(p,(2.3f+4.4f*q)*z*(.55f+.55f*c.size),mix(c.now*beat+i*3.f,.6f+.2f*sinf(c.now+i),glide*.0f)+i);
    }
}
