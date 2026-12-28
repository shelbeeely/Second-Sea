#pragma once
#include "core.h"
#include <fstream>

// Local RGB24 print. Filter in linear light before the image reaches the water.
struct DockPrint {
    vector<vector<V>> levels;
    void load(const std::string& path){
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        constexpr int w=768,h=1024;
        if(!file || file.tellg()!=w*h*3)throw std::runtime_error("Expected 768x1024 RGB24 dock artwork");
        vector<unsigned char> rgb(w*h*3);
        file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(rgb.data()),rgb.size()))throw std::runtime_error("Short dock artwork");
        float linear[256];
        for(int i=0;i<256;i++){
            float v=i/255.f;
            linear[i]=v<=.04045f?v/12.92f:powf((v+.055f)/1.055f,2.4f);
        }
        levels.emplace_back(w*h);
        for(int i=0;i<w*h;i++)
            levels[0][i]={linear[rgb[3*i]],linear[rgb[3*i+1]],linear[rgb[3*i+2]]};
        for(int a=w/2,b=h/2;a>=3;a/=2,b/=2){
            levels.emplace_back(a*b);
            const auto &prev=levels[levels.size()-2];
            for(int y=0;y<b;y++)for(int x=0;x<a;x++){
                int k=4*a*y+2*x;
                levels.back()[a*y+x]=(prev[k]+prev[k+1]+prev[k+2*a]+prev[k+2*a+1])*.25f;
            }
        }
    }
    V sample(float u,float v,float footprint)const{
        auto tap=[&](int l){
            int w=768>>l,h=1024>>l;
            float x=std::clamp(u*w-.5f,0.f,float(w-1)),y=std::clamp(v*h-.5f,0.f,float(h-1));
            int a=int(x),b=int(y),right=min(a+1,w-1),below=min(b+1,h-1);
            const auto &m=levels[l];
            return mix(mix(m[b*w+a],m[b*w+right],x-a),mix(m[below*w+a],m[below*w+right],x-a),y-b);
        };
        float l=std::clamp(log2f(max(1.f,footprint)),0.f,float(levels.size()-1));
        return mix(tap(int(l)),tap(min(int(l)+1,int(levels.size()-1))),fract(l));
    }
};

// Printed lock advertisements. Coordinates are centered on each physical sheet.
inline V lockPrint(P p, bool coffee, float wear) {
    const V paper{.52f,.64f,.44f}, ink{.012f,.052f,.056f}, red{.49f,.047f,.016f};
    const float edge=min((coffee?10.f:6.5f)-abs(p.x),(coffee?12.f:15.f)-abs(p.y));
    if(edge<.65f)return edge<.25f?ink:V{.44f,.29f,.089f};
    const float x=p.x,y=p.y;
    auto oval=[&](float u,float v,float a,float b){
        return sq((x-u)/a)+sq((y-v)/b);
    };
    V print=paper*(.65f+.19f*ss(-.2f,.2f,sinf(16*atan2f(x,y+3))));
    if(coffee){
        // Saucer, loop handle, porcelain highlights and dark coffee.
        if(oval(-1,-3,7,1.3f)<1) print=ink;
        if(oval(-1,-2.8f,6.5f,1)<1) print=paper;
        if(oval(-6,1,2,2.15f)<1 && oval(-6,1,1.25f,1.45f)>1)print=paper;
        if(y>=-2.8f && y<=3 && abs(x+1)<4.6f+.24f*y)
            print=mix(V{.045f,.14f,.105f},paper,ss(-5,3,x));
        if(oval(-1,3,5.34f,1.36f)<1)print=paper;
        if(oval(-1,3,4.9f,1)<1)print=ink;
        if(y>4 && y<10 && abs(x+1+.62f*sinf(1.35f*y))<.35f)print=V{.87f,.91f,.66f};
        if(y>3 && abs(x-.89f*y+1.65f)<.35f)print=ink;
        if(y<-5.5f)print=V{.024f,.087f,.067f};
    }else{
        // Fluted crimson cocktail shaker with a chrome shoulder and cap.
        if(y>-7 && y<5 && abs(x)<2.8f+.09f*y)
            print=red*(.48f+.84f*ss(-3,1,x)+.4f*bell((x-1.4f)*3));
        if((y>=5 && y<7 && abs(x)<3.3f-.86f*(y-5)) ||
           (y>=7 && y<=9 && abs(x)<1.45f) || (abs(y+7)<.32f && abs(x)<2.4f))
            print=mix(ink,paper,.5f+.45f*cosf(2.4f*x));
        if(y<-10)print=ink;
    }
    return print*(.93f+.26f*wear);
}
