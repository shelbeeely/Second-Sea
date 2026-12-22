#pragma once
#include "plate.h"
// Volcanic columns seen across the mouth of the inlet. Each cluster has a
// sloping fracture plane, a salt-stained lip and an image below the waterline.
void Plate::stacks(){
    if(c.shot!=0&&c.shot!=3&&c.shot!=6)return;
    auto stack=[&](float cx,float y0,float rx,float h,float id,float density){
        auto top=[&](float u){
            float u0=abs(u+.18f);
            float a=field.f(u*121+id*59,id*173);
            float b=field.f(u*741+id*192,id*64);
            float crest=(1-ss(.13f+.13f*a,1.f,u0))*(.76f+.47f*a+.085f*b);
            return clamp(crest+.087f*(1-u*u)+.19f*(1-u*u)*b,0,1.21f)*ss(1,.80f,abs(u));
        };
        V rock=rgb(0x091523),air=rgb(0x557b90)*density;
        RNG rng{uint32_t(id*341)};
        for(int j=0;j<38;j++){
            float u=rng(-.9f,.62f),a=top(u);
            float r=h*rng(.047f,.282f);
            if(a>.46f&&r>5)tree({cx+rx*u,y0-a*h+r*.24f},r,rock+air,j*713);
        }
        float y1=min(HEIGHT*1.f,y0+h*.73f+22);
        for(int i=max(0,int((cx-rx)*s));i<min(w,int((cx+rx)*s));i++){
            float x=(i+.5f)*px,u=(x-cx)/rx;
            float a=top(u),b=top(u+.016f);
            float y=y0-a*h;
            for(int j=max(0,int(s*y));j<int(y1*s);j++){
                float z=(j+.5f)*px-y0,f=(u+z*.00141f)*rx;
                V& pixel=pix(i,j);
                float tide=field.f(x*1.57f,z*8+c.t*38);
                float channel=field.f(f*1.33f+id*491,z*.35f);
                float horizon=z-2.4f*tide;
                if(horizon<0){
                    float n=field.n(f*.13f+id*45,z*.016f);
                    float ledge=ss(.24f,.58f,n+channel*.4f);
                    float highlight=clamp(.33f+3*(a-b)+.63f*channel+.23f*tide+.47f*u);
                    V shade=rock+rgb(0x426175)*(highlight*highlight*(.29f+.62f*ledge));
                    pixel=air+shade*(.57f+.72f*ss(-.17f*h,-.77f*h,z));
                }else{
                    float r=top(u+tide*.18f),reflection=ss(r*h+2,0,z);
                    pixel=mix(pixel,rock+air,reflection*.75f);
                }
                float front=ss(1,.73f,abs(u));
                float froth=bell((horizon-3)/(1.5f+rx*.044f))*ss(-.38f,.67f,tide+.11f)*front;
                pixel+=rgb(0x81b7cb)*(.69f*froth);
            }
        }
    };
    if(c.shot==0){
        stack(439-c.drift*1.2f,c.horizon+45,100,58,6,.21f);
        stack(165-c.drift*1.49f,c.horizon+77,240,161,18,.13f);
        stack(42-c.drift*1.67f,c.horizon+91,209,226,10,.072f);
        stack(198-c.drift*1.98f,c.horizon+97,79,69,4,.041f);
    }
    if(c.shot==3)stack(35-c.drift*.91f,c.horizon+72,124,104,18,.12f);
    if(c.shot==6){
        stack(1851-c.drift*.78f,c.horizon+24,149,85,8,.17f);
        stack(1973-c.drift*1.29f,c.horizon+68,177,184,9,.091f);
    }
}
