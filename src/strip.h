#pragma once
#include "kodachrome.h"
#include "letters.h"
#include <fstream>
// One picture's length of 16 mm film and everything on it: the picture as the gate of the camera leaves it, the black between two pictures, the
// perforations down one side, what the maker printed along the edge, and down the other side the sound of the film itself as a track of light.
// All of it is light on the same emulsion and is developed with it. Seen upright with the base towards us, as it lies on a light box.
// The sizes are those of SMPTE 109 (film and perforations), 7 (the picture), 233 (what a projector shows) and 41 (the track), in mm.
struct Strip {
    static constexpr float WIDTH_=15.95f,PITCH=7.62f,SHOWN=9.65f,HIGH=.75f*SHOWN;
    static constexpr P PICTURE={7.98f,.5f*PITCH},GATE={10.26f,7.49f};static constexpr float ROUND=.38f;    // where the middle of the picture is, how large, and its corners
    static constexpr P HOLE={.90f+.915f,0},HOLES={1.83f,1.27f};static constexpr float CORNER=.25f;           // a perforation stands on the line between two pictures
    static constexpr float TRACK=14.48f,HALF=.76f;static constexpr int AHEAD=26;                              // the track, and how many pictures its sound is ahead of them
    // For a picture that is `w` wide as a projector shows it: the size of this piece.
    static int wide(int w){return 2*int(w*WIDTH_/SHOWN/2+.5f);}
    static int high(int w){return 2*int(w*PITCH/SHOWN/2+.5f);}
    static bool whole(){static const bool b=[]{const char* e=getenv("SECOND_SEA_STRIP");return e&&*e&&strcmp(e,"0");}();return b;}   // SECOND_SEA_STRIP=1: all of it, and not what a projector shows
    static float box(P at,P half,float r){const P q{fabsf(at.x)-half.x+r,fabsf(at.y)-half.y+r};return len(P{max(q.x,0.f),max(q.y,0.f)})+min(max(q.x,q.y),0.f)-r;}
    static float hole(P at){return min(box(at-HOLE,HOLES*.5f,CORNER),box(at-HOLE-P{0,PITCH},HOLES*.5f,CORNER));}
    // The sound, in one channel: build/score.wav, or SECOND_SEA_SCORE.
    static const vector<float>& score(){static const vector<float> all=[]{vector<float> v;const char* e=getenv("SECOND_SEA_SCORE");std::ifstream f(e&&*e?e:"build/score.wav",std::ios::binary);char head[12];if(!f.read(head,12)||memcmp(head,"RIFF",4)||memcmp(head+8,"WAVE",4)){fprintf(stderr,"There is no sound for the track of the film: run make bake first\n");exit(2);}
        char id[4];uint32_t size;int channels=2;while(f.read(id,4)&&f.read(reinterpret_cast<char*>(&size),4)){if(!memcmp(id,"fmt ",4)){vector<char> b(size);f.read(b.data(),size);int16_t c;memcpy(&c,&b[2],2);channels=c;}
            else if(!memcmp(id,"data",4)){vector<int16_t> b(size/2);f.read(reinterpret_cast<char*>(b.data()),size);v.resize(b.size()/channels);for(size_t n=0;n<v.size();n++){float s=0;for(int c=0;c<channels;c++)s+=b[n*channels+c];v[n]=s/(32768.f*channels);}break;}
            else f.seekg(size+(size&1),std::ios::cur);}return v;}();return all;}
    // How wide the clear line of the track is at this moment of the film, in seconds, from 0 to 1. It swings about its middle with the sound. Where it
    // is quiet the line is narrow, or one would hear the grain: the recorder lets it open only as far as the sound needs.
    static float clear(double t,double span){
        constexpr int RATE=48000;const auto& s=score();const auto at=[&](long n){return n<0||n>=long(s.size())?0.f:std::clamp(s[size_t(n)],-1.f,1.f);};
        const double a=(t-.5*span)*RATE,b=(t+.5*span)*RATE;float now=0;int got=0;for(long n=long(floor(a+.5));n<=long(floor(b+.5));n++){now+=at(n);got++;}now/=max(1,got);
        float loud=0;for(int k=-24;k<=24;k++){const long n=long(t*RATE)+k*60;float top=0;for(int q=0;q<60;q+=3)top=max(top,fabsf(at(n+q)));loud=max(loud,top*ss(1.25f,.5f,abs(k)/24.f));}
        return std::clamp(.045f+.495f*max(1.04f*loud,fabsf(now))+.46f*now,0.f,1.f);}
    // Light on the film from what is not the picture. `far` is how far along the roll this piece begins, in mm.
    static void print(vector<V>& light,int w,int h,float mm,int frame,double far){
        vector<float> half(h);for(int j=0;j<h;j++)half[j]=HALF*clear((frame+AHEAD+(j+.5)/h)/FPS,1./(h*FPS));
        // The maker's lamp writes this every three inches, and for 1951 a disc and a cross.
        static const char* const WORDS="KODACHROME SAFETY FILM";constexpr float CAP=.46f,GAP=.24f,EVERY=76.2f,BASE=.20f,PEN=.032f;
        struct Line {P a,b;};static const vector<Line> lines=[]{vector<Line> v;float x=0;for(const char* c=WORDS;*c;c++){const auto g=Letters::glyph(*c);for(const auto& l:g.stroke)for(size_t k=1;k<l.size();k++)v.push_back({{x+l[k-1].x*CAP,l[k-1].y*CAP},{x+l[k].x*CAP,l[k].y*CAP}});x+=(g.wide+GAP)*CAP;}return v;}();
        static const float end=Letters::width(WORDS,CAP,GAP)+.35f;
        #pragma omp parallel for
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            const P at{.5f*WIDTH_+(i+.5f-.5f*w)*mm,.5f*PITCH+(j+.5f-.5f*h)*mm};V& to=light[size_t(j)*w+i];
            to+=V{1,1,1}*(1.3f*ss(.004f,-.004f,fabsf(at.x-TRACK)-half[j]));
            if(at.x<BASE-.1f||at.x>BASE+CAP+.1f)continue;
            const P q{float(fmod(far+at.y,double(EVERY)))-20,at.x-BASE};if(q.x<-.1f||q.x>end+1.4f)continue;float d=1;             // it reads down the film, its feet to the edge
            if(q.x<end-.2f)for(const Line& l:lines){const P e=l.b-l.a,f=q-l.a;d=min(d,len(f-e*clamp(dot(f,e)/max(1e-9f,dot(e,e))))-PEN);}
            else{const P a=q-P{end+.23f,.23f},b=q-P{end+.86f,.23f};d=min(len(a)-.21f,min(box(b,{.21f,.075f},0),box(b,{.075f,.21f},0)));}
            to+=V{1.5f,.62f,.10f}*ss(.012f,-.012f,d);}}
};
