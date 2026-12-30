#include "fabric.h"
#include <cstring>
// The fitting room: the people of wardrobe.h before a roll of grey paper, in the light of a portrait studio.
//   build/fitting OUT.ppm WIDTH HEIGHT NAMES|all [view=front|back|side|head|LIFT,TURN,HIGH,SPAN] [pose=own|CLIP:SECONDS] [rays=48] [gap=6.2]
// Several names, with commas between them, stand in a row.
using namespace Wardrobe;
struct Studio {
    Mesh m;float floor=0;
    V key{-26,34,40},kx{9,0,5.8f},ky{-3,9,-6},rim{30,30,-34},rx{6,0,5},ry{0,9,0};
    static V sky(V d){return mix(V{.22f,.225f,.24f},V{.62f,.64f,.68f},ss(-.3f,.9f,d.y))+V{.35f,.36f,.38f}*ss(.55f,.95f,-d.x*.35f+d.y*.35f+d.z*.85f);}
    static V paper(V p){return V{.285f,.275f,.262f}*(1+.02f*Noise::n(p.x*.3f,p.z*.3f+p.y*.2f));}
    // The sweep: a floor that runs up into a wall.
    float backdrop(V o,V d,V& n)const{
        constexpr float WALL=-34,R=16;float t=1e30f;
        if(d.y<0){const float s=(floor-o.y)/d.y;if(s>1e-3f&&o.z+d.z*s>WALL+R){t=s;n={0,1,0};}}
        if(d.z<0){const float s=(WALL-o.z)/d.z;if(s>1e-3f&&s<t&&o.y+d.y*s>floor+R){t=s;n={0,0,1};}}
        const float oy=o.y-floor-R,oz=o.z-WALL-R,a=d.y*d.y+d.z*d.z,b=oy*d.y+oz*d.z,c=oy*oy+oz*oz-R*R,h=b*b-a*c;
        if(h>0){const float s=(-b+sqrtf(h))/a;if(s>1e-3f&&s<t){const float y=oy+d.y*s,z=oz+d.z*s;if(y<=0&&z<=0){t=s;n=V{0,-y,-z}/R;}}}
        return t;
    }
    V light(V p,V v,const Stuff& s,uint32_t& r)const{
        const auto any=[&]{return rnd(++r)-.5f;};V o;
        const auto lamp=[&](V at,V x,V y,V ink){
            const V q=at+x*(2*any())+y*(2*any())-p;const float far=sqrtf(dot(q,q));const V l=q/far;const V c=s.back(l,v);if(max({c.x,c.y,c.z})<=0)return;
            Hit h;h.t=far;if(m.cast<true>(p+s.n*.004f+l*.006f,l,h))return;o+=c*ink;};
        lamp(key,kx,ky,V{1.36f,1.29f,1.20f});lamp(rim,rx,ry,V{1.15f,1.22f,1.35f});return o;
    }
    V trace(V o,V d,float cone,uint32_t& r)const{
        V sum,gain{1,1,1};float way=0;
        for(int bounce=0;bounce<3;bounce++){
            Hit h;V n;const float wall=backdrop(o,d,n);h.t=wall;Stuff s;V p;
            if(m.cast<false>(o,d,h)){way+=h.t;p=o+d*h.t;s=made(m.skin[h.tri],m.face[h.tri],h.u,h.v,d,cone*way*(bounce?6:1));}
            else if(wall<1e29f){way+=wall;p=o+d*wall;s.n=n;s.ink=paper(p);s.rough=.9f;s.mirror={.01f,.01f,.01f};}
            else{sum+=gain*sky(d);break;}
            sum+=gain*light(p,d*-1,s,r);
            const auto one=[&]{return rnd(++r);};
            // On to the room: by the shine or by the colour.
            const float e=max(.03f,-dot(s.n,d)),f=powf(1-e,5);const V F=s.hair?V{.02f,.02f,.02f}:s.mirror+(V{1,1,1}-s.mirror)*(f*(1-s.rough)*(1-s.rough));const float shine=clamp(luma(F)/(luma(F)+luma(s.ink)+.02f),.06f,.94f);
            if(one()<shine){const float a=s.rough*s.rough,u=one(),c=sqrtf((1-u)/(1+(a*a-1)*u)),z=sqrtf(max(0.f,1-c*c)),w=TAU*one();V x,y;basis(s.n,x,y);const V hn=norm(x*(z*cosf(w))+y*(z*sinf(w))+s.n*c);d=d-hn*(2*dot(d,hn));if(dot(d,s.n)<=0)break;gain=gain*F/shine;}
            else{d=hemisphere(s.n,one(),one());gain=gain*s.ink/(1-shine);if(s.hair)gain=gain*.8f;}
            o=p+s.n*.004f+d*.006f;if(bounce&&luma(gain)<.02f)break;
        }
        return sum;
    }
};
static V film(V c){                                                    // the shoulder of a film, by channel, a little of it by brightness
    const auto f=[](float x){x=max(0.f,x*.92f);return (x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f);};
    return {f(c.x),f(c.y),f(c.z)};
}
int main(int argc,char** argv){
    if(argc<5){fprintf(stderr,"fitting OUT.ppm WIDTH HEIGHT NAMES|all [view=] [pose=] [rays=] [gap=]\n");return 2;}
    const int W=atoi(argv[2]),H=atoi(argv[3]);std::string names=argv[4],view="front",pose="own";int rays=48,strands=0;float gap=7.4f;
    for(int i=5;i<argc;i++){const std::string a=argv[i];const auto e=a.find('=');const std::string k=a.substr(0,e),v=a.substr(e+1);
        if(k=="view")view=v;else if(k=="pose")pose=v;else if(k=="rays")rays=atoi(v.c_str());else if(k=="gap")gap=atof(v.c_str());else if(k=="strands")strands=atoi(v.c_str());else{fprintf(stderr,"What is %s?\n",argv[i]);return 2;}}
    vector<const Look*> who;
    if(names=="all")for(const auto& l:closet().looks)who.push_back(&l);
    else for(size_t i=0;i<=names.size();){size_t j=names.find(',',i);if(j==std::string::npos)j=names.size();who.push_back(&closet().find(names.substr(i,j-i)));i=j+1;}
    float turn=.0f,lift=.04f,high=8.6f,span=20.5f;                      // the lens: round him, over the level, what height it looks at, how much it sees
    if(view=="back")turn=3.14159f;else if(view=="side")turn=1.5f;else if(view=="head"){high=0;span=5.2f;turn=.0f;}
    else if(view!="front"&&sscanf(view.c_str(),"%f,%f,%f,%f",&lift,&turn,&high,&span)!=4)return 2;
    if(!strands)strands=span<8?6:span<14?4:3;
    Studio s;int at=0;
    for(const Look* l:who){
        Pose p=l->stance[0];
        if(pose!="own"){
            static const std::pair<const char*,Jack::Motion> CLIP[]={{"recovery",Jack::Motion::Recovery},{"surface",Jack::Motion::Surface},{"travel",Jack::Motion::Travel},{"stand",Jack::Motion::Stand},{"board",Jack::Motion::Board}};
            const auto c=pose.find(':');bool ok=pose=="rest";for(auto& j:p)if(ok)j={Quat{1,{}},{}};
            for(auto [n,m]:CLIP)if(pose.substr(0,c)==n){p=Jack::rig().transforms(m,c==std::string::npos?0:atof(pose.c_str()+c+1));ok=true;}
            if(!ok)return 2;
            const V away=p[0].t;for(auto& j:p)j.t=j.t-away;}                  // he stays before the lens, wherever the clip takes him
        Builder b(s.m);const float a=turn+(who.size()>1&&view=="front"?.10f*((at*7)%5-2):0);b.X={cosf(a),0,-sinf(a)};b.Z={sinf(a),0,cosf(a)};
        b.O={(at-.5f*(who.size()-1))*gap,l->tall(),0};draw(b,*l,p,strands);
        if(view=="head"){const auto& h=p[Jack::rig().head];const V q=(h.q.rotate({0,7.15f,0})+h.t)*l->scale();high+=(l->tall()+q.y)/who.size();}
        at++;
    }
    s.m.build();faces();
    const float D=span*3.4f;const V aim{0,high,0},ahead=norm(V{0,-sinf(lift),-cosf(lift)}),right{1,0,0},up=cross(right,ahead),eye=aim-ahead*D;const float cone=span/H/D;
    vector<uint8_t> out(size_t(W)*H*3);
    #pragma omp parallel for schedule(dynamic,2)
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        V c;uint32_t r=hash32(uint32_t(y)*W+x);const float shift=rnd(r+7),shift2=rnd(r+9);
        for(int k=0;k<rays;k++){
            const float u=(k+shift)/rays,v=fmodf(k*.6180340f+shift2,1);const float px=(x+u-.5f*W)/H*span,py=(.5f*H-y-v)/H*span;
            V q=s.trace(eye,norm(ahead*D+right*px+up*py),cone,r);const float b=luma(q);c+=q*(b>6?6/b:1);}
        c=film(c/float(rays));const float g[3]={c.x,c.y,c.z};for(int k=0;k<3;k++)out[(size_t(y)*W+x)*3+k]=uint8_t(clamp(255*sqrtf(clamp(g[k]))+rnd(r+=3)-.5f+.5f,0,255));
    }
    FILE* f=fopen(argv[1],"wb");if(!f)return 1;fprintf(f,"P6 %d %d 255\n",W,H);const bool ok=fwrite(out.data(),1,out.size(),f)==out.size();fclose(f);return ok?0:1;
}
