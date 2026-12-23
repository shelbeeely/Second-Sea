#pragma once
#include "plate.h"
// Shallow depth of field: everything away from the subject falls off softly.
void Plate::focus(P at,float sharp,float soft,float blur){
    Pyramid lens;lens.build(img,w,h,s,6);
    // A sunflower of taps. Only its radius changes from pixel to pixel.
    const int n=14;P arm[n];float out[n];
    for(int k=0;k<n;k++){float a=k*2.39996f;arm[k]={cosf(a),sinf(a)};out[k]=sqrtf((k+.5f)/n);}
    box(0,0,WIDTH,HEIGHT,[&](V& p,float x,float y){
        float r=blur*ss(sharp,soft,len(P{x-at.x,(y-at.y)*1.25f}));
        if(r<.4f)return;
        V q;const float l=lens.depth(r*.42f);
        for(int k=0;k<n;k++){float d=r*out[k];q+=lens.blend(x+d*arm[k].x,y+d*arm[k].y,l);}
        p=mix(p,q/n,ss(.4f,1.5f,r));
    });
}
// Pyramid glare is computed before the sensor curve. Each octave gets a
// progressively broader point-spread function with less energy in its tail.
// The lamp looks straight into the lens. The last cut is made inside this light.
void Plate::flood(){
    if(c.flood<=0)return;
    box(0,0,WIDTH,HEIGHT,[&](V& p,float x,float y){
        const float d=(sq((x-c.lamp.x)/900)+sq((y-c.lamp.y)/620))/(.02f+2.2f*c.flood*c.flood*c.flood);
        p=p*(1-.80f*c.flood)+V{1,.60f,.26f}*(3.6f*c.flood*expf(-d)+.55f*c.flood*c.flood);
    });
}
void Plate::print(unsigned char* buf){
    // Bloom. Every level is handed up to the next through a tent, so no wide
    // level is stretched straight over the plate, and levels are matched to the
    // design grid, which keeps the glow the same size at any render width.
    struct Level {vector<V> p;int w,h;};
    vector<Level> chain(1);chain[0]={img,w,h};
    for(V& p:chain[0].p){
        float peak=max({p.x,p.y,p.z});
        p*=min(1.f,10/(peak+.00001f))*ss(.18f,.8f,peak);
    }
    const float share[]={.12f,.12f,.125f,.16f,.18f,.2f,.17f};
    const int shift=int(roundf(log2f(w/float(WIDTH))));
    auto weight=[&](int l){int d=l-shift-1;return d>=0&&d<7?share[d]:0.f;};
    while(int(chain.size())<=7+shift&&chain.back().w>=4&&chain.back().h>=4){
        const Level& a=chain.back();Level b;b.w=(a.w+1)/2;b.h=(a.h+1)/2;b.p.resize(size_t(b.w)*b.h);
        for(int j=0;j<b.h;j++)for(int i=0;i<b.w;i++){
            int y0=min(2*j,a.h-1)*a.w,y1=min(2*j+1,a.h-1)*a.w,x0=min(2*i,a.w-1),x1=min(2*i+1,a.w-1);
            b.p[size_t(j)*b.w+i]=(a.p[y0+x0]+a.p[y0+x1]+a.p[y1+x0]+a.p[y1+x1])*.25f;
        }
        chain.push_back(std::move(b));
    }
    int last=int(chain.size())-1;
    for(V& p:chain[last].p)p*=weight(last);
    for(int l=last;l>0;l--){
        const Level& a=chain[l];Level& b=chain[l-1];
        float own=l>1?weight(l-1):0;
        for(int j=0;j<b.h;j++){
            float y=clamp((j+.5f)*.5f-.5f,0,max(0.f,a.h-1.001f));int q=int(y);y-=q;
            for(int i=0;i<b.w;i++){
                float x=clamp((i+.5f)*.5f-.5f,0,max(0.f,a.w-1.001f));int r=int(x);x-=r;
                const V* t=&a.p[size_t(q)*a.w+r];
                V& out=l>1?b.p[size_t(j)*b.w+i]:img[size_t(j)*w+i];
                out=out*(l>1?own:1.f)+mix(mix(t[0],t[1],x),mix(t[a.w],t[a.w+1],x),y);
            }
        }
    }
    const float fade=c.fade();
    const float ember=c.shot==7?ss(50.94f,50.62f,c.t)*ss(50.12f,50.3f,c.t):0;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        float u=(i+.5f)/w-.5f,v=(j+.5f)/h-.5f;
        float dist=2.6f*u*u+1.54f*v*v;
        int id=j*w+i;
        V p=img[id]*(1.06f-.45f*dist);
        // At the very end the lantern is the last thing to go out.
        const float left=ember>0?max(fade,ember/(1+sq(((i+.5f)*px-c.lamp.x)/34)+sq(((j+.5f)*px-c.lamp.y)/26))):fade;
        float y=luma(p);
        p=mix(p,white*y,.035f+.2f*ss(.65f,7,y));
        float grain=(rnd(id+c.frame*187163u)+rnd(id+747399u+c.frame*467117u)-1)*(.009f+.009f*ss(0,.28f,y));
        auto byte=[&](float x){
            x=max(x,0.f);x=x*x/(x+.0050f);
            // Soft shoulder and raised toe. Keep the low end out of crushed black.
            float q=x*(1.34f*x+.76f)/(x*(1.34f*x+1.05f)+.66f);
            return (unsigned char)(255*clamp((sqrtf(q+.0003f)+grain)*left)+.5f);
        };
        buf[3*id]=byte(p.x);buf[3*id+1]=byte(p.y);buf[3*id+2]=byte(p.z);
    }
}
