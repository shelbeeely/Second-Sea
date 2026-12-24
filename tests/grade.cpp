// The colour arithmetic of src/grade.h, and the brightness of every scene for every screen.
//   make check-grade   all of it
//   make targets       only what is measured at the owner's targets, and what would meet each
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main film_main
#include "main.cpp"
#undef main
#include <cassert>
#include <cmath>
typedef std::array<double,9> D9;
typedef std::array<double,3> D3;
static D9 mul(const D9& a,const D9& b){D9 c{};for(int i=0;i<3;i++)for(int j=0;j<3;j++)for(int k=0;k<3;k++)c[3*i+j]+=a[3*i+k]*b[3*k+j];return c;}
static D3 mul(const D9& a,D3 b){D3 c{};for(int i=0;i<3;i++)for(int k=0;k<3;k++)c[i]+=a[3*i+k]*b[k];return c;}
static D9 inverse(const D9& m){
    D9 a;double det=0;
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)a[3*j+i]=m[3*((i+1)%3)+(j+1)%3]*m[3*((i+2)%3)+(j+2)%3]-m[3*((i+1)%3)+(j+2)%3]*m[3*((i+2)%3)+(j+1)%3];
    for(int k=0;k<3;k++)det+=m[k]*a[3*k];
    for(double& v:a)v/=det;
    return a;
}
static D3 xyz(double x,double y){return{x/y,1,(1-x-y)/y};}
// From light in these primaries to CIE XYZ.
static D9 space(double rx,double ry,double gx,double gy,double bx,double by,D3 white){
    const D3 r=xyz(rx,ry),g=xyz(gx,gy),b=xyz(bx,by);D9 m={r[0],g[0],b[0],r[1],g[1],b[1],r[2],g[2],b[2]};
    const D3 s=mul(inverse(m),white);
    for(int i=0;i<9;i++)m[i]*=s[i%3];
    return m;
}
static void colours(){
    const D3 d65=xyz(.3127,.3290),d60=xyz(.32168,.33767);
    const D9 bradford={.8951,.2664,-.1614,-.7502,1.7135,.0367,.0389,-.0685,1.0296};
    const D3 from=mul(bradford,d65),to=mul(bradford,d60);
    const D9 adapt=mul(inverse(bradford),mul(D9{to[0]/from[0],0,0,0,to[1]/from[1],0,0,0,to[2]/from[2]},bradford));
    const D9 film=space(.64,.33,.30,.60,.15,.06,d65),p3=space(.680,.320,.265,.690,.150,.060,d65),wide=space(.708,.292,.170,.797,.131,.046,d65),ap1=space(.713,.293,.165,.830,.128,.044,d60);
    const std::pair<const Matrix*,D9> all[]={{&FILM_ACESCG,mul(inverse(ap1),mul(adapt,film))},{&ACESCG_P3,mul(inverse(mul(adapt,p3)),ap1)},{&P3_BT2020,mul(inverse(wide),p3)}};
    for(auto& [have,want]:all)for(int i=0;i<9;i++)assert(fabs(have->m[i]-want[i])<1e-6);
    // The same as published: AP1 to BT.2020, and the first row of BT.2087.
    const D9 on=mul(mul(inverse(wide),p3),all[1].second),known={1.0258247,-.0200532,-.0057716,-.0022344,1.0045865,-.0023521,-.0050134,-.0252901,1.0303034};
    for(int i=0;i<9;i++)assert(fabs(on[i]-known[i])<1e-5);
    const D9 plain=mul(inverse(wide),film);assert(fabs(plain[0]-.6274)<1e-4&&fabs(plain[1]-.3293)<1e-4&&fabs(plain[2]-.0433)<1e-4);
    // White stays white, and there and back is the same colour.
    const V w=P3_BT2020*(ACESCG_P3*(FILM_ACESCG*white));assert(fabsf(w.x-1)<1e-5f&&fabsf(w.y-1)<1e-5f&&fabsf(w.z-1)<1e-5f);
    RNG r{77};const D9 back=inverse(plain);
    for(int i=0;i<1000;i++){
        const V p={r(),r(),r()},q=P3_BT2020*(ACESCG_P3*(FILM_ACESCG*p));const D3 o=mul(back,D3{q.x,q.y,q.z});
        assert(fabs(o[0]-p.x)<1e-5&&fabs(o[1]-p.y)<1e-5&&fabs(o[2]-p.z)<1e-5);
    }
    // ST 2084 at its reference points.
    const std::pair<float,double> pq[]={{0,7.3096e-7},{1,.149946},{100,.508078},{1000,.751827},{4000,.902572},{10000,1}};
    for(auto [nits,code]:pq){assert(fabs(toPQ(nits)-code)<1e-5);assert(fabs(fromPQ(code)-nits)<=2e-4*nits+1e-9);}
}
static float top(V v){return max({v.x,v.y,v.z});}
static Grade plain(float peak=1e4f){static Screen s;s=Screen{"plain",peak,3,{}};Grade g(&s,10);g.look=Look();g.struck=0;return g;}
// With nothing set a grey is as bright as today's film on an ordinary screen, up to the
// middle tones, and brighter than that above them.
static void neutral(){
    const Grade g=plain();
    for(float x=.0005f;x<20;x*=1.03f){
        const V n=g.nits(white*x,0,1);const float old=Grade::film(x);
        assert(fabsf(n.x-n.y)<3e-4f*n.y&&fabsf(n.z-n.y)<3e-4f*n.y);
        if(x<.29f)assert(fabsf(n.y-old)<2e-3f*old);else assert(n.y>.99f*old);
        if(x>1)assert(n.y>1.25f*old);
    }
    // The same through print(): one plate in eight bits, and once more as light.
    for(float x:{.02f,.06f,.15f}){
        double sum[2]={};
        for(int k=0;k<2;k++){
            Plate p(240,320,"build/cache");std::fill(p.img.begin(),p.img.end(),V{x,x,x});if(k)p.grade=plain();
            vector<unsigned char> buf(p.img.size()*6);p.print(buf.data());
            for(size_t i=0;i<p.img.size()*3;i++){uint16_t c;memcpy(&c,&buf[2*i],2);sum[k]+=k?fromPQ(c/65535.):100*pow(buf[i]/255.,2.4);}
        }
        assert(fabs(sum[1]/sum[0]-1)<.02);
    }
}
// Whatever is set in the table: more light in is never less light out, nothing passes the
// peak or leaves P3, and in the dark no two steps are far apart. The light of a colour is its
// luminance here, for as it burns out to white its strongest channel gives way a little.
static void curves(){
    const V inks[]={{1,1,1},{1,.46f,.21f},{1,.2f,.05f},{.3f,1,.5f},{.05f,1,.1f},{.2f,.6f,1},{.05f,.1f,1},{1,.1f,.8f}};
    const D9 wide=[]{D9 m;for(int i=0;i<9;i++)m[i]=P3_BT2020.m[i];return inverse(m);}();
    for(const Screen& s:SCREENS)for(int k=0;k<SCENERY;k++)for(float struck:{0.f,.5f,1.4f}){
        Grade g(&s,10);g.look=s.look[k];g.struck=struck;
        for(V ink:inks){
            float before=0,lit=0;
            for(float x=1e-4f;x<100;x*=1.01f){
                const V n=g.nits(ink*x,.3f,1);const float now=top(n),y=.2627f*n.x+.6780f*n.y+.0593f*n.z;
                assert(now<=s.peak*1.00001f&&y>=lit*.99999f&&now>=before*.995f);
                assert(now-before<.012f+.16f*now);
                const D3 p=mul(wide,D3{n.x,n.y,n.z});
                for(double v:p)assert(v>-2e-3*now);
                before=now;lit=y;
            }
        }
        assert(top(g.nits(white,0,0))==0);
    }
}
static bool same(const Look& a,const Look& b){float x[SETTINGS],y[SETTINGS],off=0;memcpy(x,&a,sizeof x);memcpy(y,&b,sizeof y);for(int i=0;i<SETTINGS;i++)off=max(off,fabsf(x[i]-y[i]));return off<1e-6f;}
static void glides(){
    for(const Screen& s:SCREENS){
        for(int k=1;k<SCENERY;k++){
            const float t=SCENES[k].from;const Look before=Grade::blend(s,t-.51f),after=Grade::blend(s,t+.51f);
            assert(same(after,s.look[k])&&same(before,s.look[k-1]));
            if(!SCENES[k].glide)assert(same(Grade::blend(s,t-1/120.f),before)&&same(Grade::blend(s,t),after));
        }
        // From one picture to the next at 120 a second nothing jumps, but at a cut.
        for(float t=SCENES[4].from;t<COUNT/float(FPS);t+=1/120.f)for(V ink:{V{.03f,.09f,.08f},V{.6f,.4f,.2f},V{.4f,.6f,.9f},V{3,2,1}}){
            Grade a(&s,t),b(&s,t+1/120.f);a.struck=b.struck=0;
            assert(fabsf(top(a.nits(ink,.2f,1))/top(b.nits(ink,.2f,1))-1)<.03f);
        }
    }
    // Only the bolts that are near count for much.
    assert(Grade::strike(9)>1.2f&&Grade::strike(8.95f)<.05f&&Grade::strike(9.5f)==0&&Grade::strike(38.25f)<.06f);
}
// Grain adds nothing on the whole, not even next to black, and black has none.
static void grain(){
    for(const Screen& s:SCREENS)for(float x:{0.f,.0008f,.004f,.02f,.3f}){
        Grade g(&s,10);g.look=Look();g.struck=0;unsigned char to[6];double sum=0;const int many=200000;
        const double want=65535*toPQ(g.nits(white*x,0,1).y);double off=0;
        for(int i=0;i<many;i++){g.put(to,i,white*x,0,1);uint16_t c;memcpy(&c,to+2,2);sum+=c;off+=sq(c-want);}
        const double sigma=sqrt(off/many);assert(sigma>.5&&sigma<.5*64*s.grain&&fabs(sum/many-want)<.02*sigma+.6);
        g.put(to,1,white*x,0,0);for(unsigned char b:to)assert(!b);
    }
}
// --- the targets ---
static double measure(const Grade& g,const vector<Grade::Dot>& dots,float share){
    vector<float> n(dots.size());double sum=0;
    for(size_t i=0;i<n.size();i++)sum+=n[i]=top(g.nits(dots[i].film,dots[i].dist,dots[i].left));
    if(share<0)return sum/n.size();
    auto at=n.begin()+size_t(share/100*(n.size()-1));std::nth_element(n.begin(),at,n.end());return *at;
}
static bool met(const Goal& q,float target,double have){return q.how==Goal::MEET?fabs(have/target-1)<=.15:q.how==Goal::REACH?have>=.85*target:have<=target;}
// What one setting alone has to be for the target, as text. The rest of the row stays.
static std::string cure(Grade g,const vector<Grade::Dot>& dots,float share,double target,float Look::*set,float lo,float hi){
    auto with=[&](float x){g.look.*set=x;return measure(g,dots,share)-target;};
    const float was=g.look.*set;const bool up=with(hi)>0;char s[32];
    if(up==(with(lo)>0))return "-";
    for(int i=0;i<13;i++){const float x=(lo+hi)/2;((with(x)>0)==up?hi:lo)=x;}
    snprintf(s,sizeof s,"%.3f>%.3f",was,(lo+hi)/2);return s;
}
// The phone has a taller frame, once `--shape pixel` is there. Then its pictures are drawn again.
template<class C> static auto taller(bool on,int)->decltype(C::pixel=on,true){C::pixel=on;return true;}
template<class C> static bool taller(bool,...){return false;}
static int targets(int w,bool tell){
    world();town();kept();sights();sign();cloud.data=readData<V>("build/cache/sky.bin",Cloud::W*Cloud::H);
    if(tell)printf("%d wide. A setting is given as: now>what would meet the target if it alone changed; - is out of its reach.\n"
        "%-7s%-17s%-6s%-44s%9s%9s%7s  %-15s%-15s%-15s%s\n",w,"screen","scene","frame","measured","nits","target","","exposure","lights","lamps","toe");
    const int goals=sizeof(GOALS)/sizeof(Goal);int off=0;std::string lines[2][goals];vector<Grade::Dot> dots[goals];
    for(int k=0;k<2;k++){
        const bool again=taller<Canvas>(k==1,0);const Screen& s=SCREENS[k];
        #pragma omp parallel for schedule(dynamic,1) reduction(+:off)
        for(int i=0;i<goals;i++){
            const Goal& q=GOALS[i];const float target=k?q.pixel:q.tv,t=onClock(q.frame)/float(FPS);
            if(!k||again){
                Plate plate(onClock(q.frame),w,"build/cache");vector<Grade::Dot> all;all.reserve(plate.img.size());
                plate.grade=Grade(&s,t);plate.grade.kept=&all;dots[i].clear();
                vector<unsigned char> buf(plate.img.size()*6);plate.draw(buf.data());
                plate.box(q.x0,q.y0,q.x1,q.y1,[&](V& p,float,float){dots[i].push_back(all[&p-plate.img.data()]);});
            }
            const Grade g(&s,t);const double have=measure(g,dots[i],q.share),aim=target*(q.how==Goal::MEET?1:.92);const bool good=met(q,target,have);off+=!good;
            std::string help[4];
            if(tell){
                help[0]=cure(g,dots[i],q.share,aim,&Look::exposure,-4,4);help[1]=cure(g,dots[i],q.share,aim,&Look::lights,-1,6);
                help[2]=cure(g,dots[i],q.share,aim,&Look::lamps,-1.5f,6);help[3]=cure(g,dots[i],q.share,aim,&Look::toe,.0005f,1);
            }
            const char* how[]={"","over","to"};char want[24],line[240];snprintf(want,sizeof want,"%s %g",how[q.how],q.how==Goal::REACH?.85*target:target);
            snprintf(line,sizeof line,"%-7s%-17s%-6d%-44s%9.3f%9s%7s  %-15s%-15s%-15s%s",s.name,SCENES[g.scene].name,q.frame,q.name,have,want,good?"met":"OFF",help[0].c_str(),help[1].c_str(),help[2].c_str(),help[3].c_str());
            lines[k][i]=line;
        }
        for(auto& l:lines[k])puts(l.c_str());
        fflush(stdout);
    }
    return off;
}
int main(int argc,char** argv){
    if(argc>1&&!strcmp(argv[1],"targets"))return targets(argc>2?atoi(argv[2]):1920,true)>0;
    colours();neutral();curves();glides();grain();
    const int off=targets(1920,false);assert(!off);
    puts("Colours, curves, glides, grain and the brightness of every scene agree with src/grade.h.");
}
