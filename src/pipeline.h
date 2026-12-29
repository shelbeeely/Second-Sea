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
#include "swim.h"
#include <omp.h>
#include <unistd.h>
#include <chrono>

// One function per shot layer, in depth order. Nothing is cached between
// frames, so any frame can be rendered alone.
void Plate::draw(){
    switch(c.shot){
    case 2:Crash::draw(*this,false,c.local);break;
    case 4:
        if(pov==WIDE){
            // Hold the established split camera. Waves advance at real speed.
            Plate wide(39.65f*FPS,w,cache,h!=int(roundf(w*float(HEIGHT)/WIDTH)),-1,true,60+c.local);
            wide.shutterScale=shutterScale;
            if(bindSplit)bindSplit(wide);
            wide.c.whales.clear();
            wide.split(nullptr,c.local);
            img.swap(wide.img);
        }else Crash::draw(*this,true,c.local);
        break;
    case 6:
        if(Swim::on(c)){if(pov==JACK){Swim::Own(*this).draw();break;}Swim::frame(*this);}
        split();break;
    }
}
