#pragma once
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#include <filesystem>
#include "bodies.h"
#include "cloth.h"
#include "fabric.h"
#include "luggage.h"
#include "plunge.h"
// The passengers of DF-0301, strapped into the seats of the cabin the film begins in, as in the trailer (the owner,
// 2026-12-30): the ten people of wardrobe.h ("Swap the plane passengers for these", 2026-12-31), in the clothes they came
// aboard in. director/passengers.py poses them. The water moves them a little, and their hair and skirts more.
// Each of them has eyes one can look through ("select every individual characters pov", 2026-12-31): `sight`.
namespace Crash {
struct Passengers {                                                     // who sits where, and how
    using Pose=Jack::Rig::Pose;
    static constexpr float HIPS=5.35f;                                 // of the pelvis over the floor: the same in passengers.py
    struct Man {int row,side,seat,look;Pose pose[2];bool her()const{return look>=5;}float scale()const{return her()?Wardrobe::HER_SCALE:1;}};
    vector<Man> all;
    Passengers(){
        std::ifstream f("shots/passengers.bin",std::ios::binary);char id[4];uint32_t n=0;
        if(!f.read(id,4)||memcmp(id,"SSP2",4)||!f.read((char*)&n,4)||n>60)throw std::runtime_error("Missing shots/passengers.bin: run python3 -m director.passengers");
        for(uint32_t i=0;i<n;i++){Man m;int32_t at[4];f.read((char*)at,16);m.row=at[0];m.side=at[1];m.seat=at[2];m.look=at[3];if(m.look<0||m.look>=Wardrobe::Closet::LOOKS)throw std::runtime_error("shots/passengers.bin asks for somebody who is not there");
            for(auto& p:m.pose)for(auto& j:p){Jack::Rig::Key k;f.read((char*)&k,sizeof k);j={Jack::Rig::quat(k).unit(),Jack::Rig::trans(k)};}
            all.push_back(m);}
        if(!f)throw std::runtime_error("shots/passengers.bin is cut short");
    }
    static float sway(const Man& m,float t){return .5f+.5f*sinf(.9f*t+2.1f*m.row+1.3f*m.side+m.seat);}
    static Pose sways(const Man& m,float t){
        const float w=sway(m,t);Pose p;
        for(size_t j=0;j<p.size();j++){const auto &a=m.pose[0][j],&b=m.pose[1][j];Quat q=b.q;if(a.q.inner(q)<0)q=q*-1;p[j]={(a.q*(1-w)+q*w).unit(),mix(a.t,b.t,w)};}
        return p;
    }
    // Where the bones are of somebody of that size, for whatever strikes them.
    static Pose bones(const Man& m,float t){Pose p=Wardrobe::own(m.her(),sways(m,t));for(auto& j:p)j.t=j.t*m.scale();return p;}
    // The pelvis on the cushion: their left, up and ahead. `b` is the cabin.
    static Builder sits(const Builder& b,const Man& m){
        const Builder w=Hull::stands(b,Hull::row(m.row,m.side));Builder o=w;o.O=w.to({-.15f,HIPS,4.75f*m.seat});o.X=w.Z*-1;o.Y=w.Y;o.Z=w.X;return o;
    }

