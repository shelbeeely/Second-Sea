#include "cloth.h"
#include "collection.h"
#include <cstring>
#include <memory>
// The fitting room: the people of wardrobe.h before a roll of grey paper, in the light of a portrait studio.
//   build/fitting OUT.ppm WIDTH HEIGHT NAMES|all [kit=ITEM+ITEM] [view=front|back|side|head[:TURN,LIFT,SPAN]|hand|lefthand|LIFT,TURN,HIGH,SPAN[,ASIDE]] [pose=own|rest|twirl|CLIP:SECONDS] [rays=48] [fine=.022] [gap=7.4]
//                 [light=LEVEL|SECOND:LEVEL,...]            the lamps turned down or up, and the pupils go with them
//                 [film=SECONDS [first=FRAME] [every=N]]    pictures from there on, 24 a second, as OUT0000.ppm and so on
// Several names, with commas between them, stand in a row. CLIP is a motion of the film's rig: recovery, surface, travel, stand or board.
using namespace Wardrobe;
struct Lamp {V at,x,y,n,ink;float area;};
struct Studio {
    const Collection* kit=nullptr;
    Mesh m;float floor=0;vector<Lamp> lamps;
    // A soft box to the left of the lens, and a strip behind them on the right. `wide`: how much farther off, and larger, for a row of people.
    explicit Studio(float wide=1){
        const V aim{0,10,0};
        const auto lamp=[&](V from,float x,float y,V ink){
            Lamp a;a.at=aim+from*wide;a.n=norm(from)*-1.f;a.x=norm(cross({0,1,0},a.n))*(x*wide);a.y=cross(a.n,norm(a.x))*(y*wide);a.area=4*x*y*wide*wide;a.ink=ink*(3.14159f*dot(from,from)*wide*wide/a.area);lamps.push_back(a);};   // `ink` is what a wall that faces it at `aim` gives
        lamp({-22,16,43},9.5f,9.5f,V{1.18f,1.11f,1.03f});lamp({30,20,-34},5,9,V{1.15f,1.22f,1.35f});}
    float level=1;                                                      // how far the lights are up, all of them
    void dim(float to){for(Lamp& a:lamps)a.ink=a.ink*(to/level);level=to;}
    V sky(V d)const{return (mix(V{.22f,.225f,.24f},V{.62f,.64f,.68f},ss(-.3f,.9f,d.y))+V{.35f,.36f,.38f}*ss(.55f,.95f,-d.x*.35f+d.y*.35f+d.z*.85f))*level;}
    // How much light comes to an eye, in cd/m2 of what it looks at. The lamps of a portrait at full make a white wall one of 60.
    float dazzle(V p,V ahead)const{
        Stuff white;white.n=ahead;white.ink={1,1,1};uint32_t r=77;float sum=0;constexpr int N=256;
        for(int i=0;i<N;i++){sum+=luma(light(p,ahead,ahead,white,false,r));const float a=rnd(++r);const V l=hemisphere(ahead,a,rnd(++r));sum+=luma(trace(p,l,.01f,0,r,1));}
        return 60*sum/N;}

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
    // Whether a lamp is to be seen from there; glass before it only colours it.
    bool glazed=false;
    bool open(V p,V l,float far,V& tint)const{
        if(!glazed){Hit h;h.t=far;return !m.cast<true>(p,l,h);}
        for(int i=0;i<4;i++){Hit h;h.t=far;if(!m.cast<false>(p,l,h))return true;const uint32_t id=m.skin[h.tri].id;if(!Wardrobe::worn(id)||look(int(id>>8&255)).stuff[id&255].kind!=GLASS)return false;
            tint=tint*look(int(id>>8&255)).stuff[id&255].b;p+=l*(h.t+.004f);far-=h.t+.004f;}
        return false;}
    // Light from the lamps on a place whose normal is `n`: `shiny`, off it, or else out of it.
    V light(V p,V v,V n,const Stuff& s,bool shiny,uint32_t& r)const{
        V o;if(shiny&&s.rough<.12f)return o;                            // in what is so smooth, the ray that is sent on finds the lamp itself
        for(const Lamp& a:lamps){
            const float u=2*rnd(++r)-1;const V q=a.at+a.x*u+a.y*(2*rnd(++r)-1)-p;const float far=sqrtf(dot(q,q));const V l=q/far;const float c=-dot(l,a.n);if(c<=0)continue;
            const float often=far*far/(c*a.area);V f=shiny?s.shine(l,v)*(1/(1+sq(s.chance(l,v)/often))):s.soft(l,v);if(max({f.x,f.y,f.z})<=0)continue;
            const V from=p+n*(dot(n,l)>0?.004f:-.004f)+l*.006f;V tint{1,1,1};if(!open(from,l,far,tint))continue;o+=f*a.ink*tint*(1/(3.14159f*often));}
        return o;
    }
    // Where light that went in at `p` comes out: a place near it on the same skin, and how much of each colour (King et al. 2013).
    V wander(V p,const Stuff& s,uint32_t id,V& q,V& n,uint32_t& r)const{
        const V d=s.reach();const float D[3]={d.x,d.y,d.z},most=12*max({d.x,d.y,d.z});V x,y;basis(s.flat,x,y);const V way[3]={s.flat,x,y};constexpr float OFTEN[3]={.5f,.25f,.25f};
        const float a=rnd(++r),near=rnd(++r)<.25f?1:3;const int axis=a<.5f?0:a<.75f?1:2,color=min(2,int(3*rnd(++r)));const float out=-logf(max(1e-6f,1-rnd(++r)))*D[color]*near,w=TAU*rnd(++r);
        if(out>=most)return {};
        const float half=sqrtf(most*most-out*out);const V &z=way[axis],from=p+way[(axis+1)%3]*(out*cosf(w))+way[(axis+2)%3]*(out*sinf(w))+z*half;
        // All the places on that line; where one skin lies on another, as a neck in a body, the outer one counts.
        struct Place {Hit h;V p;bool in;};Place all[8];int found=0;float t=0;
        for(int i=0;i<8;i++){
            Hit h;h.t=2*half-t;if(h.t<=0||!m.cast<false>(from-z*t,z*-1.f,h))break;t+=h.t;
            if(kin(m.skin[h.tri].id,id)){const auto& k=m.skin[h.tri];const bool in=dot(k.n[0]+k.n[1]+k.n[2],z)>0;
                if(found&&all[found-1].in==in){if(!in)all[found-1]={h,from-z*t,in};}else all[found++]={h,from-z*t,in};}
            t+=2e-4f;}
        if(!found)return {};
        const Place& one=all[min(found-1,int(found*rnd(++r)))];const Hit best=one.h;q=one.p;
        const auto& f=m.face[best.tri];const auto& k=m.skin[best.tri];const V flat=norm(cross(f.e,f.f));n=norm(k.n[0]*(1-best.u-best.v)+k.n[1]*best.u+k.n[2]*best.v);
        const V e=q-p;const float far=sqrtf(dot(e,e));float often=0;
        for(int i=0;i<3;i++){const float g=sqrtf(max(0.f,far*far-sq(dot(e,way[i]))));for(float c:D)often+=OFTEN[i]/3*fabsf(dot(flat,way[i]))*Stuff::spread(g,c);}
        const float g=found/max(often,1e-9f);return {min(8.f,Stuff::spread(far,d.x)*g),min(8.f,Stuff::spread(far,d.y)*g),min(8.f,Stuff::spread(far,d.z)*g)};
    }
    // What comes along a ray. `often`: how likely the shine that sent it was to send it here; 0 where the lamps have been counted.
    V trace(V o,V d,float cone,float way,uint32_t& r,int depth=0,float often=0)const{
        Hit h;V n;const float wall=backdrop(o,d,n);h.t=wall;Stuff s;uint32_t id=0;const bool hit=m.cast<false>(o,d,h);
        if(often>0)for(const Lamp& a:lamps){
            const float c=-dot(d,a.n);if(c<=0)continue;const float t=-dot(a.at-o,a.n)/c;if(t<=0||t>=h.t)continue;
            const V q=o+d*t-a.at;if(fabsf(dot(q,a.x))>dot(a.x,a.x)||fabsf(dot(q,a.y))>dot(a.y,a.y))continue;
            return a.ink*(1/(1+sq(t*t/(c*a.area*often))));}
        if(!hit&&wall>=1e29f)return sky(d);
        const V p=o+d*h.t,v=d*-1.f;way+=h.t;
        if(hit){id=m.skin[h.tri].id;s=(id>>24)==(Collection::tag>>24)?kit->sample(m.skin[h.tri],m.face[h.tri],h.u,h.v,d,cone*way*(depth?6:1)):made(m.skin[h.tri],m.face[h.tri],h.u,h.v,d,cone*way*(depth?6:1));}
        else{s.n=n;s.ink=paper(p);s.rough=.9f;s.mirror={.01f,.01f,.01f};}
        if(s.clear>0&&depth<3){                                         // glass: some of it comes back, the rest goes on, through a lens another way
            const V F=s.fresnel(dot(s.n,v)),l=d+s.n*(2*dot(s.n,v)),on=norm(d-s.lens*(.10f*s.power));const V back=s.shine(l,v).x>=0?F:V{};
            return light(p,v,s.n,s,true,r)+back*trace(p+s.n*.004f,l,cone,way,r,depth+2,1e9f)+s.ink*light(p,v,s.n,[&]{Stuff e=s;e.ink={1,1,1};return e;}(),false,r)*(1-s.clear)+s.bent*trace(p+d*.006f,on,cone,way,r,depth+(depth>0));}
        // The first time both: what shines off it and what comes out of it. After that one of the two, as often as it matters.
        const V F=s.fresnel(dot(s.n,v));const float share=s.hair?0:clamp(luma(F)/(luma(F)+luma(s.ink)+.02f),.06f,.94f);const bool both=!depth,shiny=!s.hair&&(both||rnd(++r)<share);V sum;
        if(shiny){
            V o_=light(p,v,s.n,s,true,r);
            if(depth<2){const float a=rnd(++r),b=rnd(++r);const V l=s.pick(v,a,b,rnd(++r));const float c=s.chance(l,v);
                if(dot(l,s.n)>0&&c>0)o_+=s.shine(l,v)*(1/(3.14159f*c))*trace(p+s.n*.004f+l*.006f,l,cone,way,r,depth+1,s.rough<.12f?1e9f:c);}
            sum+=o_*(both?1:1/share);}
        if(both||!shiny){
            V q=p,at=s.under(),w{1,1,1};if(both&&s.free.x>0&&dot(s.flat,s.flat)>0){w=wander(p,s,id,q,at,r);s.flat=at;}
            if(luma(w)>0){V o_=light(q,v,at,s,false,r);
                if(depth<2){const float a=rnd(++r);const V l=hemisphere(at,a,rnd(++r));o_+=s.ink*trace(q+at*.004f+l*.006f,l,cone,way,r,depth+1)*(s.hair?.8f:1.f);}
                sum+=w*o_*(both?1:1/(1-share));}}
        return sum;
    }
};
static V film(V c){                                                    // the shoulder of a film, by channel, a little of it by brightness
    const auto f=[](float x){x=max(0.f,x*.92f);return (x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f);};
    return {f(c.x),f(c.y),f(c.z)};
}
int main(int argc,char** argv){
    if(argc==2&&std::string(argv[1])=="--outfits"){
        for(const auto& group:Collection::outfits()){
            printf("%s",group.first.c_str());
            for(const auto& name:group.second)printf("  %s",name.c_str());
            puts("");
        }
        return 0;
    }
    if(argc<5){fprintf(stderr,"fitting OUT.ppm WIDTH HEIGHT NAMES|all [wear=] [kit=ITEM+ITEM] [view=] [pose=] [rays=] [gap=] [film=]\n");return 2;}
    const int W=atoi(argv[2]),H=atoi(argv[3]);std::string names=argv[4],view="front",pose="own";int rays=48,strands=0,every=1,first=0;float gap=7.4f,film_=0,fine=.022f;vector<P> lights;bool cloth=true;std::string wears,selection;
    for(int i=5;i<argc;i++){const std::string a=argv[i];const auto e=a.find('=');const std::string k=a.substr(0,e),v=a.substr(e+1);
        if(k=="view")view=v;else if(k=="pose")pose=v;else if(k=="rays")rays=atoi(v.c_str());else if(k=="gap")gap=atof(v.c_str());else if(k=="fine")fine=atof(v.c_str());else if(k=="strands")strands=atoi(v.c_str());else if(k=="film")film_=atof(v.c_str());
        else if(k=="every")every=atoi(v.c_str());else if(k=="first")first=atoi(v.c_str());else if(k=="light"){for(size_t i=0;i<v.size();){size_t j=v.find(',',i);if(j==std::string::npos)j=v.size();P p{0,1};if(sscanf(v.substr(i,j-i).c_str(),"%f:%f",&p.x,&p.y)!=2)p={0,float(atof(v.substr(i,j-i).c_str()))};lights.push_back(p);i=j+1;}}
        else if(k=="cloth")cloth=v!="0";else if(k=="wear")wears=v;else if(k=="kit")selection=v;else{fprintf(stderr,"What is %s?\n",argv[i]);return 2;}}
    const Collection kit(selection);
    vector<const Look*> who;
    if(names=="all")for(int i=0;i<Closet::LOOKS;i++)who.push_back(&closet().looks[i]);
    else for(size_t i=0;i<=names.size();){size_t j=names.find(',',i);if(j==std::string::npos)j=names.size();const std::string n=names.substr(i,j-i);const Look* t=things().find(n);who.push_back(t?t:&closet().find(n));i=j+1;}
    // What they put on: wear=rabbit_black,cap_grey+glasses is a mask for the first and two things for the second.
    vector<vector<const Look*>> on(who.size());
    for(size_t w=0,i=0;w<who.size()&&i<wears.size();w++){size_t j=wears.find(',',i);if(j==std::string::npos)j=wears.size();
        for(size_t a=i;a<j;){size_t e=min(j,wears.find('+',a));const std::string n=wears.substr(a,e-a);const Look* t=things().find(n,who[w]->her);if(!t){fprintf(stderr,"There is no %s\n",n.c_str());return 2;}on[w].push_back(t);a=e+1;}
        i=j+1;}
    for(auto l:who)if(!l->thing)kit.validate(*l);
    float turn=.0f,lift=.04f,high=8.6f,span=20.5f,aside=0;              // the lens: round him, over the level, what height it looks at, how much it sees, and how far to the right
    if(view=="back")turn=3.14159f;else if(view=="side")turn=1.5f;else if(view.rfind("head",0)==0){high=0;span=5.2f;turn=.0f;sscanf(view.c_str(),"head:%f,%f,%f",&turn,&lift,&span);view="head";}
    else if(view=="hand"||view=="lefthand"){high=0;span=3.6f;}
    else if(view!="front"&&sscanf(view.c_str(),"%f,%f,%f,%f,%f",&lift,&turn,&high,&span,&aside)<4)return 2;
    if(!strands)strands=span<5?16:span<8?10:span<14?6:4;
    // How they stand at a time: as in their picture, breathing; turning on the spot and stopping; or in a motion of the film.
    const auto colon=pose.find(':');const std::string clip=pose.substr(0,colon);const float at0=colon==std::string::npos?0:atof(pose.c_str()+colon+1);
    static const std::map<std::string,Jack::Motion> CLIP{{"recovery",Jack::Motion::Recovery},{"surface",Jack::Motion::Surface},{"travel",Jack::Motion::Travel},{"stand",Jack::Motion::Stand},{"board",Jack::Motion::Board}};
    if(!CLIP.count(clip)&&clip!="own"&&clip!="rest"&&clip!="twirl")return 2;
    const auto stand=[&](const Look& l,float t){
        Pose p;
        if(clip=="rest"){for(auto& j:p)j={Quat{1,{}},{}};return p;}
        if(const auto c=CLIP.find(clip);c!=CLIP.end()){p=Jack::rig().transforms(c->second,max(0.f,t));const V away=p[0].t;for(auto& j:p)j.t=j.t-away;return p;}   // he stays before the lens, wherever the clip takes him
        const float s=.5f-.5f*cosf(TAU*t/4);for(int j=0;j<Closet::JOINTS;j++){Quat q=l.stance[1][j].q;if(q.inner(l.stance[0][j].q)<0)q=q*-1.f;p[j]={(l.stance[0][j].q*(1-s)+q*s).unit(),mix(l.stance[0][j].t,l.stance[1][j].t,s)};}
        if(clip=="twirl"){const float k=clamp(t/4),a=TAU*4*k*k*(3-2*k);const Quat y{cosf(a/2),{0,sinf(a/2),0}};for(auto& j:p)j={(y*j.q).unit(),y.rotate(j.t)};}
        return p;};
    const float lead=CLIP.count(clip)?min(1.5f,at0):0;
    const auto lit=[&](float t){float x=lights.empty()?1:lights[0].y;for(const P& p:lights)if(t>=p.x)x=mix(x,p.y,ss(0,.08f,t-p.x));return max(x,.002f);};
    vector<Pupil> eye(who.size());vector<float> lamps_(who.size(),0.f);vector<std::unique_ptr<Cloth>> worn(who.size());
    if(cloth)for(size_t i=0;i<who.size();i++)if(!who[i]->thing){
        const Look& l=*who[i];const auto* garment=kit.garment();
        worn[i]=std::make_unique<Cloth>(l,stand(l,at0-lead),Air{},garment,
            garment?kit.fabric().kind:COTTON,garment&&kit.fabric().skirt);
        worn[i]->floor=CLIP.count(clip)?-1e9f:-9.33f;
        for(int k=1;k<=int(lead*24+.5f);k++)worn[i]->to(stand(l,at0-lead+k/24.f));}
    #pragma omp parallel for schedule(dynamic)
    for(size_t i=0;i<who.size();i++)if(!who[i]->thing)faces().need(who[i]->face);
    for(int frame=0;frame<=int(film_*24+.5f);frame++){
    if(frame&&cloth)for(size_t i=0;i<who.size();i++)if(worn[i])worn[i]->to(stand(*who[i],at0+frame/24.f));
    const bool shown=frame>=first&&(frame-first)%every==0;if(!shown&&film_<=0)continue;
    const float now=frame/24.f;
    if(!shown&&frame){for(size_t i=0;i<who.size();i++)eye[i].to(lamps_[i]*lit(now),1/24.f);continue;}   // nobody sees this one: only their pupils go on
    Studio s(max(1.f,(who.size()-1)*gap/26));s.kit=&kit;s.dim(lit(now));int at=0;float high_=high,aside_=aside;vector<std::pair<V,V>> sees;
    for(const Look* l:who){
        if(l->thing){                                                   // a thing by itself: a hat where a head would be, the rest on the floor
            Pose p;for(auto& j:p)j={Quat{1,{}},{}};Builder b(s.m);b.X={cosf(turn),0,-sinf(turn)};b.Z={sinf(turn),0,cosf(turn)};float low=0;
            if(!l->thing->worn){low=1e9f;for(const auto& c:l->thing->parts[0])for(V q:c.p)low=min(low,q.y);}
            b.O={(at-.5f*(who.size()-1))*gap,l->thing->worn?l->tall():s.floor-low+.01f,0};wear(b,*l,p,strands);sees.push_back({{0,1e3f,0},{0,0,1}});at++;continue;}
        const Pose p=kit.grasp(stand(*l,at0+frame/24.f));
        Builder b(s.m);const float a=turn+(who.size()>1&&view=="front"?.10f*((at*7)%5-2):0);b.X={cosf(a),0,-sinf(a)};b.Z={sinf(a),0,cosf(a)};
        b.O={(at-.5f*(who.size()-1))*gap,l->tall(),0};const auto& skull=p[Jack::rig().head];const V eye_=V{0,high,0}+V{0,sinf(lift),cosf(lift)}*(span*3.4f);        // they look at the lens, or as near to it as their eyes go
        const V face=skull.q.rotate({0,7.3f,.5f})+skull.t,here=b.O+(b.X*face.x+V{0,face.y,0}+b.Z*face.z)*l->scale(),w=norm(eye_-here);const V his=skull.q.conj().rotate({dot(w,b.X),w.y,dot(w,b.Z)});
        const V straight=skull.q.rotate({0,0,1});sees.push_back({here+w*.1f,norm(b.X*straight.x+V{0,straight.y,0}+b.Z*straight.z)});
        const Moved moved=cloth&&kit.outfit.empty()?Moved([&](int k,int side){return worn[at]->shift(k,side);}):Moved{};
        draw(b,*l,p,kit.wig?0:strands,moved,glance(l->face,at0+now,toward(his),1/far(eye_,here),eye[at].glare),hidden(on[at]),kit.outfit);
        kit.put(b,*l,p,cloth?worn[at]->fittedShift():vector<V>{});
        for(const Look* t:on[at])wear(b,*t,p,strands,l,moved);
        if(view=="head"){const auto& h=p[Jack::rig().head];const V q=(h.q.rotate({0,7.15f,0})+h.t)*l->scale();high_+=(l->tall()+q.y)/who.size();aside_+=(b.O.x+b.X.x*q.x+b.Z.x*q.z)/who.size();}
        if(high==0&&view!="head"){const auto h=own(*l,p)[view=="hand"?46:20];const V q=(h.q.rotate({(view=="hand"?-1:1)*(l->her?3.45f:3.8f),-1.25f,.70f})+h.t)*l->scale(),w=b.O+b.X*q.x+V{0,q.y,0}+b.Z*q.z;high_+=w.y/who.size();aside_+=w.x/who.size();}
        at++;
    }
    s.m.build();for(const auto& k:s.m.skin)if(Wardrobe::worn(k.id)&&look(int(k.id>>8&255)).stuff[k.id&255].kind==GLASS){s.glazed=true;break;}
    // What light there is at their eyes makes their pupils.
    for(size_t i=0;i<who.size();i++){lamps_[i]=s.dazzle(sees[i].first,sees[i].second)/s.level;eye[i].to(lamps_[i]*s.level,1/24.f);if(!who[i]->thing)pupils(s.m,*who[i],eye[i].half*(1+.03f*sinf(1.9f*now+i)*sinf(3.1f*now+2*i)));}
    if(!shown)continue;
    const float stop=powf(max(s.level,.02f),-.45f);                      // the lens opens with the pupils, but not as far as the dark goes
    const float D=span*3.4f;const V aim{aside_,high_,0},ahead=norm(V{0,-sinf(lift),-cosf(lift)}),right{1,0,0},up=cross(right,ahead),eye=aim-ahead*D;const float cone=span/H/D;
    vector<uint8_t> out(size_t(W)*H*3);
    #pragma omp parallel for schedule(dynamic,2)
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        V c;uint32_t r=hash32(uint32_t(y)*W+x+frame*7919);const float shift=rnd(r+7),shift2=rnd(r+9);
        // Where it is still grainy, as on skin, whose light takes many ways, up to six times as many.
        int n=0;float one=0,two=0;const auto done=[&]{const float mean=one/n;return sqrtf(max(0.f,two/n-mean*mean)/n)<fine*(mean+.03f);};
        for(;n<rays*6&&(n<rays||n%8||!done());n++){
            const float u=fmodf(n*.7548777f+shift,1),v=fmodf(n*.5698403f+shift2,1);const float px=(x+u-.5f*W)/H*span,py=(.5f*H-y-v)/H*span;
            V q=s.trace(eye,norm(ahead*D+right*px+up*py),cone,0,r);const float b=luma(q);if(b>5)q=q*(5/b);c+=q;const float e=min(b,5.f);one+=e;two+=e*e;}
        c=film(c*(stop/n));const float g[3]={c.x,c.y,c.z};for(int k=0;k<3;k++)out[(size_t(y)*W+x)*3+k]=uint8_t(clamp(255*sqrtf(clamp(g[k]))+rnd(r+=3)-.5f+.5f,0,255));
    }
    std::string name=argv[1];if(film_>0){char n[16];snprintf(n,sizeof n,"%04d.ppm",frame);name+=n;}
    FILE* f=fopen(name.c_str(),"wb");if(!f)return 1;fprintf(f,"P6 %d %d 255\n",W,H);const bool ok=fwrite(out.data(),1,out.size(),f)==out.size();fclose(f);if(!ok)return 1;
    }
    return 0;
}
