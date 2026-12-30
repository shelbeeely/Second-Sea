#pragma once
// What Rapture makes of them: each of the ten a second time, spliced (owner, 2026-12-30: "2 variants of every outfit, the
// clean version and the splicer version"). It is the same person in the same clothes, some years and much ADAM later. The
// cloth is torn where a body tears it, bloody, and dirty from the ground up; the skin grows where it should not, the hair
// falls out, the eyes have gone bad. Nothing is cut anew: all of it is worked out from the clean one when that is loaded.
namespace Wardrobe {
inline float murk(V p){return .55f*(Noise::n(p.x+.31f*p.z+7,p.y+.17f*p.z)+Noise::n(p.y-.23f*p.x+19,p.z+.29f*p.y)+Noise::n(p.z+.21f*p.y+43,p.x-.19f*p.z));}

struct Rip {V at,way;float len,wide;};                                  // a tear: its middle, which way it runs, and half of its length and width
struct Hem {V at,up;float deep,far;};                                   // where cloth ends, which way it goes on from there, how deep it is frayed at the most, and how far round the place that goes
struct Growth {V at;float size,high;};                                  // on a face, as he has it
struct Stain {V at;float size;};
struct Ruin {vector<Rip> rips;vector<Hem> hems;vector<Stain> blood;vector<Growth> growths;float dirt,bald;V eye;Mood face;};
// By the places of the body at rest: his left is +X, the waist is 1.6 up, a knee -4.8, the ground -9.3; his elbow is at
// 3.34, 1.47, -1.22 and hers .4 nearer. Women's clothes are torn at the hem, the sleeve, the shoulder and the stocking.
inline const Ruin& ruin(int look){
    static const Ruin ALL[]={
        {{{{1.75f,4.55f,-.95f},{.75f,-.6f,.1f},.95f,.16f},{{-3.30f,1.55f,-1.45f},{.35f,-1,.3f},.60f,.24f},{{1.20f,-4.7f,.30f},{1,.35f,0},.62f,.30f},{{-1.0f,2.5f,.95f},{.5f,-1,0},.85f,.15f},{{-1.5f,-2.8f,.45f},{.3f,-1,0},.80f,.13f}},
          {{{1.1f,-9.2f,-.9f},{0,1,0},1.3f,1.7f},{{-1.1f,-9.2f,-.9f},{0,1,0},.5f,1.7f},{{3.85f,-.62f,.40f},{-.2f,.76f,-.6f},.8f,.9f},{{0,-2.1f,-.4f},{0,1,0},.55f,3.4f}},
          {{{-.6f,3.0f,1.1f},1.5f},{{.3f,5.3f,.4f},.8f},{{-3.4f,1.2f,-1},.9f},{{1.2f,-4.8f,.4f},.8f}},{{{.62f,7.85f,.30f},.24f,.12f},{{.80f,7.42f,-.02f},.17f,.09f},{{.66f,6.86f,.30f},.14f,.055f},{{.45f,8.22f,.10f},.20f,.09f}},.55f,.30f,{.30f,.34f,.22f},
          {-.030f,.020f,.034f,.02f,.55f,-.6f,.9f}},
        {{{{-1.55f,4.50f,-.5f},{-.8f,-.5f,.2f},.80f,.18f},{{3.35f,1.7f,-1.5f},{.4f,-1,.2f},.80f,.22f},{{-1.2f,-4.6f,.25f},{1,-.3f,0},.60f,.34f},{{1.35f,1.2f,.75f},{.25f,-1,0},.90f,.15f}},
          {{{1.1f,-9.2f,-.9f},{0,1,0},.6f,1.7f},{{-1.1f,-9.2f,-.9f},{0,1,0},1.5f,1.7f},{{-3.85f,-.62f,.40f},{.2f,.76f,-.6f},.9f,.9f},{{0,-2.1f,-.4f},{0,1,0},.7f,3.4f}},
          {{{.4f,3.9f,1.0f},1.7f},{{1.3f,1.0f,1.0f},1.1f},{{-3.5f,.1f,0},.9f}},{{{-.70f,7.02f,.24f},.22f,.11f},{{-.52f,6.62f,.38f},.15f,.07f},{{-.78f,7.45f,.02f},.16f,.08f},{{-.35f,8.12f,.28f},.17f,.08f}},.50f,.25f,{.52f,.47f,.20f},
          {.010f,.040f,.020f,.05f,.30f,1.5f,1.1f}},
        {{{{3.32f,1.45f,-1.5f},{.4f,-1,.2f},.70f,.22f},{{-1.9f,4.35f,-.55f},{-.7f,-.8f,0},.85f,.15f},{{1.15f,-4.7f,.35f},{1,.2f,0},.70f,.42f},{{-1.10f,-4.3f,.45f},{1,-.25f,0},.66f,.24f},{{-1.3f,-2.9f,.55f},{1,.3f,0},.55f,.14f},{{.25f,2.9f,.9f},{-.5f,-1,0},.65f,.12f}},
          {{{1.1f,-9.0f,-.9f},{0,1,0},.5f,1.7f},{{-1.1f,-9.0f,-.9f},{0,1,0},.9f,1.7f},{{0,.35f,-.4f},{0,1,0},.45f,2.6f}},
          {{{.1f,3.4f,1.0f},1.4f},{{-1.1f,-4.4f,.5f},.9f},{{1.2f,-3.4f,.6f},.8f}},{{{.70f,7.70f,.18f},.26f,.13f},{{.30f,8.02f,.45f},.17f,.09f},{{.78f,7.10f,.05f},.20f,.10f},{{.55f,6.60f,.33f},.15f,.06f},{{-.60f,7.95f,.25f},.15f,.06f}},.55f,.34f,{.44f,.46f,.40f},
          {-.045f,.030f,.040f,-.02f,.45f,-.9f,-.6f}},
        {{{{1.0f,3.2f,1.0f},{.5f,-1,0},.90f,.17f},{{-1.0f,1.2f,1.05f},{-.4f,-1,0},.80f,.14f},{{-1.15f,-4.75f,.3f},{1,.3f,0},.66f,.34f},{{1.5f,-3.0f,.5f},{.25f,-1,0},.85f,.15f},{{-2.5f,3.6f,-.6f},{-.5f,-1,.1f},.70f,.16f}},
          {{{1.1f,-9.2f,-.9f},{0,1,0},1.7f,1.7f},{{-1.1f,-9.2f,-.9f},{0,1,0},.6f,1.7f},{{3.05f,2.15f,-1.15f},{-.42f,.9f,0},.6f,.9f},{{0,-1.2f,-.4f},{0,1,0},.75f,3.0f}},
          {{{.9f,3.1f,1.1f},1.5f},{{-.8f,1.0f,1.1f},1.0f},{{0,5.2f,.4f},.7f},{{-1.2f,-4.8f,.4f},.8f}},{{{-.66f,7.78f,.24f},.22f,.11f},{{-.74f,7.05f,.14f},.21f,.12f},{{-.30f,8.15f,.32f},.16f,.07f},{{.58f,6.72f,.36f},.15f,.06f}},.55f,.30f,{.55f,.50f,.24f},
          {.038f,.044f,-.004f,-.08f,.20f,1.9f,.3f}},
        {{{{-2.4f,3.6f,-.65f},{-.5f,-1,0},.80f,.17f},{{1.6f,4.5f,-.4f},{.8f,-.5f,0},.75f,.15f},{{1.20f,-4.7f,.35f},{1,-.2f,0},.70f,.40f},{{-1.45f,-3.4f,.5f},{.2f,-1,0},.80f,.16f},{{.9f,2.3f,1.0f},{.6f,-1,0},.60f,.12f}},
          {{{1.1f,-9.1f,-.9f},{0,1,0},.7f,1.7f},{{-1.1f,-9.1f,-.9f},{0,1,0},1.4f,1.7f},{{-3.3f,1.45f,-1.1f},{.4f,.9f,.1f},.6f,.9f}},
          {{{.9f,2.4f,1.1f},1.3f},{{-1.1f,-3.4f,.5f},1.0f},{{-.2f,5.3f,.3f},.8f}},{{{.72f,7.00f,.18f},.24f,.12f},{{.52f,6.52f,.38f},.17f,.08f},{{-.62f,7.88f,.26f},.18f,.08f},{{.80f,7.50f,-.05f},.15f,.07f}},.70f,.28f,{.40f,.45f,.30f},
          {-.020f,.034f,.026f,.0f,.60f,1.4f,-1.0f}},
        {{{{1.35f,4.65f,-.75f},{.8f,-.5f,0},.70f,.14f},{{-2.35f,3.4f,-.75f},{-.4f,-1,0},.55f,.15f},{{2.2f,-5.3f,1.2f},{.1f,-1,0},1.60f,.16f},{{-1.6f,-6.0f,1.9f},{-.1f,-1,0},1.40f,.18f},{{1.2f,-7.4f,-.9f},{.1f,1,0},.70f,.12f},{{-1.15f,-8.0f,-.9f},{0,1,0},.60f,.10f}},
          {{{0,-7.2f,-.4f},{0,1,0},1.9f,6}},
          {{{.2f,4.6f,.6f},1.2f},{{-.9f,.2f,1.1f},1.4f},{{1.8f,-5.8f,1.6f},1.3f}},{{{-.60f,7.80f,.26f},.19f,.09f},{{-.70f,7.02f,.18f},.17f,.08f},{{-.46f,6.60f,.40f},.12f,.045f}},.50f,.24f,{.40f,.45f,.28f},
          {.050f,.014f,.024f,-.05f,.15f,-.9f,.4f}},
        {{{{-2.0f,4.3f,-.95f},{-.8f,-.5f,0},.55f,.13f},{{2.4f,1.7f,-1.15f},{.45f,-.9f,0},.45f,.12f},{{-3.05f,.7f,-.55f},{-.2f,-1,.8f},.50f,.12f},{{2.6f,-6.5f,1.2f},{.1f,-1,0},2.0f,.16f},{{-1.7f,-7.6f,2.4f},{0,-1,0},1.70f,.18f}},
          {{{0,-10.8f,-.4f},{0,1,0},2.6f,7}},
          {{{.3f,4.2f,.8f},1.2f},{{1.0f,.6f,1.0f},1.3f},{{-3.2f,.2f,-.2f},.9f},{{-1.5f,-7.4f,2.4f},1.6f}},{{{.66f,7.72f,.22f},.21f,.10f},{{.74f,7.10f,.10f},.19f,.10f},{{.42f,8.02f,.34f},.13f,.05f}},.45f,.22f,{.56f,.50f,.22f},
          {-.020f,.050f,.030f,.06f,.25f,1.3f,.8f}},
        {{{{1.45f,4.6f,-.8f},{.8f,-.5f,0},.75f,.14f},{{-2.85f,1.6f,-1.5f},{.3f,-1,.2f},.60f,.18f},{{1.75f,-4.2f,.2f},{0,-1,0},1.20f,.14f},{{.9f,.9f,1.0f},{.3f,-1,0},.70f,.12f},{{1.2f,-7.2f,-.9f},{.1f,1,0},.80f,.13f},{{-1.15f,-6.9f,-.8f},{0,1,0},.70f,.10f}},
          {{{0,-5.6f,-.4f},{0,1,0},1.2f,4},{{0,-.15f,-.4f},{0,1,0},.45f,3.0f},{{3.3f,.1f,-.2f},{-.2f,.8f,-.6f},.6f,.8f}},
          {{{-.4f,4.4f,.7f},1.2f},{{1.0f,.8f,1.1f},1.1f},{{-2.9f,1.4f,-1.3f},.8f},{{.8f,-5.0f,.6f},.9f}},{{{-.68f,7.74f,.20f},.20f,.10f},{{-.72f,7.20f,.08f},.17f,.09f},{{-.40f,8.05f,.34f},.15f,.06f}},.50f,.30f,{.45f,.47f,.30f},
          {-.034f,.048f,.034f,.0f,.40f,-.7f,-1.1f}},
        {{{{-1.5f,4.6f,-.75f},{-.8f,-.5f,0},.70f,.15f},{{2.3f,3.5f,-.75f},{.4f,-1,0},.50f,.14f},{{2.4f,-4.8f,1.0f},{.1f,-1,0},1.50f,.17f},{{-2.0f,-5.6f,1.3f},{-.1f,-1,0},1.30f,.15f}},
          {{{0,-7.0f,-.4f},{0,1,0},1.7f,6},{{1.35f,-7.95f,-.9f},{0,-1,0},.5f,1.0f}},
          {{{.1f,4.7f,.5f},1.3f},{{-.8f,2.2f,.9f},1.0f},{{1.6f,-4.6f,1.4f},1.2f}},{{{.60f,7.86f,.24f},.22f,.11f},{{.72f,7.36f,.10f},.16f,.08f},{{.66f,6.80f,.24f},.15f,.07f},{{-.50f,7.98f,.28f},.14f,.05f}},.50f,.36f,{.50f,.52f,.42f},
          {.060f,.050f,.004f,-.14f,.10f,2.0f,.2f}},
        {{{{1.4f,4.6f,-.75f},{.8f,-.5f,0},.70f,.14f},{{-2.4f,3.3f,-.75f},{-.4f,-1,0},.50f,.15f},{{-1.15f,-4.7f,.25f},{1,.3f,0},.60f,.30f},{{1.45f,-3.2f,.4f},{.2f,-1,0},.80f,.13f},{{1.1f,-5.6f,.05f},{1,-.2f,0},.50f,.18f}},
          {{{1.1f,-6.95f,-.7f},{0,1,0},.9f,1.5f},{{-1.1f,-6.95f,-.7f},{0,1,0},.5f,1.5f}},
          {{{.2f,4.5f,.6f},1.2f},{{-.7f,2.0f,.9f},1.1f},{{-1.1f,-4.6f,.4f},.8f}},{{{-.64f,7.80f,.24f},.20f,.10f},{{-.76f,7.30f,.02f},.15f,.08f},{{-.62f,6.80f,.28f},.16f,.075f}},.55f,.28f,{.42f,.40f,.18f},
          {-.026f,.046f,.036f,.02f,.50f,1.5f,1.2f}}};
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
// How bald he is at a place of his head, 0 to 1. `raw`: before it is made a patch with an edge.
inline float thinned(const Ruin& r,int number,V p){float o=.5f+.62f*murk(p*1.9f+V{number*3.f,1,2});for(const Growth& e:r.growths)if(far(p,e.at)<1.35f*e.size)o=0;return o;}
inline float bared(const Ruin& r,int number,V p){return ss(r.bald+.10f,r.bald-.06f,thinned(r,number,p));}
// How far the skin of the head stands out there, dm: a lump, and smaller ones on it and by it.
inline float swollen(const Ruin& r,int number,V q){
    const float a=fabsf(q.x)-EYE_AT.x,b=q.y-EYE_AT.y;float up=0;
    for(size_t i=0;i<r.growths.size();i++){
        const Growth& g=r.growths[i];const V e=q-g.at;if(dot(e,e)>sq(3*g.size))continue;up=max(up,1.45f*g.high*expf(-dot(e,e)/sq(.85f*g.size)));
        for(int k=0;k<5;k++){const auto any=[&](int w){return 2*rnd(hash32(number*977+uint32_t(i)*61+k*7+w))-1;};const V a=e-V{any(1),any(2),.6f*any(3)}*(.95f*g.size);const float s=g.size*(.34f+.14f*any(4));up+=.62f*s*expf(-dot(a,a)/(s*s))*(k?1:.6f);}}
    return (up+.012f*murk(q*3.4f))*(q.z>0?ss(.15f,.27f,sqrtf(a*a+1.6f*b*b)):1);}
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
inline Mood wild(int look){return ruin(look).face;}
inline bool cloth(int kind){return kind==WOOL||kind==LEATHER||kind==SATIN||kind==DENIM||kind==KNIT||kind==FELT||kind==GINGHAM||kind==DOTS||kind==TWEED||kind==COTTON||kind==LACE||kind==CORD||kind==NYLON||kind==TERRY;}

inline Look spliced(const Look& clean,int number,const Piece& body){
    Look l=clean;Ruin r=ruin(number);l.name+="_splicer";l.face=number+Closet::LOOKS;l.spliced=true;
    l.stance[0]=clean.wild[0];l.stance[1]=clean.wild[1];
    l.stuff[4].a=r.eye*.55f;                                             // the iris
    // What is under the holes: skin. She has stockings or bare legs already, so of her it is the arms and shoulders.
    int bare=-1;for(size_t i=0;i<l.stuff.size();i++)if(l.stuff[i].kind==BARE)bare=int(i);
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
    if(l.her){Torn some;for(size_t i=0;i<shown.face.size();i++){const V p=skin.p[shown.face[i][0]];if(p.y>1&&fabsf(p.x)>(p.y>4.2f?.9f:1.7f))some.face.push_back(shown.face[i]);}shown.face=std::move(some.face);}
    skin.torn={std::move(shown)};l.pieces.push_back(std::move(skin));
    // Growths under the skin of the face.
    const float low=l.her?NECK:0;
    for(Piece& c:l.pieces)if(const int kind=l.stuff[c.stuff].kind;kind==FACE||kind==SCALP){
        Torn t;t.face=c.face;for(V& p:c.p){
const V q{p.x,p.y+low,p.z};float sore=0;for(const Growth& g:r.growths)sore=max(sore,ss(2.1f,.7f,far(q,g.at)/g.size));
            t.harm.push_back({bared(r,number,q),sore});p+=norm(q-V{0,7.15f,-.40f})*swollen(r,number,q);}
        if(kind==SCALP)c.torn={std::move(t)};}
    // Hair: some of it gone, the rest in strings.
    const int S=l.steps;vector<V> hair;vector<float> wide;const V SKULL{0,7.5f-low,-.46f};
    for(int i=0;i<l.locks;i++){
        const V* g=&clean.hair[size_t(i)*S];const V root{g[0].x,g[0].y+low,g[0].z};uint32_t s=hash32(uint32_t(i)*7919+number*131);const auto any=[&]{return rnd(s=hash32(s))-.5f;};
        if(const float gone=thinned(r,number,root);gone<=0||gone+.35f*any()<r.bald)continue;
        const V push{.8f*murk(root*2.3f+V{9,number*2.f,1})+.5f*any(),.55f*murk(root*2.1f+V{1,7,number*5.f})+.3f*any()-.18f,.8f*murk(root*2.6f+V{number*4.f,3,3})+.5f*any()};
        const float loose=.34f+(any()>.36f?.75f:0.f),kink=5+4*any(),turn=TAU*any();float long_=0;for(int k=1;k<S;k++)long_+=far(g[k],g[k-1]);
        for(int k=0;k<S;k++){
            const float f=float(k)/(S-1),b=f*sqrtf(f);V p=g[k]+push*(loose*b*min(1.f,.45f+long_))+V{cosf(kink*f*TAU+turn),0,sinf(kink*f*TAU+turn)}*(.028f*f*min(1.f,long_));
            const V o=p-SKULL,round{o.x/.93f,o.y/1.19f,o.z/1.12f};const float d=sqrtf(dot(round,round));if(d<1&&k)p=SKULL+o/d*1.0f;hair.push_back(p);}
        wide.push_back(clean.wide[i]*(.75f+.5f*(any()+.5f)));}
    l.locks=int(wide.size());l.hair=std::move(hair);l.wide=std::move(wide);
    return l;
}
}