    // ---- what they see ---------------------------------------------------
    // Jack, as long as he is there; then Rapture, and the bathysphere in it as soon as that is before them.
    static inline std::function<V(float)> craft;                       // where that is, in the city's own frame: the director knows
    static V watch(float t){
        const V city=within(V{-60,300,-100}-Dive::CITY);V to=mix(eyes(min(t,7.f)).eye,city,ss(6.5f,13,t));
        if(t>30&&craft){const V c=within(craft(t)-Dive::CITY),here=section(t).at;to=mix(to,c,.8f*ss(.45f,.75f,dot(norm(c-here),norm(city-here)))*ss(145,130,t));}
        return to;
    }
    // The way there from an eye: out through the open end, for there is no other. What is behind them they do not see.
    static V way(V eye,V ahead,float t){
        const Section s=section(t);const V o=s.in(eye),d=s.in(watch(t))-o;V out{1,0,0};
        if(d.x>1){const float u=-o.x/d.x;V q=o+d*u;const float r=sqrtf(sq(q.y)+sq(q.z));if(u<1&&r>10){q.y*=10/r;q.z*=10/r;}out=norm(u<1?q-o:d);}
        const V to=s.x*out.x+s.y*out.y+s.z*out.z;return norm(mix(to,s.x,ss(1.1f,1.7f,acosf(clamp(dot(to,ahead),-1,1)))));
    }
    static V dir(const Builder& b,V d){return b.X*d.x+b.Y*d.y+b.Z*d.z;}
    // Their heads hang at first. As the cabin levels out they come up, turn to what there is to see and keep level, as far as
    // a neck goes: half of it in the neck and half where the skull sits on it, as with Jack (Rig::turn).
    static Pose at(const Man& m,float t){
        using Rig=Jack::Rig;Pose p=sways(m,t);if(t<=LEVELS)return p;
        const auto in=[&,o=stool(m,t)](V d){return V{dot(d,o.X),dot(d,o.Y),dot(d,o.Z)};};const int top=Jack::rig().head;const auto chest=p[13],was=p[top],low=p[14];
        const Builder o=stool(m,t);const V z=in(way(o.to(was.q.rotate(Rig::BROW)+was.t),dir(o,was.q.rotate({0,0,1})),t)),x=norm(cross(in({0,1,0}),z));
        const auto part=[](Quat a,Quat b,float u){if(a.inner(b)<0)b=b*-1;return (a*(1-u)+b*u).unit();};
        Quat to=Bodies::facing(x,cross(z,x));const float bent=2*acosf(clamp(fabsf(to.inner(chest.q)),0,1));if(bent>.95f)to=part(chest.q,to,.95f/bent);
        const Quat full=part(was.q,to,ss(LEVELS,20,t)),half=part(low.q,full,.5f);const V neck=low.q.rotate(Rig::NECK)+low.t,skull=half.rotate(Rig::SKULL-Rig::NECK)+neck;
        p[top-1]={half,neck-half.rotate(Rig::NECK)};p[top]={full,skull-full.rotate(Rig::SKULL)};return p;
    }
    static Builder stool(const Man& m,float t){static Mesh none;const Section s=section(t);Builder c(none);c.O=s.at;c.X=s.x;c.Y=s.y;c.Z=s.z;return sits(c,m);}
    // The bone of the head, and how far an eye turns in it.
    static constexpr float TURNS=.61f;
    struct Head {V at,right,up,ahead;};
    static Head head(const Man& m,float t){
        const Pose p=Wardrobe::own(m.her(),at(m,t));const auto& h=p[Jack::rig().head];const Builder o=stool(m,t);const float s=m.scale();
        return {o.to((h.q.rotate({0,Wardrobe::EYE_AT.y-(m.her()?Wardrobe::NECK:0),Wardrobe::EYE_AT.z+.12f})+h.t)*s),dir(o,h.q.rotate({-1,0,0})),dir(o,h.q.rotate({0,1,0})),dir(o,h.q.rotate({0,0,1}))};
    }
    static V looks(const Head& h,float t){
        const V to=way(h.at,h.ahead,t);const float off=acosf(clamp(dot(to,h.ahead),-1,1));if(off<1e-4f)return h.ahead;
        const V side=norm(to-h.ahead*dot(to,h.ahead)+h.up*1e-5f);const float turn=TURNS*tanhf(off/TURNS);return h.ahead*cosf(turn)+side*sinf(turn);
    }
    // The lens of one of them: on the bone of the head, as Jack's is, and it looks where the eyes do.
    static Sight sight(const Man& m,float t){const Head h=head(m,t);return Sight(h.at,looks(h,t),h.up);}
    const Man& called(int look)const{for(const Man& m:all)if(m.look==look)return m;throw std::runtime_error("nobody like that is aboard");}
    static const std::string& name(const Man& m){return Wardrobe::closet().looks[m.look].name;}
    int named(const std::string& who)const{for(const Man& m:all)if(name(m)==who)return m.look;throw std::runtime_error("nobody called "+who+" is aboard");}
};
inline const Passengers& passengers(){static const Passengers p;return p;}

// How they look. Their clothes have come to rest in the seat and in the water; that is worked out once and kept, for both
// ends of the sway. They are drawn with half the threads and half the locks they have: nobody comes nearer than a metre.
struct Aboard {
    using Pose=Jack::Rig::Pose;using Look=Wardrobe::Look;using Piece=Wardrobe::Piece;
    struct One {const Passengers::Man* m;Look look;vector<vector<uint32_t>> kept;vector<vector<V>> hangs[2];vector<V> belt;};     // `hangs`: how far each point is from its bones, by piece and side
    vector<One> all;
    // Every second thread of a sheet, and the last.
    static vector<uint32_t> thin(Piece& c){
        vector<uint32_t> kept;const int wide=c.across,tall=wide?int(c.p.size())/wide:0;
        if(tall<9||wide<9){kept.resize(c.p.size());for(size_t i=0;i<kept.size();i++)kept[i]=uint32_t(i);return kept;}
        const auto half=[](int n){vector<int> o;for(int i=0;i<n-1;i+=2)o.push_back(i);if(n%2==0&&o.size()>2)o.pop_back();o.push_back(n-1);return o;};
        const auto rows=half(tall),columns=half(wide);for(int i:rows)for(int j:columns)kept.push_back(uint32_t(i*wide+j));
        const bool flip=c.face[0][0]!=0;const size_t B=c.bones.size();Piece o=c;o.p.clear();o.uv.clear();o.w.clear();o.loose.clear();o.face.clear();o.across=int(columns.size());if(c.round)o.round=o.across;
        for(uint32_t i:kept){o.p.push_back(c.p[i]);o.uv.push_back(c.uv[i]);o.w.insert(o.w.end(),c.w.begin()+i*B,c.w.begin()+(i+1)*B);}
        Wardrobe::Closet::mesh(o,int(rows.size()),o.across,flip);c=std::move(o);return kept;
    }
    static void thin(Look& l){                                          // the hair: every second lock, wider, in half the steps
        vector<V> hair;vector<float> wide;const int S=l.steps,half=S>8?(S+1)/2:S;
        for(int i=0;i<l.locks;i+=2){for(int k=0;k<half;k++)hair.push_back(l.hair[size_t(i)*S+(half==S?k:min(S-1,k==half-1?S-1:2*k))]);wide.push_back(1.7f*l.wide[i]);}
        l.locks=int(wide.size());l.steps=half;l.hair=std::move(hair);l.wide=std::move(wide);
    }
    // The hands of the film's own rig, made slimmer. Those of the wardrobe are finer, but they are lent under a licence that the film cannot take on: MODEL-02 in the register.
    static Piece hand(bool her,bool glove){
        const auto& r=Jack::rig();Piece c;c.skin=c.twin=true;c.stuff=1;std::map<int,uint32_t> named;std::map<int,int> bone;const V wrist{3.81f,-.53f,.35f},along=norm(wrist-V{3.34f,1.47f,-1.30f});
        vector<std::array<float,Jack::Rig::joints>> w;
        for(unsigned f=0;f<r.triangles;f++){
            if(!(r.flags[f]&Jack::Rig::SKINNED)||r.flags[f]&Jack::Rig::HEAD||!(r.flags[f]&Jack::Rig::LEFT))continue;
            std::array<uint32_t,3> t;
            for(int k=0;k<3;k++){
                const int v=r.faces[f][k];auto it=named.find(v);
                if(it==named.end()){
                    it=named.emplace(v,uint32_t(c.p.size())).first;const auto& o=r.vertices[v];const V p{o.p[0]*.001f,o.p[1]*.001f,o.p[2]*.001f},d=p-wrist;const V up=along*dot(d,along);
                    c.p.push_back(wrist+up+(d-up)*(her?.74f:.84f)-V{her?Wardrobe::NARROW:0,0,0});const P q=Jack::Rig::diffuse().vertex(v,Jack::Rig::FLESH);c.uv.push_back(glove?P{(q.x-Jack::Rig::FLESH)*72,q.y*18}:q);
                    w.emplace_back();w.back().fill(0);for(int a=0;a<5;a++){w.back()[o.joint[a]]+=o.w[a]/65535.f;if(o.w[a])bone.emplace(o.joint[a],0);}}
                t[k]=it->second;}
            c.face.push_back(t);}
        for(auto& [j,k]:bone){k=int(c.bones.size());c.bones.push_back(j);}
        c.w.resize(c.p.size()*c.bones.size());for(size_t i=0;i<w.size();i++)for(auto [j,k]:bone)c.w[i*c.bones.size()+k]=w[i][j];
        return c;
    }
    // The belt goes round what sits in it: by the body, and a little cloth.
    static constexpr float WIDE=.24f;
    static float high(float a){return .44f+.66f*cosf(a);}                  // in the crease of the lap, and down behind the hips
    static vector<float> girth(const Look& l,const Pose& pose){          // from the middle of the pelvis, at 25 places from right to left
        const auto body=Wardrobe::lay(l,Wardrobe::closet().body[l.her],Wardrobe::own(l,pose),false);vector<float> r(25,.6f),o(25);
        for(int k=0;k<25;k++){const float a=mix(-1.9f,1.9f,k/24.f);
            for(V p:body.p){if(p.y<high(a)-.05f||p.y>high(a)+.4f||sq(p.x)+sq(p.z)>sq(2.2f))continue;const float away=remainderf(atan2f(p.x,p.z+.10f)-a,TAU);if(fabsf(away)<.14f)r[k]=max(r[k],sqrtf(sq(p.x)+sq(p.z+.10f)));}}
        for(int k=0;k<25;k++){float s=0,n=0;for(int j=-3;j<=3;j++)if(k+j>=0&&k+j<25){const float w=4-abs(j);s+=w*r[k+j];n+=w;}o[k]=max(r[k],s/n)+.17f;}
        return o;
    }
    // What cloth lies against there (Hull::seats): the belt, the cushion, the back, the arms, the floor and the row before. From the pelvis, in dm.
    // `sat`: how far they have sat down. The seat comes from behind and below, so that they sit on their skirts.
    static void seat(V& p,int layer,const vector<float>& girth,float loose,float sat){
        // The belt presses inwards and, in the lap, down into the crease; it does not reach along the thighs.
        const float a=atan2f(p.x,p.z+.10f);
        if(fabsf(a)<1.9f){
            const float r=sqrtf(sq(p.x)+sq(p.z+.10f)),u=(a+1.9f)/3.8f*24,down=.8f*max(0.f,cosf(a)),n=1/sqrtf(1+down*down);const int k=min(23,int(u));
            const float R=mix(girth[k],girth[k+1],u-k)-.03f*min(4,5-layer),over=((r-R)+(p.y-high(a))*down)*n,off=((p.y-high(a))-(r-R)*down)*n,much=over-loose-1.6f*max(0.f,fabsf(off)-WIDE);
            if(much>0&&over<1.2f&&r>.3f){const float s=1-much*n/r;p.x*=s;p.z=(p.z+.10f)*s-.10f;p.y-=much*n*down;}}
        const V off{0,-4*(1-sat),-5*(1-sat)};p=p-off;
        if(fabsf(p.x)<2.25f&&p.z<2.45f){const float top=-1.0f-.4f*sq(ss(1.7f,2.45f,p.z));if(p.y<top){if(top-p.y>2.45f-p.z)p.z=2.45f;else p.y=top;}}
        if(p.y>-1.2f&&p.y<6&&fabsf(p.x)<2.1f)p.z=max(p.z,-1.27f-.24f*(p.y+1.25f));
        if(p.y>-1.3f&&p.y<.88f&&p.z<2.1f&&fabsf(p.x)>2.15f&&fabsf(p.x)<3.4f){                   // out from under the arm the nearest way
            const float in=fabsf(p.x)-2.15f,out=2.1f-p.z,up=.88f-p.y;if(in<=min(out,up))p.x=copysignf(2.15f,p.x);else if(out<up)p.z=2.1f;else p.y=.88f;}
        p=p+off;if(p.y>-1.3f&&p.y<4.6f)p.z=min(p.z,6.0f+6*(1-sat)-.24f*(p.y+1.25f));
        if(sat>=1)p.y=max(p.y,-Passengers::HIPS+.06f);
    }
    static const Wardrobe::Look& who(const Passengers::Man& m){return Wardrobe::closet().looks[m.look];}
    // A minute's work for all of them, once: they are dressed in the air, sit down, and the water takes them.
    static void settle(One& o){
        const Look& l=who(*o.m);const auto around=girth(l,o.m->pose[0]);const float s=l.scale();
        float loose=99;constexpr float NEAR=.3f;                         // the belt; and wide skirts keep to the legs
        Wardrobe::Cloth c(l,o.m->pose[0],{{0,-98,0},{},.5f,.1f,NEAR},nullptr,0,false,[&](V& p,int layer,float taken){p=p*s;seat(p,layer,around,loose,taken);p=p/s;});
        const auto mid=[&](float w){Pose p;for(size_t j=0;j<p.size();j++){const auto &a=o.m->pose[0][j],&b=o.m->pose[1][j];Quat q=b.q;if(a.q.inner(q)<0)q=q*-1;p[j]={(a.q*(1-w)+q*w).unit(),mix(a.t,b.t,w)};}return p;};
        c.into({{0,-98,0},{},.9f,1,NEAR});for(int k=0;k<16;k++){loose=.8f*(1-(k+1)/16.f);c.to(o.m->pose[0]);}
        c.into({{0,-6,0},{.4f,.8f,.6f},30,1,NEAR});
        for(int end=0;end<2;end++){
            for(int k=0;k<30;k++)c.to(mid(end?min(1.f,(k+1)/18.f):0));
            for(size_t i=0;i<l.pieces.size();i++)for(int side=0;side<2;side++){vector<V> all,few;if(!l.pieces[i].skin&&side<=int(l.pieces[i].twin))all=c.shift(int(i),side);if(!all.empty())for(uint32_t k:o.kept[i])few.push_back(all[k]);o.hangs[end].push_back(std::move(few));}}
    }
    static constexpr float FINE=2000;
    static uint32_t print(){                                            // of what they are made from, and by
        uint32_t h=2166136261u;for(const char* name:{"shots/passengers.bin","local-assets/wardrobe.bin","src/cloth.h","src/passengers.h","src/wardrobe.h"}){std::ifstream f(name,std::ios::binary);vector<uint32_t> part(1<<16);while(f.read((char*)part.data(),part.size()*4)||f.gcount()){for(size_t i=0;i<size_t(f.gcount())/4;i++)h=(h^part[i])*16777619u;if(!f)break;}}
        return h;}
    bool open(const std::string& path,uint32_t made){
        std::ifstream f(path,std::ios::binary);uint32_t was=0;if(!f.read((char*)&was,4)||was!=made)return false;
        for(One& o:all)for(auto& h:o.hangs){h.clear();for(size_t i=0;i<o.look.pieces.size();i++)for(int side=0;side<2;side++){uint32_t n=0;if(!f.read((char*)&n,4)||(n&&n!=o.kept[i].size()))return false;vector<int16_t> v(3*n);f.read((char*)v.data(),v.size()*2);vector<V> d(n);for(size_t k=0;k<n;k++)d[k]=V{float(v[3*k]),float(v[3*k+1]),float(v[3*k+2])}/FINE;h.push_back(std::move(d));}}
        return f&&f.peek()==EOF;}
    bool save(const std::string& path,uint32_t made)const{
        std::ofstream f(path,std::ios::binary);f.write((const char*)&made,4);
        for(const One& o:all)for(auto& h:o.hangs)for(auto& d:h){const uint32_t n=uint32_t(d.size());f.write((const char*)&n,4);for(V p:d)for(float x:{p.x,p.y,p.z}){const int16_t v=int16_t(lroundf(clamp(x*FINE,-32767,32767)));f.write((const char*)&v,2);}}
        return bool(f);}
    explicit Aboard(const std::string& cache){
        for(const auto& m:passengers().all){
            One o;o.m=&m;o.look=who(m);Look& l=o.look;l.plain=true;l.pieces[1]=hand(l.her,l.stuff[1].kind!=Wardrobe::HAND);for(Piece& c:l.pieces)o.kept.push_back(thin(c));thin(l);
            const auto r=girth(l,m.pose[0]);for(int k=0;k<25;k+=2){const float a=mix(-1.9f,1.9f,k/24.f);o.belt.push_back({r[k]*sinf(a),high(a),r[k]*cosf(a)-.10f});}
            all.push_back(std::move(o));}
        #pragma omp parallel for schedule(dynamic)
        for(int i=0;i<Wardrobe::Closet::LOOKS;i++)Wardrobe::faces().need(i);                       // before the pixels ask for them one by one
        const std::string path=cache+"/passengers.bin",part=path+"."+std::to_string(getpid());const uint32_t made=print();if(open(path,made))return;
        const int lock=::open((path+".lock").c_str(),O_CREAT|O_RDWR,0644);if(lock>=0)flock(lock,LOCK_EX);
        struct Done {int f;~Done(){if(f>=0)::close(f);}} done{lock};if(open(path,made))return;
        fprintf(stderr,"The clothes of the passengers, once: %s\n",path.c_str());
        #pragma omp parallel for schedule(dynamic)
        for(size_t i=0;i<all.size();i++){for(auto& h:all[i].hangs)h.clear();settle(all[i]);}
        std::error_code failed;if(save(part,made)){std::filesystem::rename(part,path,failed);open(path,made);}     // so that it is the same to the last bit, worked out or read
    }
    // One of them. `self`: these are the eyes that see it, and there is all but the head.
    // `cabin` may stand anywhere: what they see is worked out where it really is.
    void draw(const One& o,const Builder& cabin,float t,bool self)const{
        const Section is=section(t);const auto here=[&](V d){return Passengers::dir(cabin,{dot(d,is.x),dot(d,is.y),dot(d,is.z)});};
        Builder b=Passengers::sits(cabin,*o.m);const float w=Passengers::sway(*o.m,t);const Wardrobe::Sea sea{{dot(b.X,{0,1,0}),dot(b.Y,{0,1,0}),dot(b.Z,{0,1,0})},t+7*o.m->look};
        const auto hangs=[&](int piece,int side){const auto &p=o.hangs[0][2*piece+side],&q=o.hangs[1][2*piece+side];vector<V> d(p.size());for(size_t i=0;i<d.size();i++)d[i]=mix(p[i],q[i],w);return d;};
        // Their eyes are open and look where their lens does. There is nothing else in their faces.
        const auto head=Passengers::head(*o.m,t);const V to=Passengers::looks(head,t);
        Wardrobe::Glance eyes;eyes.look=Wardrobe::toward({-dot(to,head.right),dot(to,head.up),dot(to,head.ahead)});eyes.shut=.25f;eyes.face={0,0,0,1,0,.1f,0};
        Wardrobe::Hidden gone;gone.bald=self;const size_t from=b.m.face.size();
        Wardrobe::draw(b,o.look,Passengers::at(*o.m,t),1,hangs,eyes,gone,{},&sea);
        if(self){                                                    // what is over the chin and near it goes
            const V up=here(head.up),chin=cabin.O+here(head.at-is.at)-up*(1.02f*o.look.scale());size_t n=from;
            for(size_t i=from;i<b.m.face.size();i++){
                const auto f=b.m.face[i];const V p=f.a+(f.e+f.f)/3.f-chin;if(dot(p,up)>0&&dot(p,p)<sq(4))continue;
                b.m.face[n]=f;b.m.skin[n++]=b.m.skin[i];}
            b.m.face.resize(n);b.m.skin.resize(n);}
        b.mat=STONE;b.id=STRAP;Luggage::strip(b,o.belt,WIDE,{0,1,-.7f});
        const V front=o.belt[o.belt.size()/2];b.mat=IRON;b.id=STEEL;b.box(-.3f,.3f,front.y-.23f,front.y+.23f,front.z,front.z+.10f,.03f);
    }
    // All of them, each on a thread of its own. `own`: through whose eyes this is, if it is one of them.
    void draw(const Builder& cabin,float t,int own=-1)const{
        vector<Mesh> each(all.size());
        #pragma omp parallel for schedule(dynamic)
        for(size_t i=0;i<all.size();i++){Builder b(each[i]);b.O=cabin.O;b.X=cabin.X;b.Y=cabin.Y;b.Z=cabin.Z;draw(all[i],b,t,all[i].m->look==own);}
        for(const Mesh& m:each){cabin.m.face.insert(cabin.m.face.end(),m.face.begin(),m.face.end());cabin.m.skin.insert(cabin.m.skin.end(),m.skin.begin(),m.skin.end());}
    }
};
inline const Aboard& aboard(const std::string& cache){static const Aboard a(cache);return a;}
}
