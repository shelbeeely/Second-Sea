#pragma once
#include "cut.h"
#include "volume.h"

struct Plate : Canvas {
    Cut c;
    std::string cache;
    struct Drop {V pos,vel;float radius;};
    vector<Drop> drops;
    vector<V> sea;
    V dark=rgb(0x06111d);
    float squall;
    Plate(int f,int width,const std::string& dir):Canvas(width),c(f),cache(dir){
        char buf[64];
        snprintf(buf,sizeof buf,"/rain%03d.bin",(f-Cut::marks[c.shot]+13*c.shot)%288);
        drops=readData<Drop>(cache+buf);
        if(c.horizon<HEIGHT+100){
            snprintf(buf,sizeof buf,"/sea%04d.bin",f);
            sea=readData<V>(cache+buf,65536);
        }
        squall=(.33f*bell((c.t-3.39f)*20)+.62f*bell((c.t-3.65f)*12)+.31f*bell((c.t-3.81f)*8));
    }
    void sky();
    void land();
    void beacon();
    void architecture();
    void crown();
    void shaft(bool front);
    void island();
    void bird(P p,float size,float phase);
    void whale(Whale w,int index);
    void water();
    void spray();
    void mist();
    void stacks();
    void runoff(Whale w,int index);
    void rain();
    void buoy();
    void glass();
    void lettering();
    void print(unsigned char* buf);
    void tree(P o,float height,V tint,uint32_t seed);
    void draw(unsigned char* buf);
};
