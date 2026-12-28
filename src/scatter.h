#pragma once
#include "core.h"
// Light that goes into a thing and comes out of it somewhere else: out of skin, through the
// crest of a wave, through a leaf. Goal 8 of docs/ROADMAP.md, asked for by the owner on
// 2026-12-28. Off until its light is right: `--new scatter` draws with it, `--plain scatter` without.
struct Scatter {
    static inline bool on=false;

    // Skin. Light spreads in it and comes out round about, red the furthest, as in Burley's
    // "normalized diffusion": what leaves at a distance r is (exp(-r/d)+exp(-r/3d))/(8 pi d r).
    // The mean way is 2.5 d. These are d for red, green and blue in metres, of the order
    // known for fair skin over fat. They are chosen, not measured on a whale.
    static constexpr V SKIN={.0017f,.00095f,.00065f};
    static constexpr int TAPS=32;
    struct Tap {float x,y;V share;};
    // Points on a disc, in pixels, as thick as the light of the widest colour is. The others
    // take less from those further out. The shares of each colour add up to one, so that
    // skin gives back all the light it gets, and no more.
    static vector<Tap> taps(float metre){
        vector<Tap> v;V all;const float d=SKIN.x*metre;
        for(int i=0;i<TAPS;i++){
            // How far out all but a share u of the light has left, by halving.
            const float u=1-(i+.5f)/TAPS;float a=0,b=40;
            for(int k=0;k<24;k++){const float m=(a+b)*.5f;(.25f*expf(-m)+.75f*expf(-m/3)>u?a:b)=m;}
            const float r=a*d,turn=i*2.39996f;
            auto out=[&](float e){e*=metre;return (expf(-r/e)+expf(-r/(3*e)))/e;};
            const V q=V{1,out(SKIN.y)/out(SKIN.x),out(SKIN.z)/out(SKIN.x)};
            v.push_back({r*cosf(turn),r*sinf(turn),q});all+=q;
        }
        for(Tap& t:v)t.share=t.share*V{1/all.x,1/all.y,1/all.z};
        return v;
    }
    // `lit` is the light that falls on every pixel of an animal, `depth` how near it is, in
    // pixels, with nothing at all below -1e5. Comes back as what leaves it again.
    static vector<V> skin(const vector<V>& lit,const vector<float>& depth,int W,int H,float metre){
        const vector<Tap> all=taps(metre);const float gap=12*SKIN.x*metre;vector<V> out(lit.size());
        #pragma omp parallel for schedule(dynamic,16)
        for(int j=0;j<H;j++)for(int i=0;i<W;i++){
            const int id=j*W+i;if(depth[id]<-1e5f)continue;
            V sum;
            for(const Tap& t:all){
                const int x=i+int(floorf(t.x+.5f)),y=j+int(floorf(t.y+.5f)),at=y*W+x;
                // Past an edge there is no skin for it to come out of. It stays here.
                const bool same=x>=0&&y>=0&&x<W&&y<H&&abs(depth[at]-depth[id])<gap;
                sum+=lit[same?at:id]*t.share;
            }
            out[id]=sum;
        }
        return out;
    }

    // Flesh against the light: what comes through so many decimetres of it. A finger glows red at its edges.
    static V flesh(float thick){return {expf(-thick/.100f),expf(-thick/.026f),expf(-thick/.016f)};}

    // Sea water, for each metre: what it swallows of red, green and blue light, and what it turns
    // aside, nearly all of it only a little. The order of the tables for open ocean, with the
    // fine bubbles a storm beats into the first metres.
    static constexpr V TAKEN={.35f,.062f,.030f};
    static constexpr float TURNED=.16f,BUBBLES=.55f;
    // Water a breaking sea has beaten full of air is another matter: light goes from bubble to bubble and
    // much of it comes up again, turquoise, as the water between them keeps the red. What share does, after
    // Kubelka and Munk, for so much `air` (light turned aside in a metre) and water without a floor.
    static V milk(float air){
        const float back=.04f*air+1e-5f;                          // bubbles throw little of it straight back
        auto up=[&](float taken){const float q=2*taken/back;return 1+q-sqrtf(q*q+2*q);};
        return {up(TAKEN.x),up(TAKEN.y),up(TAKEN.z)};
    }
    static float henyey(float g,float k){return (1-g*g)/(4*PI*powf(1+g*g-2*g*k,1.5f));}
    // How much of the light turned aside goes off at an angle with the cosine k. A bubble throws it wider.
    static float aside(float k,float deep){return TURNED*(.97f*henyey(.92f,k)+.03f/(4*PI))+BUBBLES*expf(-deep/1.2f)*(.94f*henyey(.80f,k)+.06f/(4*PI));}
    // The way of a ray after it has gone into water. `d` points at the surface, `n` out of it.
    static V bend(V d,V n){const float k=-dot(d,n),e=1/1.34f;return d*e+n*(e*k-sqrtf(max(0.f,1-e*e*(1-k*k))));}
    static float into(float k){return .98f*(1-powf(1-clamp(k),5));}

    // A leaf of weed: what share of the light behind it gets through, olive and gold. The lamps of the
    // city are set for stone that is drawn at .055 and in truth throws back .30, so a leaf is drawn as much darker.
    static constexpr float DRAWN=.055f/.30f;
    static constexpr V LEAF={.24f*DRAWN,.33f*DRAWN,.045f*DRAWN};
    static constexpr float STAND=70;         // how far off other leaves still take light from one
};
