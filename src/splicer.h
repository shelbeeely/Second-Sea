#pragma once
// What Rapture makes of their clothes: each of the ten outfits a second time, as splicers wear it (owner, 2026-12-30: "2 variants
// of every outfit, the clean version and the splicer version", and "just the outfits, not the actual character model"). The cloth
// is torn where a body tears it, bloody, and dirty from the ground up. Whoever wears it is the same: face, eyes, hair, hands, skin
// and how they stand. Nothing is cut anew: all of it is worked out from the clean outfit when that is loaded.
namespace Wardrobe {
inline float murk(V p){return .55f*(Noise::n(p.x+.31f*p.z+7,p.y+.17f*p.z)+Noise::n(p.y-.23f*p.x+19,p.z+.29f*p.y)+Noise::n(p.z+.21f*p.y+43,p.x-.19f*p.z));}

struct Rip {V at,way;float len,wide;};                                  // a tear: its middle, which way it runs, and half of its length and width
struct Hem {V at,up;float deep,far;};                                   // where cloth ends, which way it goes on from there, how deep it is frayed at the most, and how far round the place that goes
struct Stain {V at;float size;};
struct Ruin {vector<Rip> rips;vector<Hem> hems;vector<Stain> blood;float dirt;};
// By the places of the body at rest: his left is +X, the waist is 1.6 up, a knee -4.8, the ground -9.3; his elbow is at
// 3.34, 1.47, -1.22 and hers .4 nearer. Women's clothes are torn at the hem, the sleeve, the shoulder and the stocking.
inline const Ruin& ruin(int look){
    static const Ruin ALL[]={
        {{{{1.75f,4.55f,-.95f},{.75f,-.6f,.1f},.95f,.16f},{{-3.30f,1.55f,-1.45f},{.35f,-1,.3f},.60f,.24f},{{1.20f,-4.7f,.30f},{1,.35f,0},.62f,.30f},{{-1.0f,2.5f,.95f},{.5f,-1,0},.85f,.15f},{{-1.5f,-2.8f,.45f},{.3f,-1,0},.80f,.13f}},
          {{{1.1f,-9.2f,-.9f},{0,1,0},1.3f,1.7f},{{-1.1f,-9.2f,-.9f},{0,1,0},.5f,1.7f},{{3.85f,-.62f,.40f},{-.2f,.76f,-.6f},.8f,.9f},{{0,-2.1f,-.4f},{0,1,0},.55f,3.4f}},
          {{{-.6f,3.0f,1.1f},1.5f},{{.3f,5.3f,.4f},.8f},{{-3.4f,1.2f,-1},.9f},{{1.2f,-4.8f,.4f},.8f}},.55f},
        {{{{-1.55f,4.50f,-.5f},{-.8f,-.5f,.2f},.80f,.18f},{{3.35f,1.7f,-1.5f},{.4f,-1,.2f},.80f,.22f},{{-1.2f,-4.6f,.25f},{1,-.3f,0},.60f,.34f},{{1.35f,1.2f,.75f},{.25f,-1,0},.90f,.15f}},
          {{{1.1f,-9.2f,-.9f},{0,1,0},.6f,1.7f},{{-1.1f,-9.2f,-.9f},{0,1,0},1.5f,1.7f},{{-3.85f,-.62f,.40f},{.2f,.76f,-.6f},.9f,.9f},{{0,-2.1f,-.4f},{0,1,0},.7f,3.4f}},
          {{{.4f,3.9f,1.0f},1.7f},{{1.3f,1.0f,1.0f},1.1f},{{-3.5f,.1f,0},.9f}},.50f},
        {{{{3.32f,1.45f,-1.5f},{.4f,-1,.2f},.70f,.22f},{{-1.9f,4.35f,-.55f},{-.7f,-.8f,0},.85f,.15f},{{1.15f,-4.7f,.35f},{1,.2f,0},.70f,.42f},{{-1.10f,-4.3f,.45f},{1,-.25f,0},.66f,.24f},{{-1.3f,-2.9f,.55f},{1,.3f,0},.55f,.14f},{{.25f,2.9f,.9f},{-.5f,-1,0},.65f,.12f}},
          {{{1.1f,-9.0f,-.9f},{0,1,0},.5f,1.7f},{{-1.1f,-9.0f,-.9f},{0,1,0},.9f,1.7f},{{0,.35f,-.4f},{0,1,0},.45f,2.6f}},
          {{{.1f,3.4f,1.0f},1.4f},{{-1.1f,-4.4f,.5f},.9f},{{1.2f,-3.4f,.6f},.8f}},.55f},
        {{{{1.0f,3.2f,1.0f},{.5f,-1,0},.90f,.17f},{{-1.0f,1.2f,1.05f},{-.4f,-1,0},.80f,.14f},{{-1.15f,-4.75f,.3f},{1,.3f,0},.66f,.34f},{{1.5f,-3.0f,.5f},{.25f,-1,0},.85f,.15f},{{-2.5f,3.6f,-.6f},{-.5f,-1,.1f},.70f,.16f}},
          {{{1.1f,-9.2f,-.9f},{0,1,0},1.7f,1.7f},{{-1.1f,-9.2f,-.9f},{0,1,0},.6f,1.7f},{{3.05f,2.15f,-1.15f},{-.42f,.9f,0},.6f,.9f},{{0,-1.2f,-.4f},{0,1,0},.75f,3.0f}},
          {{{.9f,3.1f,1.1f},1.5f},{{-.8f,1.0f,1.1f},1.0f},{{0,5.2f,.4f},.7f},{{-1.2f,-4.8f,.4f},.8f}},.55f},
        {{{{-2.4f,3.6f,-.65f},{-.5f,-1,0},.80f,.17f},{{1.6f,4.5f,-.4f},{.8f,-.5f,0},.75f,.15f},{{1.20f,-4.7f,.35f},{1,-.2f,0},.70f,.40f},{{-1.45f,-3.4f,.5f},{.2f,-1,0},.80f,.16f},{{.9f,2.3f,1.0f},{.6f,-1,0},.60f,.12f}},
          {{{1.1f,-9.1f,-.9f},{0,1,0},.7f,1.7f},{{-1.1f,-9.1f,-.9f},{0,1,0},1.4f,1.7f},{{-3.3f,1.45f,-1.1f},{.4f,.9f,.1f},.6f,.9f}},
          {{{.9f,2.4f,1.1f},1.3f},{{-1.1f,-3.4f,.5f},1.0f},{{-.2f,5.3f,.3f},.8f}},.70f},
        {{{{1.35f,4.65f,-.75f},{.8f,-.5f,0},.70f,.14f},{{-2.35f,3.4f,-.75f},{-.4f,-1,0},.55f,.15f},{{2.2f,-5.3f,1.2f},{.1f,-1,0},1.60f,.16f},{{-1.6f,-6.0f,1.9f},{-.1f,-1,0},1.40f,.18f},{{1.2f,-7.4f,-.9f},{.1f,1,0},.70f,.12f},{{-1.15f,-8.0f,-.9f},{0,1,0},.60f,.10f}},
          {{{0,-7.2f,-.4f},{0,1,0},1.9f,6}},
          {{{.2f,4.6f,.6f},1.2f},{{-2.2f,-3.4f,1.6f},1.3f},{{1.8f,-5.8f,1.6f},1.3f}},.50f},
        {{{{-2.0f,4.3f,-.95f},{-.8f,-.5f,0},.55f,.13f},{{2.4f,1.7f,-1.15f},{.45f,-.9f,0},.45f,.12f},{{-3.05f,.7f,-.55f},{-.2f,-1,.8f},.50f,.12f},{{2.6f,-6.5f,1.2f},{.1f,-1,0},2.0f,.16f},{{-1.7f,-7.6f,2.4f},{0,-1,0},1.70f,.18f}},
          {{{0,-10.8f,-.4f},{0,1,0},2.6f,7}},
          {{{.3f,4.2f,.8f},1.2f},{{1.4f,2.4f,.9f},1.1f},{{-3.2f,.2f,-.2f},.9f},{{-1.5f,-7.4f,2.4f},1.6f}},.45f},
        {{{{1.45f,4.6f,-.8f},{.8f,-.5f,0},.75f,.14f},{{-2.85f,1.6f,-1.5f},{.3f,-1,.2f},.60f,.18f},{{1.75f,-4.2f,.2f},{0,-1,0},1.20f,.14f},{{.9f,.9f,1.0f},{.3f,-1,0},.70f,.12f},{{1.2f,-7.2f,-.9f},{.1f,1,0},.80f,.13f},{{-1.15f,-6.9f,-.8f},{0,1,0},.70f,.10f}},
          {{{0,-5.6f,-.4f},{0,1,0},1.2f,4},{{0,-.15f,-.4f},{0,1,0},.45f,3.0f},{{3.3f,.1f,-.2f},{-.2f,.8f,-.6f},.6f,.8f}},
          {{{-.4f,4.4f,.7f},1.2f},{{1.4f,2.3f,1.0f},1.0f},{{-2.9f,1.4f,-1.3f},.8f},{{.8f,-5.0f,.6f},.9f}},.50f},
        {{{{-1.5f,4.6f,-.75f},{-.8f,-.5f,0},.70f,.15f},{{2.3f,3.5f,-.75f},{.4f,-1,0},.50f,.14f},{{2.4f,-4.8f,1.0f},{.1f,-1,0},1.50f,.17f},{{-2.0f,-5.6f,1.3f},{-.1f,-1,0},1.30f,.15f}},
          {{{0,-7.0f,-.4f},{0,1,0},1.7f,6},{{1.35f,-7.95f,-.9f},{0,-1,0},.5f,1.0f}},
          {{{.1f,4.7f,.5f},1.3f},{{-.8f,2.2f,.9f},1.0f},{{1.6f,-4.6f,1.4f},1.2f}},.50f},
        {{{{1.4f,4.6f,-.75f},{.8f,-.5f,0},.70f,.14f},{{-2.4f,3.3f,-.75f},{-.4f,-1,0},.50f,.15f},{{-1.15f,-4.7f,.25f},{1,.3f,0},.60f,.30f},{{1.45f,-3.2f,.4f},{.2f,-1,0},.80f,.13f},{{1.1f,-5.6f,.05f},{1,-.2f,0},.50f,.18f}},
          {{{1.1f,-6.95f,-.7f},{0,1,0},.9f,1.5f},{{-1.1f,-6.95f,-.7f},{0,1,0},.5f,1.5f}},
          {{{.2f,4.5f,.6f},1.2f},{{-.7f,2.0f,.9f},1.1f},{{-1.1f,-4.6f,.4f},.8f}},.55f}};
    return ALL[look];
}
// How far cloth at a place is from where it is gone, dm; below 0 there is none. What is worn under a coat holds better.
inline float left(const Ruin& r,V p,float share=1,uint32_t hems=~0u){
    float o=9;const float rough=.80f*murk(p*2.4f)+.35f*murk(p*5.3f+V{5,1,9});       // no finer than the cloth is woven of triangles: the threads do the rest
    for(const Rip& a:r.rips){
        const V way=norm(a.way),q=p-a.at;const float s=dot(q,way),t=clamp(1-sq(s/a.len)),d=sqrtf(max(0.f,dot(q,q)-s*s));
        const float w=a.wide*share*sqrtf(t);o=min(o,(fabsf(s)<a.len?d-w:sqrtf(sq(fabsf(s)-a.len)+d*d))+.55f*a.wide*rough);}
    for(size_t i=0;i<r.hems.size();i++)if(hems>>i&1){
        const Hem& a=r.hems[i];const V q=p-a.at;const float s=dot(q,a.up);if(dot(q,q)-s*s>sq(a.far)||s>2.5f*a.deep+.6f)continue;
        const V c=q-a.up*s;const float k=clamp(.42f+.46f*murk(c*.95f+a.at)+.34f*murk(c*2.7f)+.10f*murk(c*5.f+q*.8f));
        o=min(o,s-a.deep*share*k*k);}
    return o;
}
// A cloth with holes: the triangles that are left, those at an edge cut through, and how bloody and dirty each point is.
inline Torn tear(const Ruin& r,const Piece& c,bool mirror,bool torn,float share,bool under=false){
    Torn o;const size_t N=c.p.size();const auto at=[&](size_t i){V p=c.p[i];if(mirror)p.x=-p.x;return p;};
    // A hem is only of the cloth that ends there: under the edge of a coat the trousers go on.
    uint32_t hems=0;for(size_t k=0;k<r.hems.size();k++){
        const Hem& h=r.hems[k];float low=9;for(size_t i=0;i<N;i++){const V q=at(i)-h.at;const float s=dot(q,h.up);if(dot(q,q)-s*s<sq(h.far))low=min(low,s);}
        if(low>-.55f&&low<.8f)hems|=1u<<k;}
    if(under){hems=0;for(size_t k=0;k<r.hems.size();k++)if(r.hems[k].far<2)hems|=1u<<k;}      // arms and legs show at a frayed cuff; nothing of the body does at the edge of a coat
    vector<float> f(N,1);if(torn||under)for(size_t i=0;i<N;i++)f[i]=left(r,at(i),share,hems);
    std::unordered_map<uint64_t,uint32_t> cuts;
    const auto cut=[&](uint32_t a,uint32_t b){
        if(a>b)std::swap(a,b);
        const auto [it,fresh]=cuts.emplace(uint64_t(a)<<32|b,uint32_t(N+o.cuts.size()));
        if(fresh)o.cuts.push_back({a,b,clamp(f[a]/(f[a]-f[b]),.02f,.98f)});
        return it->second;};
    const auto harm=[&](V p,float near){
        float blood=under?.35f:.62f*expf(-max(0.f,near)/.32f)*ss(-.35f,.5f,murk(p*.45f+V{3,0,8}));
        for(const Stain& s:r.blood)blood=max(blood,1.05f*ss(1.15f,.05f,sqrtf(dot(p-s.at,p-s.at))/s.size));
        const float dirt=r.dirt*(.42f+.75f*ss(-1.f,-9.f,p.y)+.35f*expf(-max(0.f,near)/.5f))+.26f*murk(p*.55f)+.16f*murk(p*1.7f);
        return P{clamp(blood),clamp(dirt*(p.y>4.6f&&fabsf(p.x)<1.2f?mix(.35f,1.f,ss(5.5f,4.6f,p.y)):1))};};
    for(size_t i=0;i<N;i++)o.harm.push_back(harm(at(i),torn||under?f[i]:1.f));
    for(auto [i,j,k]:c.face){
        if(under){if(f[i]+f[j]+f[k]<.54f)o.face.push_back({i,j,k});continue;}
        const uint32_t v[3]={i,j,k};int in=0;for(uint32_t a:v)in+=f[a]>0;if(!in)continue;
        const auto add=[&](uint32_t a,uint32_t b,uint32_t e){o.face.push_back({a,b,e});};
        if(in==3){add(i,j,k);continue;}
        int first=0;while((f[v[first]]>0)!=(in==1))first++;              // the one that is alone on its side
        const uint32_t a=v[first],b=v[(first+1)%3],e=v[(first+2)%3],x=cut(a,b),y=cut(a,e);
        if(in==1)add(a,x,y);else{add(x,b,e);add(x,e,y);}
        o.edge.push_back({x,y,in==1?a:b});}
    for(auto [i,j,t]:o.cuts)o.harm.push_back(o.harm[i]*(1-t)+o.harm[j]*t);
    return o;
}
inline bool cloth(int kind){return kind==WOOL||kind==LEATHER||kind==SATIN||kind==DENIM||kind==KNIT||kind==FELT||kind==GINGHAM||kind==DOTS||kind==TWEED||kind==COTTON||kind==LACE||kind==CORD||kind==NYLON||kind==TERRY;}

inline Look spliced(const Look& clean,int number,const Piece& body){
    Look l=clean;Ruin r=ruin(number);l.name+="_splicer";l.spliced=true;
    // What is under the holes: skin. She has stockings or bare legs already, so of her it is the arms and shoulders.
    int bare=-1;for(size_t i=0;i<l.stuff.size();i++)if(bare<0&&l.stuff[i].kind==BARE)bare=int(i);
    if(bare<0){bare=int(l.stuff.size());l.stuff.push_back({BARE,{1,1,1},{1,1,1},1});}
    // Each tear goes to the cloth that is nearest to where it was put, or it would be in the air before it.
    for(Rip& a:r.rips){
        float best=1.5f*1.5f;V to=a.at;
        for(const Piece& c:l.pieces)if(cloth(l.stuff[c.stuff].kind)&&c.layer!=9&&c.layer!=8&&c.p.size()>3000)for(int side=0;side<=int(c.twin);side++)
            for(V p:c.p){if(side)p.x=-p.x;const float d=dot(p-a.at,p-a.at);if(d<best){best=d;to=p;}}
        a.at=to;}
    for(size_t k=2;k<l.pieces.size();k++){
        Piece& c=l.pieces[k];const int kind=l.stuff[c.stuff].kind;if(kind==EYE||kind==LASH||kind==SCALP)continue;
        const bool holds=!cloth(kind)||c.layer==9;                       // shoes, buttons and buckles last; but a button goes with its cloth
        V mid;for(V p:c.p)mid+=p;mid=mid/float(c.p.size());const bool small=holds&&kind!=BARE&&c.p.size()<4000&&[&]{V lo{1e9f,1e9f,1e9f},hi=lo*-1;for(V p:c.p){lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};}return max({hi.x-lo.x,hi.y-lo.y,hi.z-lo.z})<.8f;}();
        const float share=c.layer==8||(c.layer==1&&kind==LACE)?.55f:1.f;
        for(int side=0;side<=int(c.twin);side++){
            V m=mid;if(side)m.x=-m.x;
            c.torn.push_back(small&&left(r,m)<.02f?Torn{}:tear(r,c,side,!holds,share));}
    }
    Piece skin=body;skin.skin=true;skin.twin=false;skin.stuff=bare;
    {vector<V> n(skin.p.size());for(auto [i,j,k]:skin.face){const V e=cross(skin.p[j]-skin.p[i],skin.p[k]-skin.p[i]);for(auto a:{i,j,k})n[a]+=e;}for(size_t i=0;i<n.size();i++)if(dot(n[i],n[i])>1e-12f)skin.p[i]=skin.p[i]-norm(n[i])*.075f;}      // well under the cloth
    Torn shown=tear(r,skin,false,false,1,true);
    // Never of the hips, which have trousers or a skirt under whatever is torn there, nor of her chest.
    {vector<std::array<uint32_t,3>> some;for(auto& t:shown.face){const V p=skin.p[t[0]];const float x=fabsf(p.x);if(x>2.3f||(p.y<-2.2f&&!l.her)||(p.y>1.2f&&(!l.her||x>(p.y>4.2f?.9f:1.7f))))some.push_back(t);}shown.face=std::move(some);}
    skin.torn={std::move(shown)};l.pieces.push_back(std::move(skin));
    return l;
}
}
