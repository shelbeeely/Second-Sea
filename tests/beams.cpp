// The light in the city's water: its searchlights stand on something and throw shadows, and its lamps light what is round them.
#include "abyss.h"
#include <cassert>
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    const Scene city=Fauna::Shoal::walls();const auto& all=Searchlights::places();int roofs=0;assert(all.size()==Searchlights::ROOFS+Searchlights::FEET);
    for(const auto& p:all){
        Hit h;assert(city.nearest(p.at,{0,-1,0},h)&&h.t<9);const Mat m=city.all[h.inst].mesh->skin[h.tri].mat;const bool stone=m==CITY||m==CONCRETE;assert(p.roof?stone:(stone||m==SEABED)&&p.at.y<Rapture::ground({p.at.x,p.at.z})+10);roofs+=p.roof;
        for(const auto& q:all)assert(&p==&q||len(P{p.at.x-q.at.x,p.at.z-q.at.z})>20);}
    assert(roofs==Searchlights::ROOFS);
    // A beam gets somewhere, at every time; and it is the same one whenever it is asked for.
    Searchlights a={},b={};for(float t:{0.f,40.f,90.f,170.f}){a.shine(city,t);b.shine(city,t);assert(a.stops==b.stops);
        for(int k=0;k<a.count;k++){vector<float> far;for(int n=0;n<a.ACROSS*a.ACROSS;n++)if(len(P{(n%a.ACROSS+.5f)/a.ACROSS*2-1,(n/a.ACROSS+.5f)/a.ACROSS*2-1})<.5f)far.push_back(a.stops[size_t(k)*a.ACROSS*a.ACROSS+n]);
            std::nth_element(far.begin(),far.begin()+far.size()/2,far.end());assert(far[far.size()/2]>100);}}
    // What stands in it throws a shadow: a plate across the first beam, 80 up.
    a.shine(city,20);const auto l=a.lamp[0];float up;const V under=l.at+l.to*70,over=l.at+l.to*95;const float before=a.in(0,over,up);assert(before>0&&a.in(0,under,up)>before);
    Mesh m;Builder plate(m);plate.mat=IRON;const V mid=l.at+l.to*82;plate.box(mid.x-30,mid.x+30,mid.y-1,mid.y+1,mid.z-30,mid.z+30);m.build();Scene with=city;with.all.push_back(Instance::turned(m));b.shine(with,20);
    assert(b.in(0,under,up)==a.in(0,under,up)&&b.in(0,over,up)==0);
    const V eye=over+V{0,0,400},d={0,0,-1};const V clear=a.water(eye,d,900,1/1250.f,.5f),dark=b.water(eye,d,900,1/1250.f,.5f);assert(clear.y>.01f&&dark.y<.2f*clear.y);
    assert(a.water(eye,d,300,1/1250.f,.5f).y==0);                                                                   // a wall before it hides it
    printf("%zu searchlights on roofs and at the feet of towers; the water in one gives %.3f, in its shadow %.3f.\n",all.size(),clear.y,dark.y);
    // The light field: bright by the lit streets, dark out in the sea, and nowhere less than nothing.
    const Aura& light=aura("build/cache");float low=1e9f;RNG r{5};for(int n=0;n<20000;n++){const V p{r(-1700,1900),r(-200,800),r(-2000,1000)},w=norm(V{r(-1,1),r(-1,1),r(-1,1)}+V{1e-4f,0,0}),e=light(p,w);low=min(low,min({e.x,e.y,e.z}));assert(e.x+e.y+e.z<4);}
    assert(low>=0);const V dir={0,0,-1};const float street=light({170,40,-520},dir).y,away=light({-1500,500,800},dir).y;printf("Light in the water: %.3f in the middle of the city, %.4f far out.\n",street,away);assert(street>8*away);
}
