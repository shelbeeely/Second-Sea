#pragma once
// Masks, hats, glasses and what lies about, after the owner's archive of splicer accessories and made anew by
// director/accessories.py. Anybody of the wardrobe can put any of them on, clean or spliced: `wear`.
namespace Wardrobe {
struct Thing {std::string name;int worn=0;bool bald=false,neat=false,smooth=false;vector<std::pair<V,V>> press;vector<Piece> pieces[2];};   // `worn`: 0 not at all, 1 on the head, 2 on the body
struct Things {
    static constexpr int FROM=64;                                       // their numbers come after those of people
    std::deque<Look> looks;std::deque<Thing> all;
    Things(const char* path="local-assets/things.bin"){
        Unpack in(path,"SST1","Missing or invalid things: run python3 assets/unpack.py --wardrobe");
        for(int n=in.whole(1,64);n--;){
            all.emplace_back();Thing& t=all.back();
            for(int i=0;i<16;i++)if(const char c=char(in.word()))t.name+=c;
            t.worn=in.whole(0,2);const int hides=in.whole(0,7);t.bald=hides&1;t.neat=hides&2;t.smooth=hides&4;
            const auto place=[&]{V v;v.x=in.real();v.y=in.real();v.z=in.real();return v;};
            for(int k=in.whole(0,8);k--;){const V at=place(),way=place();t.press.push_back({at,way});}
            const int stuffs=in.whole(1,64),colours=in.whole(1,8);
            for(int c=0;c<colours;c++){
                std::string colour;for(int i=0;i<12;i++)if(const char a=char(in.word()))colour+=a;
                Look l;l.name=colours>1?t.name+"_"+colour:t.name;l.thing=&t;l.stuff.resize(stuffs);
                for(Material& m:l.stuff){m.kind=in.whole(0,KINDS-1);m.a=place();m.b=place();m.scale=in.real();}
                for(int her=0;her<2;her++){l.her=her;looks.push_back(l);}}
            const int fits=in.whole(1,2);
            for(int fit=0;fit<fits;fit++)for(int k=in.whole(1,64);k--;){
                Piece p;p.stuff=in.whole(0,stuffs-1);const int points=in.word(),low=in.word(),faces=low|in.word()<<16;if(points<3||faces<1||faces>400000)in.stop();
                const auto v=in.line(points,3),q=in.line(points,2),f=in.line(faces,3),c=in.line(points,1);
                p.p.resize(points);p.uv.resize(points);p.paint.resize(points);p.face.resize(faces);
                for(int i=0;i<points;i++){p.p[i]=V{float(v[3*i]),float(v[3*i+1]),float(v[3*i+2])}/FINE;p.uv[i]=P{float(q[2*i]),float(q[2*i+1])}*(1/1000.f);p.paint[i]=clamp(c[i]/255.f);}
                for(int i=0;i<faces;i++)for(int a=0;a<3;a++)if(int(p.face[i][a]=uint16_t(f[3*i+a]))>=points)in.stop();
                p.bones.resize(in.whole(0,JOINTS));for(int& j:p.bones)j=in.whole(0,JOINTS-1);
                if(p.bones.empty()){p.bones={int(Jack::rig().head)};p.w.assign(points,1);}
                else{const size_t B=p.bones.size();p.w.resize(points*B);for(size_t b=0;b<B;b++){const auto g=in.line(points,1);for(int i=0;i<points;i++)p.w[i*B+b]=float(g[i])/SHARE;}}
                t.pieces[fit].push_back(std::move(p));}
        }
        if(!in.done()||looks.size()>191)in.stop();
    }
    static constexpr int JOINTS=Jack::Rig::joints;
    const Look* find(const std::string& name,bool her=false)const{for(const Look& l:looks)if(l.name==name&&l.her==her)return &l;return nullptr;}
};
inline const Things& things(){static const Things t;return t;}
inline const Look& look(int n){return n<Things::FROM?closet().looks[n]:things().looks[n-Things::FROM];}
inline int number(const Look& l){if(!l.thing)return closet().number(l);const auto& all=things().looks;for(size_t i=0;i<all.size();i++)if(&all[i]==&l)return Things::FROM+int(i);throw std::runtime_error(l.name+" is not one of the things");}
// What of somebody goes for what they have put on.
inline Hidden hidden(const vector<const Look*>& on){
    Hidden o;for(const Look* l:on){const Thing& t=*l->thing;o.bald|=t.bald;o.neat|=t.neat;o.smooth|=t.smooth;o.press.insert(o.press.end(),t.press.begin(),t.press.end());}
    return o;}
// `t` on somebody who stands so.
inline void wear(Builder& b,const Look& t,const Pose& given,int strands=3){
    Pose pose=own(t,given);auto& h=pose[Jack::rig().head];if(t.her&&t.thing->worn==1)h.t+=h.q.rotate({0,-NECK,0});
    const auto was=b.id;const Mat mat=b.mat;b.mat=STONE;const uint32_t id=ID|uint32_t(number(t))<<8;const auto& two=t.thing->pieces;
    for(const Piece& c:t.her&&!two[1].empty()?two[1]:two[0]){
        const Laid o=lay(t,c,pose,false);
        for(auto [i,j,k]:c.face){
            b.id=id|uint32_t(c.stuff)|uint32_t(85*(c.paint[i]+c.paint[j]+c.paint[k])+.5f)<<16;
            b.smoothTri(o.p[i],o.p[j],o.p[k],o.n[i],o.n[j],o.n[k],c.uv[i],c.uv[j],c.uv[k]);}}
    b.id=was;b.mat=mat;(void)strands;
}
}
