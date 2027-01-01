#pragma once
#include "scatter.h"
// What the renderer is asked for beyond a width and frames. Without any of it the
// pictures are the film's own: 1920 x 816 units, 24 a second, eight bits.
struct Options {
    int pov=0;                    // --crash-pov: whose picture of the wreck and the swim, as in Plate::Pov
    float shape=0;                 // --shape: how high the picture is for a width of one. 0 is the film's own
    float left=0,right=1;          // and which part of its width is kept: `phone` stands upright, round the words over the wreck
    Look part;                     // --part X:Y:N: only what lies round that place of the picture, N times as close, drawn that finely
    int rate=FPS;                  // --rate 24, 60 or 120: frames are then counted at this rate
    int shutter=1;                 // --shutter N: moments averaged over a 180 degree shutter
    std::string grade;             // --grade tv, pixel or archive: 16-bit PQ instead of eight bits
    std::string light;             // --light FILE: one line of brightness figures for each frame
                                   // --new scatter, --plain scatter: with light inside skin, waves and leaves, or without
    static int whole(const std::string& s){return s.empty()||s.size()>4||s.find_first_not_of("0123456789")!=s.npos?-1:atoi(s.c_str());}
    // Takes the options out of `args` and leaves the frames. False if one is not understood.
    bool take(vector<std::string>& args){
        vector<std::string> rest;
        for(size_t i=0;i<args.size();i++){
            if(args[i].compare(0,2,"--")){rest.push_back(args[i]);continue;}
            if(i+1>=args.size())return false;
            const std::string key=args[i],value=args[++i];
            if(key=="--crash-pov"){pov=value=="wide"?0:value=="jack"?1:value=="follow"?2:-1;if(pov<0)return false;continue;}
            if(key=="--shape"){
                if(value=="pixel")shape=1080.f/2424;                // a phone that lies on its side
                else if(value=="desktop")shape=1080.f/1920;
                else if(value=="phone"){left=822/1920.f;right=1822/1920.f;shape=(right-left)*2424/1080;}
                else return false;}
            else if(key=="--part"){char more;if(sscanf(value.c_str(),"%f:%f:%f%c",&part.x,&part.y,&part.near,&more)!=3||part.near<1.01f||part.near>64)return false;}
            else if(key=="--rate"){rate=whole(value);if(rate!=24&&rate!=60&&rate!=120)return false;}
            else if(key=="--shutter"){shutter=whole(value);if(shutter<1||shutter>64)return false;}
            else if(key=="--grade"){if(value!="tv"&&value!="pixel"&&value!="archive")return false;grade=value;}
            else if(key=="--light")light=value;
            else if(key=="--plain"||key=="--new"){if(value!="scatter")return false;Scatter::on=key=="--new";}
            else return false;
        }
        args=rest;return true;
    }
};
