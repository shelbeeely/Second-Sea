// Jack's eyes are what those who measured eyes say they are, and light goes through them and stays as much as it was.
#include "eye.h"
#include <cassert>
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    assert(!Eye::on()||getenv("SECOND_SEA_CAMERA"));
    // Wide in the dark and narrow by day, as Watson and Yellott have it for ten square degrees and a man of 28 and a half.
    float last=9;for(float l:{.01f,.1f,1.f,10.f,100.f,1000.f,10000.f}){const float d=Eye::pupil(l,1900);printf("%g cd/m2: a pupil of %.2f mm. ",l,d);assert(d<last&&d>1.9f&&d<8);last=d;}printf("\n");
    // What strays and what does not is all of the light: .384 and .478 and .138 are one.
    double near=0,wide=0,ring=0,where=0;for(int i=0;i<900000;i++){const double a=(i+.5)*1e-4,w=TAU*sin(a*PI/180)*1e-4*PI/180;near+=Eye::near_(a)*w;wide+=Eye::wide(a)*w;const double r=Eye::ring(a,.55f)*w;ring+=r;where+=r*a;}
    printf("Of the light %.3f strays near and %.3f far; %.3f is in the ring at %.2f degrees.\n",near,wide,ring,where/ring);
    assert(fabs(near-.478)<.005&&fabs(wide-.138)<.003&&ring<.02&&fabs(where/ring-2.9)<.15);
    // There and back again through the transform is where it was.
    {constexpr int W=64,H=32;vector<wave::C> a(W*H);RNG r{5};for(auto& c:a)c={r(),r()};auto b=a;wave::turn(b,W,H,false);wave::turn(b,W,H,true);float off=0;for(size_t i=0;i<a.size();i++)off=max(off,std::abs(a[i]-b[i]));assert(off<1e-5f);}
    const int w=960,h=408;const float F=1120;
    // By day a grey card is as grey as it was. By night a red one sinks and loses some of its colour, and a fire keeps its own.
    const auto card=[&](V c){vector<V> img(size_t(w)*h,c);see(img,w,h,vector<float>(img.size(),.1f),F,10);return img[200*w+480];};
    const V day=card({2,2,2}),red=card({.02f,.002f,.002f}),fire=card({6,2,.4f});
    printf("A card of 2 is %.3f; a dark red one of .020 .002 is %.4f %.4f; fire 6 2 .4 is %.2f %.2f %.2f.\n",day.y,red.x,red.y,fire.x,fire.y,fire.z);
    assert(day.y>1.6f&&day.y<2.1f&&fabsf(day.x/day.z-1)<.12f);assert(red.x<.8f*.02f&&red.x/red.y<.8f*10);assert(fire.x/fire.z>10);
    // A lamp in the dark has fine rays and a ring of colours round it, red outside. None of it is brighter than the lamp, and no place is darker than it was.
    {vector<V> img(size_t(w)*h,V{.01f,.01f,.01f});const int x=480,y=204;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)img[(y+j)*w+x+i]={30,30,30};
     const auto was=img;see(img,w,h,vector<float>(img.size(),0),F,1e5f,{{{961,409},V{1,1,1}*(.5f*Eye::LAMP)}});
     const auto round=[&](float l,int c){vector<float> v;for(int k=0;k<720;k++){const float a=k*TAU/720;const V p=img[int(y+l*sinf(a)+.5f)*w+int(x+l*cosf(a)+.5f)];v.push_back(c==0?p.x:c==1?p.y:p.z);}return v;};
     const auto mean=[](const vector<float>& v){float s=0;for(float q:v)s+=q;return s/v.size();};
     const auto v=round(14,1);const float m=mean(v),top=*std::max_element(v.begin(),v.end()),low=*std::min_element(v.begin(),v.end());printf("Fourteen pixels from a lamp it is %.3f: %.3f in the brightest ray and %.3f between two.\n",m,top,low);assert(top>1.5f*low&&m>.1f);
     float peak[3];for(int c=0;c<3;c+=2){float best=0;for(int l=20;l<42;l++){const float q=mean(round(l,c))-.5f*(mean(round(l-7,c))+mean(round(l+7,c)));if(q>best)best=q,peak[c]=l;}}
     printf("The ring stands at %.0f pixels in blue and %.0f in red.\n",peak[2],peak[0]);assert(peak[0]>peak[2]&&peak[2]>=22&&peak[0]<=36);
     float least=9;for(size_t i=0;i<img.size();i++)least=min(least,luma(img[i])/min(.01f,luma(was[i])));printf("Nowhere is it darker than %.2f of what it was, not at the edges either.\n",least);assert(least>.9f);}
    // As a swell lifts him and the lamp goes out of the top of the picture, its glare fades and does not go out at a stroke.
    {float last=0,most=0;for(int k=0;k<14;k++){const float top=30-5.f*k;vector<V> img(size_t(w)*h,V{.05f,.05f,.05f});const int y=int(.5f*top);for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++)if(y+j>=0&&y+j<h)img[(y+j)*w+480+i]={3,3,3};
        see(img,w,h,vector<float>(img.size(),0),F,1e5f,{{{961,top},V{1,1,1}*(.5f*Eye::LAMP)}});float here=0;for(int i=400;i<560;i++)here+=img[34*w+i].y/160;if(k)most=max(most,max(here/last,last/here));last=here;}
     printf("Lifted past the edge, from step to step the glare changes by %.2f at most.\n",most);assert(most<1.25f);}
    // Smoke that lets a third of the lamp through lets a third of its glare through.
    {float here[2];for(int k=0;k<2;k++){vector<V> img(size_t(w)*h);for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++)img[(204+j)*w+480+i]=V{3,3,3}*(k?1/3.f:1.f);
        see(img,w,h,vector<float>(img.size(),0),F,1e5f,{{{961,409},V{1,1,1}*(.5f*Eye::LAMP)}});here[k]=0;for(int i=400;i<560;i++)here[k]+=img[234*w+i].y;}
     printf("Behind smoke that takes two thirds of it the lamp dazzles %.2f as much.\n",here[1]/here[0]);assert(fabsf(here[1]/here[0]-1/3.f)<.06f);}
    // His hand before his face is soft while he looks at the tower, and its edge lies over what is behind it.
    {vector<V> img(size_t(w)*h);vector<float> u(img.size(),0);for(int j=0;j<h;j++)for(int i=0;i<w;i++){const bool hand=i<480;img[j*w+i]=hand?V{.02f,.02f,.02f}:V{.4f,.4f,.4f};u[j*w+i]=hand?2:0;}
     see(img,w,h,u,F,1e5f);int soft=0;for(int i=440;i<520;i++){const float q=img[204*w+i].y;soft+=q>.08f&&q<.3f;}printf("The edge of a hand half a metre away is %d pixels wide.\n",soft);assert(soft>=2&&soft<=14);}
}
