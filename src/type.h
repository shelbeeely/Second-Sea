#pragma once
#include "plate.h"
// Small set of drawn capitals. Stroke centers are in units of one cap height.
// No font installation, glyph textures or external lettering.
void Plate::lettering(){
    if(c.shot!=6||c.t<37.28f)return;
    float reveal=ss(37.3f,39.4f,c.t),track=4*ss(37.5f,43,c.t);
    box(0,0,1090,397,[&](V& p,float x,float y){
        p*=1-.43f*reveal*ss(1061,551,x)*ss(381,210,y);
    });
    auto text=[&](std::string word,float center,float top,float cap,float space,float delay){
        auto width=[&](char ch){
            if(ch=='S'||ch=='E')return .584f;
            if(ch=='O')return .873f;
            if(ch=='C'||ch=='D')return .781f;
            if(ch==' ')return .23f;
            return .726f;
        };
        float total=-space;
        for(char ch:word)total+=cap*width(ch)+space;
        float x=center-total*.5f;
        V cream=rgb(0xffebcb)*1.14f;
        for(char ch:word){
            float w=width(ch);
            float a=ss(37.28f+delay+x*.001f,38.91f+delay+x*.001f,c.t);
            float thin=max(1.21f,cap*.022f),bold=max(1.92f,cap*.079f);
            auto X=[&](float u,float v){return P{x+u*cap,top+v*cap};};
            auto stroke=[&](float u,float v,float b,float d,float l){line(X(u,v),X(b,d),l,cream,a);};
            auto foot=[&](float u,float v){stroke(u-.09f,v,u+.09f,v,thin);};
            auto stem=[&](float u,float strokeWidth){
                stroke(u,.01f,u,.99f,strokeWidth);foot(u,0);foot(u,1);
            };
            if(ch=='H'||ch=='E'||ch=='D')stem(.045f,bold);
            if(ch=='E'){
                stroke(0,0,w-.045f,0,thin);stroke(w-.045f,0,w-.02f,.124f,thin);
                stroke(.04f,.47f,w-.132f,.47f,thin);stroke(w-.132f,.4f,w-.132f,.54f,thin);
                stroke(0,1,w-.044f,1,thin);stroke(w-.044f,1,w,.866f,thin);
            }
            if(ch=='T'){
                stroke(0,0,w,0,thin);stroke(0,0,0,.13f,thin);stroke(w,0,w,.13f,thin);
                stroke(w/2,0,w/2,1,bold);foot(w/2,1);
            }
            if(ch=='H'){stem(w-.045f,bold);stroke(.04f,.47f,w-.04f,.47f,thin);}
            if(ch=='N'){
                stem(.045f,thin);stem(w-.045f,thin);
                stroke(.057f,.011f,w-.058f,.98f,bold*.86f);
            }
            if(ch=='D'){
                stroke(.04f,0,.29f,0,thin);stroke(.04f,1,.29f,1,thin);
                for(float v:{0.f,1.f})bez(X(.29f,v),X(.62f,v),X(w-.041f,.15f+v*.7f),X(w-.041f,.5f),thin,cream,a,false,bold/thin);
            }
            if(ch=='C'||ch=='O'){
                float start=ch=='C'?.773f:0,end=TAU-start;
                float rx=ch=='C'?.431f:.404f;
                auto point=[&](float f){return X(.44f+rx*cosf(f),.50f+.506f*sinf(f));};
                for(int i=0;i<86;i++){
                    float f=mix(start,end,i/86.f),g=mix(start,end,(i+1)/86.f);
                    line(point(f),point(g),mix(thin,bold,sq(cosf(f))),cream,a);
                }
                if(ch=='C')stroke(.748f,.047f,.764f,.22f,thin);
            }
            if(ch=='A'){
                stroke(.005f,1,w/2,-.011f,thin);stroke(w/2,.016f,w-.026f,.978f,bold);
                foot(.02f,1);foot(w-.03f,1);stroke(.14f,.644f,w-.162f,.644f,thin);
            }
            if(ch=='S'){
                bez(X(.511f,.139f),X(.43f,-.102f),X(.048f,-.047f),X(.048f,.205f),thin,cream,a,false,1.32f);
                bez(X(.048f,.205f),X(.048f,.452f),X(.53f,.494f),X(.53f,.735f),thin*1.4f,cream,a,false,bold/thin*.67f);
                bez(X(.53f,.735f),X(.53f,1.06f),X(.096f,1.109f),X(.024f,.86f),thin*1.5f,cream,a,false,.69f);
                stroke(.517f,.027f,.517f,.153f,thin);stroke(.024f,.823f,.024f,.966f,thin);
                bez(X(.06f,.258f),X(.116f,.479f),X(.436f,.438f),X(.516f,.675f),thin*1.18f,cream,a,false,1.54f);
            }
            x+=w*cap+space;
        }
    };
    // Keep the end title clear of the lighthouse and guardian. The open
    // lower third is dark water in the final composition, so the lettering
    // reads as a deliberate end card instead of crossing the tower silhouette.
    text("THE",960,604,22,14+track*.24f,0);
    text("SECOND SEA",960,644,68,21+track,.16f);
}
