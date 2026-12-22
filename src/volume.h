#pragma once
#include "core.h"

template<class T> vector<T> readData(std::string path, int count=0){
    FILE *file=fopen(path.c_str(),"rb");
    if(!file){perror(path.c_str());std::exit(2);}
    fseek(file,0,SEEK_END);
    size_t n=ftell(file)/sizeof(T);
    rewind(file);
    vector<T> out(n);
    if(!n||(count&&n!=size_t(count))||fread(out.data(),sizeof(T),n,file)!=n){
        fprintf(stderr,"Bad solver cache %s\n",path.c_str());std::exit(2);
    }
    fclose(file);return out;
}

// Pre-integrate the deep part of the storm. Store optical properties, not a
// painted sky. One tilted ray walks toward the key light, another toward the
// camera. RGB slots store extinction, single scattering, and indirect fill.
struct Cloud {
    static constexpr int W=2432,H=1280;
    vector<V> data;
    float noise(float x,float y,float z){
        int i=floorf(z);
        return mix(field.n(x+71*i,y+103*i),field.n(x+71*(i+1),y+103*(i+1)),smooth(z-i));
    }
    void bake(const char* path){
        data.assign(W*H,{1,0,0});
        vector<float> shadow(W*H,1),next(W*H);
        #pragma omp parallel
        for(int k=0;k<64;k++){
            float z=k*5.5f;
            #pragma omp for schedule(static)
            for(int j=0;j<H;j++)for(int i=0;i<W;i++){
                int at=j*W+i;
                float x=i-180,y=j-330;
                float a=x*.0038f+6.3f,b=y*.0067f+27.8f,c=z*.0053f+9.52f;
                float l=noise(a,b,c);
                a+=.26f*l; b+=.29f*l;
                float f=l+.57f*noise(a*2,b*2,c*2)+.29f*noise(a*4,b*4,c*4);
                float m=.64f-abs(z-170)*.0019f-.48f*ss(200,595,y);
                float d=f+m-.57f;
                if(d>-.35f){
                    d+=.21f*noise(a*8,b*8,c*8)+.135f*noise(a*16,b*16,c*16)
                      +.085f*noise(a*32,b*32,c*32)+.048f*noise(a*64,b*64,c*64);
                }
                float density=.27f*ss(-.06f,.62f,d);
                int r=min(i+3,W-1),p=max(j-4,0)*W+r;
                float incident=shadow[p]*.82f+shadow[p-1]*.18f;
                next[at]=incident*(1-density*.87f);
                V &ray=data[at];
                ray.x*=1-density;
                ray.y=mix(ray.y,incident,density);
                ray.z=mix(ray.z,.11f+.72f*ss(.74f,-.16f,d),density);
            }
            #pragma omp single
            shadow.swap(next);
        }
        FILE *file=fopen(path,"wb");
        if(!file||fwrite(data.data(),sizeof(V),data.size(),file)!=data.size()){perror(path);exit(2);}
        fclose(file);
    }
    V at(float x,float y)const{
        x=clamp(x+180,0,W-1.01f);y=clamp(y+330,0,H-1.01f);
        int i=x,j=y;
        const V* p=&data[j*W+i];
        return mix(mix(p[0],p[1],x-i),mix(p[W],p[W+1],x-i),y-j);
    }
};
inline Cloud cloud;
