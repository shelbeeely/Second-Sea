#pragma once
#include "sky.h"
#include "lighthouse.h"
#include "sea.h"
#include "abyss.h"
#include "cetacean.h"
#include "weather.h"
#include "title.h"
#include "descent.h"
#include "optics.h"
#include "options.h"
#include "storm.h"
#include "crash.h"
#include <omp.h>
#include <unistd.h>
#include <chrono>

// One function per shot layer, in depth order. Nothing is cached between
// frames, so any frame can be rendered alone.
void Plate::draw(){
    switch(c.shot){
    case 2:Crash::draw(*this,false,c.local);break;
    case 4:{
        vector<V> wreck;
        const float eye=ss(88,108,c.local*FPS);
        if(eye<1){
            Crash::draw(*this,true,c.local);
            if(eye==0)break;
            wreck=img;
        }
        abyss();whale(c.whales[0]);focus(c.iris,300,1150,11*(1-c.near));snow(700,1-c.near);becomes();kindle();
        if(!wreck.empty())for(size_t i=0;i<img.size();i++)img[i]=mix(wreck[i],img[i],eye);
        break;}
    case 6:split();kindle();break;
    }
}
// She sings, and it is the lamp that answers. Her iris has already turned into the lamp's glass,
// of the same size and in the same place: see Rorqual::eye(). What is round it changes here,
// in the few frames in which the flash comes up.
void Plate::becomes(){
    const float left=Cut::marks[5]-c.clockFrame;const float k=ss(OVER+1,4,left);if(left>OVER)return;
    Plate lamp(Cut::marks[1]-left,w,cache,oy!=0,1);lamp.shutterScale=shutterScale;lamp.split();
    for(size_t i=0;i<img.size();i++)img[i]=mix(img[i],lamp.img[i],k);
}
// The flash: light from the middle of the lamp, bright there and faint at the edges of the frame.
void Plate::kindle(){
    if(c.kindle<.003f)return;
    const V light=V{1,.60f,.26f}*c.kindle;
    box(0,0,WIDTH,HEIGHT,[&](V& p,float x,float y){const float d=len(P{x-960,y-418});p+=light*(1.5f*expf(-sq(d/330))+.24f*expf(-sq(d/900)));});
}
