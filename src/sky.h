#pragma once
#include "plate.h"
void Plate::sky(){
    const float weather=c.clear;
    float dusk=c.shot==4?.93f:weather;
    float roll=c.shot==0?0.f:c.shot==1?323.f:c.shot==3?26.f:c.shot==4?-80.f:5.f;
    float sx=c.skyX+c.local*5+roll,sy=c.skyY;
    float band=c.shot==1?570:c.shot==4?690:c.horizon;
    V zenith=mix(rgb(0x0e263b),rgb(0x061225),dusk);
    V mist=mix(rgb(0x78a0b2),rgb(0x4f8da8),dusk);
    box(0,0,WIDTH,HEIGHT,[&](V& out,float x,float y){
        float v=x+sx,a=y-sy;
        float f=field.f(v*.89f+c.t*3,a*1.14f),g=field.f(v*.25f,a*.48f+.8f*c.t);
        V vol=cloud.at(v+f*6,a+g*14+f*3);
        float d=max(0.f,band-y);
        float h=bell(d*.0028f);
        float scatter=bell((v-706)/476)*bell((a-268)/290);
        float rim=bell((v-1193)/690)*bell((a-495)/210);
        float mx=(x-c.moon.x)/max(1.f,c.radius),my=(y-c.moon.y)/max(1.f,c.radius);
        float mr=sqrtf(mx*mx+my*my);
        float skyLight=(.38f+1.35f*scatter+.56f*rim)*(1-.67f*weather);
        float veil=ss(1.05f,3.6f,mr);
        float open=ss(-.21f,.64f,g+.26f*(1-h))*.78f;
        float cover=mix(1.f,(1-open)*(.13f+.87f*veil),dusk);
        float storm=(1-vol.x)*cover;
        float transmit=1-storm;
        V transmitSky=zenith+mist*(h*h*.74f)+rgb(0x8fc5d6)*(skyLight*.47f+squall*scatter*1.52f);
        V light=rgb(0x6698ac)*(.145f+.64f*skyLight+scatter*squall*1.4f);
        V indirect=rgb(0x315069)*(.32f+.52f*h+.37f*scatter);
        out=transmitSky*transmit+(light*vol.y+indirect*vol.z+rgb(0x08111e)*(1-vol.x))*cover;
        out+=rgb(0x52879f)*(.26f*rim+.16f*scatter+squall*scatter*.62f);
        out=out*V{.48f,.72f,.82f}*(.37f+.25f*h+.23f*scatter+.14f*weather);
        if(mr<7){
            float albedo=1;
            if(mr<1.08f){
                float z=sqrtf(max(0.f,1-mr*mr));
                float rock=field.f(mx*246+492+z*71,my*236+735+z*18);
                float crater=field.f(mx*867+z*112,my*830);
                float detail=field.n(mx*104,my*104);
                albedo=(.92f-.62f*ss(-.225f,.08f,rock+.24f*crater)+.28f*crater+.10f*detail)*(.8f+.2f*z);
            }
            out+=rgb(0xffefd2)*(albedo*1.24f*transmit*ss(1.005f,.994f,mr));
            out+=rgb(0xc3ecff)*(.29f*bell(mr*1.48f)+.145f*bell(mr*.73f))*(.65f+.35f*transmit);
        }
        float fog=ss(400,0,d)*clamp(.84f+g*.73f+f*.23f);
        out=mix(out,mist*(.46f+.31f*scatter),fog*.60f);
        out*=clamp(1+f*.18f+g*.21f,.54f,1.45f);
        if(c.shot==1)out*=.21f;
        if(c.shot==0||c.shot==3)out*=.77f+.32f*bell((v-725)/400);
    });
    if(weather>.3f){
        RNG r{5611};
        for(int i=0;i<3900;i++){
            float x=r(-50,2200)-c.skyX*.37f,y=r(-95,655)+sy*.38f;
            float z=r(),br=r(.12f,1.f);
            float strength=ss(.38f,1,weather)*ss(band-90,band-510,y)*ss(2,4,len(P{x,y}-c.moon)/max(1.f,c.radius));
            if(x<0||x>=WIDTH||y<0||y>HEIGHT||strength<.001f)continue;
            V col=mix(rgb(0x87ceff),rgb(0xffe4af),r())*(br*strength*(.7f+.3f*sinf(c.t*2+i)));
            disc({x,y},.3f+.85f*sq(z*z),.31f+.83f*sq(z*z),col,.9f,true);
            if(z>.984f)glow({x,y},7,7,col*.3f);
        }
    }
}

