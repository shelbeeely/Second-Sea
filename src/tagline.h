#pragma once
#include "plate.h"
#include <fstream>
// "Would you kindly", in red under the sign: the owner's own lettering, painted stroke by stroke on the glass in
// front of the lens. tagline.py makes the file.
struct Tagline {
    int w=0,h=0;vector<unsigned char> data;                         // for each point how much paint, and when, in 4/255 of a second
    explicit Tagline(const std::string& file){
        std::ifstream f(file,std::ios::binary);int size[2]={};f.read(reinterpret_cast<char*>(size),8);
        if(!f||size[0]<2||size[1]<2||size[0]>8192||size[1]>8192)throw std::runtime_error("no lettering in "+file);
        w=size[0];h=size[1];data.resize(size_t(w)*h*2);f.read(reinterpret_cast<char*>(data.data()),data.size());
        if(!f)throw std::runtime_error("the lettering is cut short: "+file);
    }
    float at(float x,float y,int k)const{
        x=clamp(x,0,w-1.001f);y=clamp(y,0,h-1.001f);const int i=int(x),j=int(y);const float u=x-i,v=y-j;
        auto d=[&](int a,int b){return float(data[(size_t(j+b)*w+i+a)*2+k]);};
        return mix(mix(d(0,0),d(1,0),u),mix(d(0,1),d(1,1),u),v)/255;
    }
};
// `q` seconds into the lettering. `left` goes from 1 to 0 as it runs off. `middle` and `wide` are its picture's, on the plate.
inline void Plate::tagline(const Tagline& words,float q,float left,P middle,float wide){
    if(q<=0||left<=0)return;
    const float k=words.w/wide,high=wide*words.h/words.w;
    box(middle.x-wide/2,middle.y-high/2,middle.x+wide/2,min(float(HEIGHT),middle.y+high/2+40),[&](V& back,float x,float y){
        // Going, it slides down the glass in threads.
        const float slide=(1-left)*(26+30*field.n(x*.11f,3));
        const float u=(x-middle.x+wide/2)*k,v=(y-slide-middle.y+high/2)*k;if(v<0||v>words.h-1)return;
        const float when=words.at(u,v,1)*4,a=ss(.10f,.42f,words.at(u,v,0))*ss(when-.02f,when+.06f,q);if(a<=0)return;
        const float thick=.42f+.62f*words.at(u,v,0),gone=ss(0,.45f,left-.55f*(.5f+.5f*field.n(x*.09f,y*.012f+5)));
        back=mix(back,V{.52f,.008f,.005f}*thick,.96f*a*gone);
    });
}
