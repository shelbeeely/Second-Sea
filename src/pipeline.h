#pragma once
#include "sky.h"
#include "lighthouse.h"
#include "sea.h"
#include "abyss.h"
#include "cetacean.h"
#include "weather.h"
#include "title.h"
#include "bottle.h"
#include "optics.h"
#include "options.h"
#include "storm.h"
#include <omp.h>
#include <unistd.h>
#include <chrono>

// One function per shot layer, in depth order. Nothing is cached between
// frames, so any frame can be rendered alone.
void Plate::draw(){
    switch(c.shot){
    case 1:sky();lighthouse();glare();rain();kindle();break;
    case 2:abyss();whale(c.whales[0]);snow(900,1);break;
    case 4:abyss();whale(c.whales[0]);focus(c.iris,300,1150,11*(1-c.near));snow(700,1-c.near);becomes();kindle();break;
    case 6:split();break;
    case 7:bottle();break;
    }
}
// She sings, and it is the lamp that answers. Her iris has already turned into the lamp's glass,
// of the same size and in the same place: see Rorqual::eye(). What is round it changes here,
// in the few frames in which the flash comes up.
void Plate::becomes(){
    const float left=Cut::marks[5]-c.clockFrame;const float k=ss(OVER+1,4,left);if(left>OVER)return;
    Plate lamp(Cut::marks[1]-left,w,cache,false,oy!=0,1);lamp.shutterScale=shutterScale;lamp.sky();lamp.lighthouse();lamp.glare();lamp.rain();
    for(size_t i=0;i<img.size();i++)img[i]=mix(img[i],lamp.img[i],k);
}
// The flash: light from the middle of the lamp, bright there and faint at the edges of the frame.
void Plate::kindle(){
    if(c.kindle<.003f)return;
    const V light=V{1,.60f,.26f}*c.kindle;
    box(0,0,WIDTH,HEIGHT,[&](V& p,float x,float y){const float d=len(P{x-960,y-418});p+=light*(1.5f*expf(-sq(d/330))+.24f*expf(-sq(d/900)));});
}