void Plate::tree(P o,float height,V tint,uint32_t seed){
    RNG r{seed};
    P crown=o+P{r(-.12f,.025f),-1}*height;
    line(o,crown,.031f*height,tint,1,false,.15f);
    int branches=max(8,int(height*.36f));
    for(int i=0;i<branches;i++){
        float f=(i+r())/branches,side=i%2?1:-1;
        P a=mix(crown,o,f*.89f);
        float size=height*(.016f+f*.163f)*r(.38f,1.13f);
        P v={side*size,size*r(.22f,.95f)};
        line(a,a+v,.038f*height,tint,1,false,.09f);
        if(height>36){
            for(int j=0;j<6;j++){
                P p=a+v*r(.1f,.97f);
                line(p,p+P{side*.36f,r(-.48f,.31f)}*size,height*.021f,tint,1,false,.13f);
            }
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
void Plate::land(){
    if(c.shot==1||c.shot==2||c.shot==4)return;
    float horizon=c.horizon;
    for(int i=0;i<4;i++){
        V ink=mix(rgb(0x557d91),rgb(0x0b1f2e),i/3.f);
        ink*=.51f-.16f*c.clear;
        float par=.24f*(i+1),offset=c.drift*par+227*i+810;
        vector<P> ridge;
        for(int j=-2;j<=WIDTH+4;j+=2){
            float x=j+2*floorf(offset*.5f),k=x-offset;
            float side=ss(775.f-100*i,0,k)+ss(1450.f+70*i,2050,k);
            float folds=field.f(x*.24f,323.f+169*i)+.24f*field.f(x*1.21f,217.f+119*i);
            float rough=field.f(x*1.83f,111.f*i);
            float high=(.95f*side+.08f)*(137+122*folds+24*rough)+40*folds-i*24;
            if(i==0)high+=65+30*sinf(.009f*x);
            if(i==3)high+=33*side;
            float y=horizon-max(0.f,high)+i*4;
            ridge.push_back({k,y});
            // Keep the distant ridgelines geological rather than forested;
            // the lighthouse island is intended to feel isolated and barren.
        }
        ridge.push_back({WIDTH+2.f,horizon+24});ridge.push_back({-2,horizon+24});
        poly(ridge,ink,.91f);
        // A second, fainter set of eroded ridges inside the silhouette.
        // Thin slopes retain a cool sky reflection while the gullies darken.
        for(size_t j=1;j<ridge.size()-2;j++){
            float a=ridge[j].x,b=ridge[j].y;
            if(b>=horizon)continue;
            box(a,b,a+1.9f,horizon,[&](V& q,float x,float y){
                if(x<a||x>=a+2||y<b)return;
                float r=field.f((x+offset+.38f*y)*1.43f,(y+i*500)*.56f);
                float fine=field.f((x+offset)*6.3f,y*2.76f);
                q*=1+(.34f*r+.23f*fine)*ss(horizon,b,y);
            });
        }
        box(0,horizon-182,WIDTH,horizon+14,[&](V& p,float x,float y){
            float f=field.f((x+offset+c.wind)*.39f,y*1.83f+241*i);
            float v=ss(172,0,horizon-y)*clamp(.58f+f*.84f);
            p=mix(p,rgb(0x6b99ac)*(.57f-.27f*c.clear),v*(.68f-i*.055f));
        });
    }
    if(c.shot==0||c.shot==3){
        RNG r{714};
        for(int i=0;i<12;i++){
            P p={r(251,583)+44*c.local-c.skyX,r(268,350)+c.skyY-12*sinf(i+c.t*.47f)};
            if(c.shot==3)p={p.x-122*c.local+142,p.y-74*c.local+65};
            bird(p,r(3.8f,10.1f),c.t*5+i*3+sin(i*9.f)*1.8f);
        }
    }
}
