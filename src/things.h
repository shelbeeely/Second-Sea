#pragma once
// Masks, hats, wigs, glasses and what lies about, after the owner's archive of splicer accessories and made anew by
// director/accessories.py. Anybody of the wardrobe can put any of them on, in clean clothes or torn ones: `wear`.
namespace Wardrobe {
struct Thing {
    struct Part {int stuff=0;vector<V> p,n;vector<P> uv;vector<uint8_t> paint;vector<uint16_t> unit;vector<std::array<uint32_t,3>> face;};   // `paint`: how much of its second colour, 0 to 5
    struct Unit {V at,out;vector<std::pair<int,float>> bones;};          // what goes over clothes comes in units: a place on the body, the way out there, and what it hangs on
    std::string name;int worn=0;bool bald=false,neat=false;vector<std::pair<V,V>> press;vector<Part> parts[2];vector<Unit> units[2];};       // `worn`: 0 not at all, 1 on the head, 2 on the body
struct Things {
    static constexpr int FROM=64,JOINTS=Jack::Rig::joints;              // their numbers come after those of people
    std::deque<Look> looks;std::deque<Thing> all;
    Things(const char* path="local-assets/things.bin"){
        Unpack in(path,"SST2","Missing or invalid things: run python3 assets/unpack.py --wardrobe");
        for(int n=in.whole(1,64);n--;){
            all.emplace_back();Thing& t=all.back();
            for(int i=0;i<16;i++)if(const char c=char(in.word()))t.name+=c;
            t.worn=in.whole(0,2);const int hides=in.whole(0,3);t.bald=hides&1;t.neat=hides&2;
            const auto place=[&]{V v;v.x=in.real();v.y=in.real();v.z=in.real();return v;};
            for(int k=in.whole(0,8);k--;){const V at=place(),way=place();t.press.push_back({at,way});}
            const int stuffs=in.whole(1,64),colours=in.whole(1,8),first=int(looks.size());
            for(int c=0;c<colours;c++){
                std::string colour;for(int i=0;i<12;i++)if(const char a=char(in.word()))colour+=a;
                Look l;l.name=colours>1?t.name+"_"+colour:t.name;l.thing=&t;l.stuff.resize(stuffs);
                for(Material& m:l.stuff){m.kind=in.whole(0,KINDS-1);m.a=place();m.b=place();m.scale=in.real();}
                for(int her=0;her<2;her++){l.her=her;looks.push_back(l);}}
            {Look wig;wig.tress=in.whole(0,stuffs-1);locks(in,wig);for(size_t i=first;i<looks.size();i++){Look& l=looks[i];l.tress=wig.tress;l.locks=wig.locks;l.steps=wig.steps;l.hair=wig.hair;l.wide=wig.wide;}}
            const int fits=in.whole(1,2);
            for(int fit=0;fit<fits;fit++){
                for(int k=in.whole(0,400);k--;){
                    Thing::Unit u;u.at=place();u.out=place();u.bones.resize(in.whole(1,JOINTS));for(auto& b:u.bones)b.first=in.whole(0,JOINTS-1);for(auto& b:u.bones)b.second=float(in.word())/SHARE;
                    t.units[fit].push_back(std::move(u));}
                for(int k=in.whole(1,64);k--;){
                    Thing::Part p;p.stuff=in.whole(0,stuffs-1);const int points=in.word(),low=in.word(),faces=low|in.word()<<16;if(points<3||faces<1||faces>400000)in.stop();
                    const auto v=in.line(points,3),q=in.line(points,2),f=in.line(faces,3),c=in.line(points,1);
                    p.p.resize(points);p.uv.resize(points);p.paint.resize(points);p.face.resize(faces);
                    for(int i=0;i<points;i++){p.p[i]=V{float(v[3*i]),float(v[3*i+1]),float(v[3*i+2])}/FINE;p.uv[i]=P{float(q[2*i]),float(q[2*i+1])}*(1/1000.f);p.paint[i]=uint8_t(clamp(c[i]/255.f)*5+.5f);}
                    for(int i=0;i<faces;i++)for(int a=0;a<3;a++)if(int(p.face[i][a]=uint16_t(f[3*i+a]))>=points)in.stop();
                    if(!t.units[fit].empty())for(int u:in.line(points,1)){if(u<0||u>=int(t.units[fit].size()))in.stop();p.unit.push_back(uint16_t(u));}
                    smooth(p);t.parts[fit].push_back(std::move(p));}}
        }
        if(!in.done()||looks.size()>191)in.stop();
    }
    // Normals. Where a surface meets itself, as a hat at its back, it goes on without a seam; an edge stays one.
    static void smooth(Thing::Part& c){
        c.n.assign(c.p.size(),{});for(auto [i,j,k]:c.face){const V e=cross(c.p[j]-c.p[i],c.p[k]-c.p[i]);for(auto a:{i,j,k})c.n[a]+=e;}
        std::unordered_map<uint64_t,vector<uint32_t>> at;const auto key=[](V p){const auto w=[](float x){return uint64_t(uint32_t(lroundf(x*FINE))&0x1fffff);};return w(p.x)<<42|w(p.y)<<21|w(p.z);};
        for(uint32_t i=0;i<c.p.size();i++)at[key(c.p[i])].push_back(i);
        const auto own=c.n;for(const auto& [_,g]:at)if(g.size()>1)for(auto i:g)for(auto j:g)if(i!=j&&dot(own[i],own[j])>.78f*sqrtf(dot(own[i],own[i])*dot(own[j],own[j])))c.n[i]+=own[j];
        for(V& v:c.n){const float d=dot(v,v);v=d>1e-26f?v/sqrtf(d):V{0,1,0};}}
    const Look* find(const std::string& name,bool her=false)const{for(const Look& l:looks)if(l.name==name&&l.her==her)return &l;return nullptr;}
};
inline const Things& things(){static const Things t;return t;}
inline const Look& look(int n){return n<Things::FROM?closet().looks[n]:things().looks[n-Things::FROM];}
inline int number(const Look& l){if(!l.thing)return closet().number(l);const auto& all=things().looks;for(size_t i=0;i<all.size();i++)if(&all[i]==&l)return Things::FROM+int(i);throw std::runtime_error(l.name+" is not one of the things");}
// What of somebody goes for what they have put on.
inline Hidden hidden(const vector<const Look*>& on){
    Hidden o;for(const Look* l:on){const Thing& t=*l->thing;o.bald|=t.bald;o.neat|=t.neat;o.press.insert(o.press.end(),t.press.begin(),t.press.end());}
    return o;}
// How far their clothes stand off the body at each place of a belt, so that it goes over them: `from` and `out` in the pose, not yet drawn smaller.
inline vector<float> over(const Look& on,const Pose& pose,const Moved& moved,const vector<V>& from,const vector<V>& out){
    constexpr float NEAR=.25f,MOST=1.1f;vector<float> far_(from.size(),0.f);const float s=on.scale();
    for(size_t k=2;k<on.pieces.size();k++){                             // not the head and the hands
        const Piece& c=on.pieces[k];const int kind=on.stuff[c.stuff].kind;if(headdress(on,c)||kind==EYE||kind==LASH||kind==SCALP||kind==BARE||kind==NYLON)continue;
        const size_t B=c.bones.size();vector<bool> arm(c.p.size());        // an arm that hangs beside it is not under it
        for(size_t i=0;i<arm.size();i++){float w=0;for(size_t b=0;b<B;b++)if(const int j=c.bones[b];(j>15&&j<41)||(j>41&&j<67))w+=c.w[i*B+b];arm[i]=w>.5f;}
        for(int side=0;side<=int(c.twin);side++){
            const auto shift=moved?moved(int(k),side):vector<V>{};const Laid o=lay(on,c,pose,side,&shift,false);
            #pragma omp parallel for schedule(static)
            for(size_t u=0;u<from.size();u++){
                const V x=norm(cross(out[u],fabsf(out[u].y)<.9f?V{0,1,0}:V{0,0,1})),y=cross(x,out[u]);
                for(auto [i,j,k]:c.face){
                    if(arm[i])continue;
                    const V a=o.p[i]*(1/s)-from[u];if(dot(a,a)>4)continue;
                    const V b=o.p[j]*(1/s)-from[u],d=o.p[k]*(1/s)-from[u];
                    for(P t:{P{0,0},P{0,.40f},P{0,-.40f},P{.12f,0},P{-.12f,0}}){
                        const P p[3]={{dot(a,x)-t.x,dot(a,y)-t.y},{dot(b,x)-t.x,dot(b,y)-t.y},{dot(d,x)-t.x,dot(d,y)-t.y}};
                        const auto turn=[](P a,P b){return a.x*b.y-a.y*b.x;};const float w0=turn(p[1],p[2]),w1=turn(p[2],p[0]),w2=turn(p[0],p[1]),w=w0+w1+w2;
                        if(fabsf(w)<1e-9f||w0*w<0||w1*w<0||w2*w<0)continue;
                        const float h=(dot(a,out[u])*w0+dot(b,out[u])*w1+dot(d,out[u])*w2)/w;if(h>-NEAR&&h<MOST)far_[u]=max(far_[u],h);}}}}}
    return far_;}
// `t` on somebody who stands so. `on` is who, and `moved` where their cloth is: what is worn over clothes asks.
inline void wear(Builder& b,const Look& t,const Pose& given,int strands=3,const Look* on=nullptr,const Moved& moved={}){
    const Pose pose=own(t,given);auto h=pose[Jack::rig().head];if(t.her&&t.thing->worn==1)h.t+=h.q.rotate({0,-NECK,0});
    const auto was=b.id;const Mat mat=b.mat;b.mat=STONE;const uint32_t id=ID|uint32_t(number(t))<<8;
    const int fit=t.her&&!t.thing->parts[1].empty();const auto& units=t.thing->units[fit];vector<Pose::value_type> way(max<size_t>(1,units.size()),h);
    if(!units.empty()){
        vector<V> from,out;
        for(size_t u=0;u<units.size();u++){
            Quat q{0,{}},d{0,{}};const Quat lead=pose[units[u].bones[0].first].q;for(auto [j,w]:units[u].bones){const auto& at=pose[j];if(lead.inner(at.q)<0)w=-w;q=q+at.q*w;d=d+(Quat{0,at.t}*at.q)*(.5f*w);}
            const float k=1/sqrtf(q.inner(q));q=q*k;d=d*k;way[u]={q,(d*q.conj()).v*2};from.push_back(q.rotate(units[u].at)+way[u].t);out.push_back(q.rotate(units[u].out));}
        if(on){const auto far_=over(*on,own(*on,given),moved,from,out);
            for(size_t u=0;u<units.size();u++){float push=far_[u];if(u&&u+1<units.size())push=max(push,.5f*(far_[u-1]+far_[u+1]));way[u].t+=out[u]*push;}}}
    const float s=t.scale();
    for(const Thing::Part& c:t.thing->parts[fit]){
        vector<V> p(c.p.size()),n(c.p.size());for(size_t i=0;i<p.size();i++){const auto& w=way[c.unit.empty()?0:c.unit[i]];p[i]=(w.q.rotate(c.p[i])+w.t)*s;n[i]=w.q.rotate(c.n[i]);}
        for(auto [i,j,k]:c.face){
            b.id=id|uint32_t(c.stuff)|uint32_t(c.paint[i]+6*c.paint[j]+36*c.paint[k])<<16;b.smoothTri(p[i],p[j],p[k],n[i],n[j],n[k],c.uv[i],c.uv[j],c.uv[k]);}}
    if(t.locks)tresses(b,t,h,strands);
    b.id=was;b.mat=mat;
}
}
