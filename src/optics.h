#pragma once
#include "eye.h"
#include "bolex.h"
#include "plate.h"
// Shallow depth of field: everything away from the subject falls off softly.
void Plate::focus(P at,float sharp,float soft,float blur){
    Pyramid lens;stack(lens,img,6);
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
// How near what is seen in each pixel is, as 1/m; 0 is the sky.
inline vector<float> Plate::nearness()const{
    vector<float> u(img.size(),0);const bool sea=deep.size()==img.size(),solid=stands.size()==img.size(),town=away.size()==img.size();
    for(size_t n=0;n<u.size();n++){float z=1e9f;if(sea)z=deep[n];if(solid)z=min(z,stands[n]);if(town&&away[n]>0)z=min(z,away[n]);if(z<1e8f)u[n]=min(4.f,10/max(1.f,z));}
    return u;}
inline bool Plate::eyes()const{return Eye::on()&&pov==JACK;}
inline float Plate::reach()const{return looks_>0?looks_:c.shot==2||(c.shot==6&&c.line>30)?cam.F:c.town.F;}
inline void Plate::take(){
    if(eyes()){if(taken)return;taken=true;const vector<float> u=nearness();see(img,w,h,u,reach(),focus_>0?focus_:subject(u,w,h),dazzle);return;}
    if(!Cine::on())return;
    const vector<float> u=nearness();
    expose(img,w,h,u,c.shot==6&&c.line>30?cam.F:c.town.F,focus_>0?focus_:subject(u,w,h),c.tick);}
// Bloom. Every level is handed up to the next through a tent, so no wide
// level is stretched straight over the plate, and levels are matched to the
// design grid, which keeps the glow the same size at any render width.
// `from` and `to` say which of its seven rounds are wanted; the picture is `img`, and the glow is laid on `onto`.
inline void blooms(const vector<V>& img,vector<V>& onto,int w,int h,float scale,int from=0,int to=7){
    struct Level {vector<V> p;int w,h;};
    vector<Level> chain(1);chain[0]={img,w,h};
    for(V& p:chain[0].p){
        float peak=max({p.x,p.y,p.z});
        p*=min(1.f,10/(peak+.00001f))*ss(.18f,.8f,peak);
    }
    const float share[]={.12f,.12f,.125f,.16f,.18f,.2f,.17f};
    // Each level is twice as wide as the one before. At a size between two of them its share is between theirs.
    const float shift=log2f(scale);
    auto weight=[&](int l){const float d=l-shift-1;const int k=int(floorf(d));auto at=[&](int i){return i>=from&&i<to?share[i]:0.f;};return mix(at(k),at(k+1),d-k);};
    while(int(chain.size())<=int(ceilf(7+shift))&&chain.back().w>=4&&chain.back().h>=4){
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
                V& out=l>1?b.p[size_t(j)*b.w+i]:onto[size_t(j)*w+i];
                out=out*(l>1?own:1.f)+mix(mix(t[0],t[1],x),mix(t[a.w],t[a.w+1],x),y);
            }
        }
    }
}
// Pyramid glare is computed before the sensor curve. Each octave gets a
// progressively broader point-spread function with less energy in its tail.
void Plate::print(unsigned char* buf,int x0,int wide){
    if(!bare)take();
    if(!wide)wide=w;
    const bool his=eyes();
    if(his){}
    else if(!close())blooms(img,img,w,h,s);
    else{                                              // the narrow rounds from what is drawn here, the wide ones from the whole
        const Tape& t=*look.tape;int own=0;while(own<7&&exp2f(own+1)*s*16<min(w,h))own++;
        vector<V> far(t.img.size());blooms(t.img,far,t.w,t.h,t.s,own,7);blooms(img,img,w,h,s,0,own);
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            const float x=clamp(((i+.5f)*px-ox)*t.s-.5f,0,t.w-1.01f),y=clamp(((j+.5f)*px-oy+t.oy)*t.s-.5f,0,t.h-1.01f);const int a=int(x),b=int(y);const V* p=&far[size_t(b)*t.w+a];
            img[size_t(j)*w+i]+=mix(mix(p[0],p[1],x-a),mix(p[t.w],p[t.w+1],x-a),y-b);}
    }
    const float fade=c.fade()*out;
    if(!bare&&Gate::open){const float dim=powf(fade,2.2f);if(dim<1)for(V& p:img)p*=dim;Gate::open->add(img,nearness(),w,h,s,ox,oy,reach());return;}      // the film makes the picture
    if(!bare&&Cine::on()){
        const float dim=powf(fade,2.2f);if(dim<1)for(V& p:img)p*=dim;filmed(img,w,h,s,reach(),c.tick);
        for(int j=0;j<h;j++)for(int i=x0;i<x0+wide;i++){const V& p=img[size_t(j)*w+i];unsigned char* o=buf+3*(size_t(j)*wide+i-x0);o[0]=(unsigned char)(255*p.x+.5f);o[1]=(unsigned char)(255*p.y+.5f);o[2]=(unsigned char)(255*p.z+.5f);}
        return;}
    for(int j=0;j<h;j++)for(int i=x0;i<x0+wide;i++){
        float u=(i-x0+.5f)/wide-.5f,v=(j+.5f)/h-.5f;if(close())u=((i+.5f)*px-ox)/WIDTH-.5f,v=((j+.5f)*px-oy+over)/(HEIGHT+2*over)-.5f;      // the corners of the whole are dark, not those of a part
        float dist=2.6f*u*u+1.54f*v*v;
        int id=j*w+i;
        V p=img[id]*(his?1.f:1.06f-.45f*dist);
        float y=luma(p);
        p=mix(p,white*y,.035f+.2f*ss(.65f,7,y));
        float grain=(rnd(id+c.tick*187163u)+rnd(id+747399u+c.tick*467117u)-1)*(his?.0035f:.009f+.009f*ss(0,.28f,y));
        auto byte=[&](float x){
            x=max(x,0.f);x=x*x/(x+.0050f);
            // Soft shoulder and raised toe. Keep the low end out of crushed black.
            float q=x*(1.34f*x+.76f)/(x*(1.34f*x+1.05f)+.66f);
            return (unsigned char)(255*clamp((sqrtf(q+.0003f)+grain)*fade)+.5f);
        };
        unsigned char* o=buf+3*(size_t(j)*wide+i-x0);o[0]=byte(p.x);o[1]=byte(p.y);o[2]=byte(p.z);
    }
}
