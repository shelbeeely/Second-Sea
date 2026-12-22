#pragma once
#include "plate.h"
// Pyramid glare is computed before the sensor curve. Each octave gets a
// progressively broader point-spread function with less energy in its tail.
void Plate::print(unsigned char* buf){
    int nx=w,ny=h;
    vector<V> low=img;
    for(V& p:low){
        float peak=max({p.x,p.y,p.z});
        p*=min(1.f,10/(peak+.00001f))*ss(.18f,.8f,peak);
    }
    float weights[]={.12f,.12f,.125f,.16f,.18f,.2f,.17f};
    for(int l=0;l<7&&nx>=4&&ny>=4;l++){
        int nw=(nx+1)/2,nh=(ny+1)/2;
        vector<V> next(nw*nh);
        for(int j=0;j<nh;j++)for(int i=0;i<nw;i++){
            int a=j*2*nx,b=min(ny-1,2*j+1)*nx,k=i*2,q=min(nx-1,k+1);
            next[j*nw+i]=(low[a+k]+low[b+k]+low[a+q]+low[b+q])*.25f;
        }
        low.swap(next);nx=nw;ny=nh;
        float k=1.f/(2<<l);
        for(int j=0;j<h;j++){
            float y=clamp((j+.5f)*k-.5f,0,ny-1.001f);int b=int(y); y-=b;
            for(int i=0;i<w;i++){
                float x=clamp((i+.5f)*k-.5f,0,nx-1.001f);int a=int(x);x-=a;
                const V* p=&low[b*nx+a];
                pix(i,j)+=mix(mix(p[0],p[1],x),mix(p[nx],p[nx+1],x),y)*weights[l];
            }
        }
    }
    float fade=c.fade();
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        float u=(i+.5f)/w-.5f,v=(j+.5f)/h-.5f;
        float dist=2.6f*u*u+1.54f*v*v;
        int id=j*w+i;
        V p=img[id]*(1.06f-.45f*dist);
        float y=luma(p);
        p=mix(p,white*y,.035f+.2f*ss(.65f,7,y));
        float grain=(rnd(id+c.frame*187163u)+rnd(id+747399u+c.frame*467117u)-1)*(.009f+.009f*ss(0,.28f,y));
        auto byte=[&](float x){
            x=max(x,0.f);
            // Soft shoulder and raised toe. Keep the low end out of crushed black.
            float q=x*(1.34f*x+.76f)/(x*(1.34f*x+1.05f)+.66f);
            return (unsigned char)(255*clamp((sqrtf(q+.0003f)+grain)*fade)+.5f);
        };
        buf[3*id]=byte(p.x);buf[3*id+1]=byte(p.y);buf[3*id+2]=byte(p.z);
    }
}
