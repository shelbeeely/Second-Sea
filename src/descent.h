#pragma once
#include "swim.h"
#include "abyss.h"
#include "cetacean.h"
#include "title.h"
#include "wreck.h"
#include "air.h"
#include "sky.h"
#include "sea.h"
#include "weather.h"
#include "under.h"
// The wide shot, layer by layer: the open sea with the lighthouse, and under it the second sea.
void Plate::scene(){sky();tempest();kindled();mirror();shaft(false);water();patter();wreck(false);lighthouse();swimmer();wreck(true);mist();}
// The second sea, in depth order.
void Plate::split(const Scene* directed,float recoveryTime){
    scene();birds();spray();aglow(true);shaft(true);glare();
    if(c.line<HEIGHT){rain();driven(c.now,min(1.f,squall),c.lamp,c.line+20);}                                    // above the line only: the water comes over it
    skyline(directed);behind.build(img,w,h,s,8,oy);
    // The far one behind the rock and the bathysphere. The near one swims between them and the lens.
    auto pass=[&](bool near){if(!animalHit)for(int k=int(c.whales.size())-1;k>=0;k--)if((c.whales[k].among>0)==near)whale(c.whales[k]);};
    pass(false);drowned();pass(true);
    shoal({1500-18*(c.ride-36),c.line+330},74,90,81,V{.03f,.20f,.13f},-1);
    if(recoveryTime>=0)Crash::recovery(*this,recoveryTime);
    snow(800,.75f);meniscus();
    if(c.line>=HEIGHT){rain();driven(c.now,min(1.f,squall),c.lamp,HEIGHT);}
}
// The city as it is once every lamp in it burns, drawn once a process, without the sign and the
// whales. Her eye mirrors it.
const Pyramid& Plate::before(const std::string& cache){
    static const Pyramid city=[&]{
        Plate p(Cut::marks[7]-1,1920,cache);p.c.whales.clear();p.skyline();p.behind.build(p.img,p.w,p.h,p.s,8);p.drowned();
        Pyramid seen;seen.build(p.img,p.w,p.h,p.s,8);return seen;}();
    return city;
}
