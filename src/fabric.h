#pragma once
#include <mutex>
#include "scan.h"
#include "wardrobe.h"
// What the people of wardrobe.h are made of: wool and satin, leather, skin with its paint, hair. A light asks `made` what
// it falls on, and `Stuff` how much of it goes to the eye, by the shine or from under the surface.
namespace Wardrobe {
struct Stuff {
    V ink,mirror{.04f,.04f,.04f},n,along;                               // colour, how much shines back straight on, the normal, and the way of a thread or a hair
    float rough=.6f,fuzz=0,stretch=0,oil=0,gloss=.3f,through=0;         // the bloom of wool; satin; a share of a smoother shine over the rough one; how much light a thin cloth lets past
    V free;                                                             // how far light goes under the surface before it comes out, dm, by colour: Stuff::spread
    float clear=0,power=0;V bent;                                       // glass: how much goes through it, and how that is bent, by a lens
    V flat,lens;                                                        // the normal of what lies below the shine, and where on an iris this is
    bool hair=false;V glint;                                            // a hair's own colour where it catches the light
    static float ggx(float c,float r){const float a=r*r,d=c*c*(a*a-1)+1;return a*a/(3.14159f*d*d);}
    float width(float share)const{return share<oil?gloss:rough;}
    V under()const{return dot(flat,flat)>0?flat:n;}
    float facets(V h)const{                                             // how many of its small mirrors lie so
        const float c=max(0.f,dot(n,h));
        if(stretch>0){const float t=dot(along,h),b=dot(cross(n,along),h),x=rough*(1+stretch),y=rough*(1-.6f*stretch),q=sq(t/(x*x))+sq(b/(y*y))+c*c;return 1/(3.14159f*sq(x*y)*q*q);}
        return mix(ggx(c,rough),oil>0?ggx(c,gloss):0,oil);}
    V fresnel(float c)const{return mirror+(V{1,1,1}-mirror)*(powf(1-clamp(c),5)*(1-.8f*rough));}
    // For light from `l` to the eye at `v`, with the cosine in it, so that a wall in full light gives 1: what comes out of it, and what shines off it.
    V soft(V l,V v)const{
        if(hair){                                                       // Kajiya and Kay, with the second glint in the hair's own colour
            const float sl=sqrtf(max(0.f,1-sq(dot(along,l)))),facing=ss(-.35f,.55f,dot(n,l));const V h=norm(l+v);
            const auto lobe=[&](float shift,float p){const V t=norm(along+n*shift);const float c=dot(t,h);return powf(sqrtf(max(0.f,1-c*c)),p);};
            return (ink*(sl*.75f)+V{1,1,1}*(.09f*lobe(-.10f,160))+glint*(.42f*lobe(.09f,42)))*facing;
        }
        const float c=dot(under(),l);if(c<=0)return ink*(through*-c);
        V o=ink*(c*max(.2f,1-1.35f*dot(lens,l)));                       // the cornea is a lens: it gathers the light on the far side of the iris
        if(fuzz>0)o+=(ink*.6f+V{.02f,.02f,.02f})*(fuzz*powf(1-max(.02f,dot(n,v)),3)*c);
        return o;
    }
    V shine(V l,V v)const{
        const float c=dot(n,l),e=max(.02f,dot(n,v));if(hair||c<=0)return {};
        const V h=norm(l+v);const float k=sq(rough+1)/8,g=1/((c*(1-k)+k)*(e*(1-k)+k));
        return fresnel(dot(h,v))*(facets(h)*g*.25f*3.14159f*c);
    }
    // A way for the light to have come, as often as it shines from there, and how often that is.
    V pick(V v,float a,float b,float c)const{
        const float r=width(c),w=TAU*b,x=stretch>0?sq(rough*(1+stretch)):r*r,y=stretch>0?sq(rough*(1-.6f*stretch)):r*r,z=sqrtf(a/max(1e-6f,1-a));
        V t,u;if(stretch>0){t=along;u=cross(n,along);}else basis(n,t,u);
        const V h=norm(t*(x*z*cosf(w))+u*(y*z*sinf(w))+n);return h*(2*dot(h,v))-v;
    }
    float chance(V l,V v)const{const V h=norm(l+v);return facets(h)*max(0.f,dot(n,h))/max(1e-4f,4*dot(h,v));}
    // Light that has gone under a surface comes out again so far off (Christensen and Burley 2015). `d` is of one colour.
    static float spread(float r,float d){r=max(r,1e-4f);return (expf(-r/d)+expf(-r/(3*d)))/(25.1327f*d*r);}
    V reach()const{const auto one=[](float f,float a){return f/(3.5f+100*sq(sq(min(a,.9f)-.33f)));};return {one(free.x,ink.x),one(free.y,ink.y),one(free.z,ink.z)};}
};
constexpr V SKIN{.0367f,.0137f,.0068f};                                 // measured: Jensen et al. 2001. Red goes five times as far as blue, so the edge of a shadow is red

// ---- Faces ---------------------------------------------------------------------------------------------------------

// How low hair grows, as hairline() in heads.py. `p` is a place on his face at rest.
inline float grows(V p,bool her){
    static constexpr float MEN[][2]={{0,8.00f},{20,8.02f},{38,8.10f},{50,7.92f},{62,7.56f},{74,7.32f},{82,7.05f},{92,6.98f},{104,7.18f},{125,6.80f},{150,6.48f},{180,6.38f}},
        WOMEN[][2]={{0,8.02f},{25,8.02f},{45,7.92f},{58,7.66f},{72,7.42f},{84,7.20f},{96,7.22f},{112,6.98f},{135,6.66f},{180,6.42f}};
    const float d=atan2f(fabsf(p.x),p.z+.5f)*57.29578f;const auto* t=her?WOMEN:MEN;int k=1;while(t[k][0]<d&&t[k][0]<180)k++;
    return p.y-mix(t[k-1][1],t[k][1],clamp((d-t[k-1][0])/(t[k][0]-t[k-1][0])));
}
// The map of his face, painted over for each of them: other skin, other brows, her lips and lashes, his beard.
struct Faces {
    static constexpr int N=Jack::Rig::Diffuse::N;
    V tone,palm;float light=1;                                                        // the skin of his brow and of his hands in the map, in the middle
    mutable vector<uint8_t> map[2*Closet::LOOKS];mutable std::once_flag once[2*Closet::LOOKS];
    static float gone(V c){return ss(1.56f,1.38f,c.x/max(c.y,1e-4f));}  // hair in the map is as brown as it is red; skin is redder
    Faces(){
        const auto& r=Jack::rig();const auto& d=Jack::Rig::diffuse();float a=0,b=0;
        for(int i=0;i<int(r.count);i++){
            const auto& v=r.vertices[i];const V p{v.p[0]*.001f,v.p[1]*.001f,v.p[2]*.001f};
            if(i>=4809&&p.z>.25f&&p.y>6.8f&&p.y<7.95f&&fabsf(p.x)<.7f){const V c=d.sample(d.vertex(i,1),4);if(gone(c)<.05f){tone+=c;a++;}}
            if(i<4809&&p.y<-.7f&&p.y>-2&&fabsf(p.x)>3){palm+=d.sample(d.vertex(i,1),4);b++;}}
        tone=tone/a;palm=palm/b;light=.28f/luma(tone);
    }
    static V pale(V c){return mix(c,V{.97f,1.02f,.93f}*luma(c),.50f);}    // the skin of a splicer, all over
    // What ADAM does to it: no blood in the skin but in its veins, sores about what grows there, and what has run and dried.
    static V spoil(const Look& l,V p,V c,float fine,float lip){
        const int number=l.face-Closet::LOOKS;const Ruin& r=ruin(number);const float a=fabsf(p.x),up=luma(c);const V off{number*3.1f,number*1.7f,number*5.3f};
        const float front=ss(-.1f,.2f,p.z),blotch=murk(p*2.1f+off),grain=murk(p*9.f+off);
        const V sound=c;c=mix(pale(c),c,lip)*(1+.10f*blotch+.05f*grain);
        c=mix(c,c*V{1.12f,.74f,.70f},.55f*ss(.10f,.55f,blotch));                                    // red in places
        const float ex=(a-.352f)/.26f,ey=(p.y-7.27f)/.17f;c=mix(c,c*V{.44f,.31f,.36f},.80f*ss(1.25f,.45f,sqrtf(ex*ex+ey*ey))*front);                     // sleepless
        // Veins: where a noise goes through nothing it draws a line, and they fork as it does.
        const auto line=[&](float f,float w,V o){return ss(w,.25f*w,fabsf(murk(p*f+V{.22f,.22f,.22f}*murk(p*(2.3f*f))+o)));};
        const float vein=max(line(1.7f,.030f,off),.7f*line(3.3f,.034f,off+V{5,5,5}))*ss(-.15f,.35f,murk(p*1.1f+off+V{2,9,4}));c=mix(c,c*V{.52f,.42f,.66f},.48f*vein*(1-lip));
        for(const Growth& g:r.growths){
            const float d=far(p,g.at)/g.size,edge=d+.22f*grain+.18f*blotch;
            c=mix(c,V{.30f,.095f,.085f}*(.55f+up*1.3f),.70f*ss(1.75f,.75f,edge));c=mix(c,V{.40f,.25f,.13f}*(.5f+up*1.2f),.55f*ss(.75f,.25f,edge));
            c=mix(c,V{.050f,.010f,.009f},.75f*ss(.10f,.42f,grain)*ss(1.3f,.6f,edge)*ss(1.9f,.9f,d));}   // scabs
        const auto run=[&](float x,float top,float low,float wide){                                   // something that has run down from a place
            const float w=wide*(1+.5f*Noise::n(p.y*7+x*31,number*3.f)),at=x+.022f*Noise::n(p.y*4.5f,x*19+number);return ss(w,.35f*w,fabsf(p.x-at))*ss(top+.02f,top-.02f,p.y)*ss(low-.06f,low+.12f,p.y)*front;};
        if(l.her){                                                      // her lashes, wept down her cheeks, and her lips, wiped with the back of a hand
            float black=.62f*ss(2.3f,.9f,sqrtf(sq((a-.352f)/.16f)+sq((p.y-7.24f)/.085f)))*front;
            for(int i=0;i<8;i++){const float s=i&1?1:-1,k=rnd(hash32(number*97+i)),q=rnd(hash32(number*97+i+50));black=max(black,(.95f-.35f*k)*run(s*(.25f+.20f*k),7.22f,6.95f-.45f*q*q,.016f+.012f*q));}
            c=mix(c,V{.016f,.012f,.012f},.86f*black*(1-.25f*fine));
            const float side=number&1?1:-1,x=p.x*side;const float smear=ss(.10f,.30f,x)*ss(.66f,.30f,x)*ss(.085f,.02f,fabsf(p.y-6.565f-.12f*(x-.25f)))*(.55f+.45f*Noise::n(p.y*46,x*5));
            c=mix(c,l.stuff[0].b*.9f,clamp(.75f*smear*front*(1-lip)));
        }
        const float s=number%3==0?1:-1;float blood=0;                   // from the nose, the mouth, or a cut on the brow
        const auto smear=[&](float x,float y,float wide,float tall){return ss(.20f,.75f,expf(-sq((p.x-x)/wide)-sq((p.y-y)/tall))+.30f*murk(p*8.f+off)+.22f*Noise::n(p.x*9+number,p.y*34))*front;};
        const auto runs=[&](float x,float wide,float top,float low,int n,int of){float o=0;for(int i=0;i<n;i++){const auto any=[&](int k){return rnd(hash32(number*331+of*17+i*5+k));};
            o=max(o,run(x+wide*(2*any(0)-1),top,mix(top,low,.35f+.65f*any(1)),.012f+.022f*sq(any(2))));}return o;};
        if(number%2==0)blood=max({run(s*.075f,6.90f,6.60f,.040f),smear(s*.13f,6.50f,.17f,.11f),runs(s*.13f,.15f,6.50f,5.85f,6,1)});
        else blood=max({smear(-s*.24f,6.50f,.13f,.12f),runs(-s*.23f,.10f,6.52f,5.9f,4,2),smear(s*.58f,7.78f,.11f,.09f),runs(s*.58f,.09f,7.76f,6.7f,5,3)});
        c=mix(c,mix(V{.105f,.008f,.006f},V{.040f,.005f,.004f},.5f+.5f*murk(p*13.f)),.94f*blood);
        const float dirt=ss(.05f,.55f,murk(p*1.6f+off+V{8,3,1})+.25f*murk(p*6.f)+.25f*ss(7.0f,6.0f,p.y));
        c=mix(c,c*V{.50f,.43f,.36f}+V{.008f,.006f,.004f},.60f*dirt*(1-.7f*blood));return mix(pale(sound),c,ss(5.55f,6.15f,p.y));                      // and at the neck it is as the skin of the body
    }
    V paint(const Look& l,V p,V c,float fine)const{
        const Material &face=l.stuff[0],&hair=l.stuff[2];const float a=fabsf(p.x),bright=luma(tone);
        const float brow=ss(.02f,.07f,a-.06f)*ss(.86f,.80f,a)*ss(7.36f,7.42f,p.y)*ss(7.70f,7.60f,p.y)*ss(.1f,.2f,p.z),old=gone(c);float bald=max(old,ss(-.36f,-.14f,grows(p,l.her))*ss(.38f,.62f,a));  // and what is left of its edge in the map
        const float t=clamp((a-.12f)/.60f),arch=7.500f+.040f*ss(0,.62f,t)-.060f*ss(.60f,1.f,t),thick=.034f*(1-.62f*ss(.35f,1.f,t));  // hers are plucked to an arch
        const float kept=ss(thick+.014f,thick-.006f,fabsf(p.y-arch)+.007f*Noise::n(a*60-p.y*80,p.y*40))*brow;
        const float grain=.5f*Noise::n(p.x*60,p.y*60+17*p.z)+.5f*Noise::n(p.x*23+9,p.y*23-7*p.z);
        const V skin=tone*(1+.07f*grain);
        c=mix(c,V{1.25f,.95f,.78f}*luma(c),ss(.42f,.16f,luma(c)/bright));     // the darkest hairs in it are green
        c=mix(c,skin,(l.her?max(bald,.95f*brow*(1-kept)):bald)*(1-(l.her?kept:brow)));                          // his own hair goes
        c=mix(c,tone*(luma(c)/bright*.92f+.08f),.62f*ss(2.4f,1.5f,sqrtf(sq((a-.352f)/.17f)+sq((p.y-7.32f)/.10f)))*ss(.05f,.2f,p.z)*(1-old));   // his lids are inflamed in the map
        // The skin itself: an even light in place of the shadows that are painted into the map; hers is smoother.
        const float y=max(luma(c)/bright,.02f),even=l.her?.50f:.28f;c=c*powf(y,-even);c=mix(c,tone*(luma(c)/bright),l.her?.45f:.12f);
        c=mix(c,tone,.85f*ss(6.0f,5.55f,p.y));
        if(!l.her){
            c=mix(c,(hair.a*.9f+V{.008f,.005f,.004f})/light,.72f*brow*old);
            const float beard=ss(6.98f,6.62f,p.y+.10f*Noise::n(p.x*3,p.z*3)-.42f*ss(.45f,.85f,a))*ss(6.05f,6.30f,p.y)*ss(-.45f,-.10f,p.z)*(1-.9f*ss(.36f,.28f,a)*ss(6.48f,6.52f,p.y)*ss(6.67f,6.63f,p.y));
            c=mix(c,c*V{.50f,.55f,.62f},face.scale*beard*(.72f+.28f*fine));
        }
        const float look=l.her?face.scale:0;
        if(look>0){
            // A pencil over her own brows, a line along the lashes that runs out in a wing, a little rouge, and red lips with a full bow.
            c=mix(c,(hair.a*.7f+V{.016f,.010f,.007f})/light,kept*(.55f+.42f*old));
            const float ex=(a-.352f)/.160f,ey=(p.y-7.297f)/.074f,ring=sqrtf(ex*ex+ey*ey),up=ss(-.15f,.25f,ey);
            const float shade=ss(2.6f,1.0f,ring)*up*ss(.1f,.2f,p.z);c=mix(c,c*V{.62f,.52f,.52f},.50f*look*shade);
            const float liner=ss(1.22f+.10f*ss(.2f,1.f,ex),1.06f,ring)*up;c=mix(c,V{.014f,.010f,.009f},look*.88f*liner*ss(.1f,.2f,p.z));
            const float cheek=expf(-sq((a-.60f)/.20f)-sq((p.y-6.99f-.18f*(a-.6f))/.15f))*ss(-.1f,.15f,p.z);c=mix(c,c*V{1.05f,.70f,.70f},.45f*look*cheek);
        }
        const float m=clamp(1-sq(a/.300f)),bow=.018f*expf(-sq(a/.045f))-.010f*expf(-sq((a-.085f)/.05f));
        const float top=6.578f+.082f*powf(m,.75f)-bow,low=6.578f-.098f*powf(clamp(1-sq(a/.265f)),.70f);
        const float lip=ss(top+.010f,top-.008f,p.y)*ss(low-.010f,low+.008f,p.y)*ss(.305f,.285f,a)*ss(.2f,.3f,p.z),seam=expf(-sq((p.y-6.578f)/.010f))*ss(.30f,.25f,a);
        V o=calm(c)*face.a*light;
        if(l.her)o=mix(o,face.b*(.85f+.25f*fine)*(1-.72f*seam),look*lip);else o=mix(o,o*mix(V{1,1,1},face.b*2.2f,.5f),.6f*lip);
        if(l.spliced)o=spoil(l,p,o,fine,lip);
        // Where the hair grows the skin is dark with it.
        const float root=ss(.0f,.20f,grows(p,l.her)+.05f*Noise::n(p.x*31+p.z*20,p.y*31))*ss(.90f,.86f,p.y>7.5f||p.z<-.72f?0:a)*(l.spliced?1-bared(ruin(l.face-Closet::LOOKS),l.face-Closet::LOOKS,p):1);
        return mix(o,hair.a*.55f,.92f*root);
    }
    // Painting one takes seconds, so it is done for whoever is seen.
    void need(int number)const{std::call_once(once[number],[&]{bake(number);});}
    void bake(int number)const{
        const Look& l=closet().looks[number];const auto& d=Jack::Rig::diffuse();const auto& r=Jack::rig();auto& m=map[number];
        m.assign(d.rgb.begin()+size_t(N)*N*3,d.rgb.begin()+size_t(2)*N*N*3);
        for(unsigned f=0;f<r.triangles;f++)if(r.flags[f]&Jack::Rig::HEAD){
            V p[3];P t[3];for(int i=0;i<3;i++){const auto& v=r.vertices[r.faces[f][i]];p[i]={v.p[0]*.001f,v.p[1]*.001f,v.p[2]*.001f};t[i]=d.uv[r.faces[f][i]]*N;}
            const P e=t[1]-t[0],g=t[2]-t[0];const float area=e.x*g.y-e.y*g.x;if(fabsf(area)<1e-3f)continue;
            const float edge=1.5f*(len(e)+len(g))/fabsf(area);          // a texel and a half over the edge of each piece
            const int x0=max(0,int(min({t[0].x,t[1].x,t[2].x}))-2),x1=min(N-1,int(max({t[0].x,t[1].x,t[2].x}))+2),y0=max(0,int(min({t[0].y,t[1].y,t[2].y}))-2),y1=min(N-1,int(max({t[0].y,t[1].y,t[2].y}))+2);
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                const P q=P{x+.5f,y+.5f}-t[0];const float u=(q.x*g.y-q.y*g.x)/area,v=(e.x*q.y-e.y*q.x)/area;
                const float over=min({u,v,1-u-v});if(over<-min(edge,.5f))continue;
                const size_t k=(size_t(y)*N+x)*3;const uint8_t* s=&d.rgb[size_t(N)*N*3+k];
                if(over<0&&(m[k]!=s[0]||m[k+1]!=s[1]||m[k+2]!=s[2]))continue;                 // that is somebody else's
                const V c=paint(l,p[0]+(p[1]-p[0])*u+(p[2]-p[0])*v,{d.linear[s[0]],d.linear[s[1]],d.linear[s[2]]},Noise::n(x*.35f,y*.35f));
                const float o[3]={c.x,c.y,c.z};for(int i=0;i<3;i++)m[k+i]=uint8_t(255*sqrtf(clamp(o[i]))+.5f);}
        }
    }
    // Skin is not as red as the map has it.
    static V calm(V c){return mix(c,V{1.12f,.97f,.88f}*luma(c),.30f);}
    V sample(int number,P t,float px)const{                            // `px`: the size of a pixel there, so that it does not crawl
        need(number);const auto& m=map[number];const float x=(t.x-floorf(t.x))*4*N-.5f,y=(t.y-2)*N-.5f;
        const auto one=[&](float x,float y){const int i=int(floorf(x)),j=int(floorf(y));const float u=x-i,v=y-j;
            const auto at=[&](int a,int b){const uint8_t* p=&m[(size_t(b&(N-1))*N+(a&(N-1)))*3];return V{sq(p[0]/255.f),sq(p[1]/255.f),sq(p[2]/255.f)};};
            return mix(mix(at(i,j),at(i+1,j),u),mix(at(i,j+1),at(i+1,j+1),u),v);};
        const int k=std::clamp(int(ceilf(px/Jack::Rig::Diffuse::HEAD_TEXEL)),1,12);if(k==1)return one(x,y);
        V s;for(int b=0;b<k;b++)for(int a=0;a<k;a++)s+=one(x+a-.5f*(k-1),y+b-.5f*(k-1));return s/float(k*k);
    }
};
inline const Faces& faces(){static const Faces f;return f;}

// ---- Everything ----------------------------------------------------------------------------------------------------

inline bool worn(uint32_t id){return (id>>24)==(ID>>24);}
// Whether light that goes in at the one can come out at the other.
inline bool kin(uint32_t a,uint32_t b){
    a&=0xff00ffff;b&=0xff00ffff;if((a^b)>>8)return false;                // how dirty they are does not count
    if(a==b)return true;
    const auto& s=look(int(a>>8&255)).stuff;const auto flesh=[&](uint32_t i){const int k=s[i&255].kind;return k==FACE||k==HAND||k==BARE;};return flesh(a)&&flesh(b);}
// `d` goes from the eye to the place, and `px` is how large a pixel is there, in units.
inline Stuff made(const Mesh::Skin& k,const Mesh::Face& f,float u,float v,V d,float px){
    const int number=k.id>>8&255;const Look& l=look(number);const Material& m=l.stuff[k.id&255];const float paint=(k.id>>16&255)/255.f;
    Stuff s;s.n=norm(k.n[0]*(1-u-v)+k.n[1]*u+k.n[2]*v);const bool behind=dot(cross(f.e,f.f),d)>0;if(behind)s.n=s.n*-1;
    if(dot(s.n,d)>-.02f)s.n=norm(s.n-d*(dot(s.n,d)+.02f));
    const V smooth=s.n;
    const P q=k.uv[0]*(1-u-v)+k.uv[1]*u+k.uv[2]*v,e=k.uv[1]-k.uv[0],g=k.uv[2]-k.uv[0];
    const float det=e.x*g.y-e.y*g.x;V T=fabsf(det)>1e-12f?(f.e*g.y-f.f*e.y)*(1/det):f.e,B=fabsf(det)>1e-12f?(f.f*e.x-f.e*g.x)*(1/det):f.f;
    px/=max(.25f,fabsf(dot(s.n,d)));
    const auto fade=[&](float size){return ss(size*.9f,size*.35f,px);}; // a pattern goes before it is finer than the picture
    const auto nap=[&](float size){return Noise::n(q.x/size+.37f*number,q.y/size)*fade(size*2);};
    const auto bump=[&](float x,float y){T=norm(T-s.n*dot(T,s.n));B=norm(B-s.n*dot(B,s.n));s.n=norm(s.n+T*x+B*y);if(dot(s.n,d)>-.02f)s.n=norm(s.n-d*(dot(s.n,d)+.02f));};
    // Photographed cloth. `deep`: how much of its relief; `size`: larger or smaller than it is. Each garment is cut from another part of the bolt.
    const auto cut=[&](Scan::Id id,float deep=1,float size=1){
        const Scan::Tile& t=Scan::tile(id);const float from=.618f*float(((k.id&0xff00ffff)*2654435761u)>>20);const Scan::Thread h=t(P{q.x/size+from,q.y/size-from*.7f},px/size);
        s.rough=clamp(sqrtf(sq(t.rough)+deep*deep*h.spread),.05f,1.f);if(deep>0)bump(-h.x*deep,-h.y*deep);return h;};
    const V a=m.a;s.ink=a;const float cloud=Noise::n(q.x*.9f+3,q.y*.9f);
    s.mirror={.025f,.025f,.025f};
    switch(m.kind){
    case WOOL:{const auto h=cut(m.scale>1.5f?Scan::GABARDINE:Scan::HERRINGBONE);s.ink=a*(m.scale>1.5f?h.light:powf(h.light,.8f))*(1+.03f*cloud);s.fuzz=.7f;break;}
    case TWEED:{const auto h=cut(Scan::HERRINGBONE);s.ink=mix(a,m.b,ss(.05f,.85f,h.tone));s.fuzz=.7f;break;}
    case CORD:{                                                         // the pile stands up in wales, and drinks the light between them
        const auto h=cut(Scan::CORDUROY,1.3f);s.ink=a*h.light*(1+.06f*cloud);s.fuzz=1.8f;s.mirror={.02f,.02f,.02f};break;}
    case COTTON:{const auto h=cut(Scan::POPLIN,1.2f);s.ink=a*h.light;s.fuzz=.3f;s.through=.16f;break;}
    case GINGHAM:{const auto h=cut(Scan::CHECKS,.9f,m.scale/.16f);s.ink=mix(a,m.b,h.tone);s.fuzz=.3f;s.through=.16f;break;}
    case DOTS:{                                                         // spots in quincunx, printed on poplin
        const float w=m.scale;const P c=q/w;const int row=int(roundf(c.y*1.1547f));const P o{c.x+(row&1?.5f:0),c.y-row/1.1547f};const float r=sqrtf(sq(far(T*(o.x-roundf(o.x))+B*o.y,{}))),e=max(px/w,.012f);   // round on her, however the cloth is drawn
        const float ragged=.012f*Noise::n(q.x*70,q.y*70)*fade(.03f);const auto h=cut(Scan::POPLIN,1.2f);
        s.ink=mix(a,m.b,mix(.13f,ss(.205f+e,.205f-e,r+ragged),fade(w*1.6f)))*h.light;s.fuzz=.3f;s.through=.16f;break;}
    case DENIM:{                                                        // white under blue in a slant, worn where it is rubbed
        const auto h=cut(m.scale>1.5f?Scan::CHAMBRAY:Scan::DENIMS,1.1f);const float worn=.10f*cloud+.07f*Noise::n(q.x*3.1f,q.y*2.3f)+.05f*nap(.11f);
        s.ink=mix(a,m.b,clamp(h.tone*.95f+worn-.02f));s.fuzz=.35f;break;}
    case KNIT:{const auto h=m.scale<.8f?cut(Scan::JERSEY,1.2f):cut(Scan::KNITTED,.9f,.8f);s.ink=a*(m.scale<.8f?h.light:powf(h.light,.45f));s.fuzz=.9f;break;}
    case FELT:{const auto h=cut(Scan::FELTED,1.3f);s.ink=a*h.light*(1+.04f*cloud);s.fuzz=1.2f;s.mirror={.015f,.015f,.015f};break;}
    case TERRY:{const auto h=cut(Scan::TERRYCLOTH,1);s.ink=a*powf(h.light,.6f);s.fuzz=.8f;break;}
    case LACE:{const auto h=cut(Scan::POPLIN,1);const float on=fade(.10f),r=len(q);bump(.20f*on*sinf(TAU*atan2f(q.x,q.y)*30),.10f*on*sinf(TAU*r/.10f));s.ink=a*h.light;s.fuzz=.4f;s.through=.32f;break;}
    case SATIN:{                                                        // floats of silk: a broad shine across them, and a tie's stripes if it has a second colour
        const float stripe=(q.x+q.y)/(.17f*m.scale);if(far(a,m.b)>.01f){const float t=stripe-floorf(stripe);s.ink=mix(a,m.b,ss(.72f,.75f,t)*ss(.95f,.92f,t));}
        const auto h=cut(Scan::CREPE,1.1f);s.along=norm(B-s.n*dot(B,s.n));s.stretch=.45f;s.rough=clamp(s.rough*.84f,.34f,.6f);const float rich=max({s.ink.x,s.ink.y,s.ink.z,.02f});
        s.mirror=V{.022f,.022f,.022f}+s.ink/rich*(.09f+.12f*rich);s.ink=s.ink*(.85f*h.light);s.fuzz=.3f;break;}
    case LEATHER:{const auto h=cut(Scan::HIDE,.8f,.8f);s.ink=a*powf(h.light,.8f);s.rough=clamp(s.rough*.62f+.10f*(h.tone-.4f),.28f,.7f);s.mirror={.045f,.045f,.045f};break;}
    case POLISH:{const auto h=cut(Scan::CALF,.55f,.6f);s.ink=a*h.light*(1+.10f*nap(.4f));s.rough=.21f+.05f*Noise::n(q.x*5,q.y*4);s.mirror={.05f,.05f,.05f};break;}
    case RUBBER:s.ink=a;s.rough=.38f;s.mirror={.045f,.045f,.045f};break;
    case METAL:s.ink=a*.12f;s.mirror=a;s.rough=.24f+.05f*nap(.03f);break;
    case PEARL:{const float g=1+dot(s.n,d);s.ink=a*.86f;s.rough=.20f;s.mirror=V{.10f,.095f,.10f}+V{.05f,-.01f,.04f}*sinf(6*g);break;}
    case JEWEL:s.ink=a*.6f;s.rough=.09f;s.mirror={.12f,.12f,.12f};break;
    case DIAL:s.rough=.12f;break;
    case BARE:case NYLON:{
        const float even=ss(2.2f,1.4f,sqrtf(max(dot(T,T),dot(B,B))));          // where the pattern is drawn out it is left away
        const V tone=Faces::calm(faces().tone)*l.stuff[0].a*faces().light;auto h=cut(Scan::CALF,.5f*even,.32f);h.light=mix(1.f,h.light,.7f*even);   // skin is a hide too, of a finer grain
        s.ink=(l.spliced?Faces::pale(tone):tone)*(1+.4f*(h.light-1))*(1+.05f*nap(.11f)+.05f*cloud);if(l.her)s.ink=mix(s.ink,V{1,1,1}*luma(s.ink)*1.1f,.10f);s.free=SKIN;s.oil=.12f;s.gloss=.34f;s.rough=.52f;s.mirror={.028f,.028f,.028f};
        if(m.kind==NYLON){const float g=1+dot(s.n,d);s.ink=mix(s.ink*V{.80f,.70f,.62f},m.b,.18f+.55f*g*g);s.rough=.40f;s.free=SKIN*.6f;s.oil=0;s.mirror={.045f,.045f,.045f};s.fuzz=.4f;}
        break;}
    case FACE:{
        const auto at=[&](P t){return faces().sample(l.face,t,px);};s.ink=at(q);const float y=luma(s.ink),w=ss(.006f,.0025f,px);
        if(w>0){                                                        // pores and creases, out of the light and dark of the map
            const float st=1.f/Faces::N;const float x=luma(at({q.x+st*.25f,q.y}))-luma(at({q.x-st*.25f,q.y})),z=luma(at({q.x,q.y+st}))-luma(at({q.x,q.y-st}));
            T=norm(T-s.n*dot(T,s.n));B=norm(B-s.n*dot(B,s.n));s.n=norm(s.n-(T*clamp(x/max(y,.02f),-.5f,.5f)+B*clamp(z/max(y,.02f),-.5f,.5f))*(.55f*w));}
        {const auto h=cut(Scan::CALF,.55f,.30f);s.ink=s.ink*(1+.35f*(h.light-1));}
        s.free=SKIN;s.oil=.15f;s.gloss=.30f;s.rough=.50f;s.mirror={.028f,.028f,.028f};
        if(l.her&&m.scale>.5f&&far(s.ink/luma(s.ink),m.b/luma(m.b))<.55f){s.rough=.27f;s.oil=0;s.mirror={.045f,.045f,.045f};}         // lipstick
        break;}
    case HAND:{                                                         // the skin of the arms, with the light and dark of the hand and its blood
        s.free=SKIN;s.oil=.10f;s.gloss=.34f;s.rough=.55f;s.mirror={.028f,.028f,.028f};
        const auto& h=hands();const V c=h.sample(q);const float st=.75f/h.texels,w=ss(.012f,.004f,px)*(l.her?.8f:1.3f);
        if(w>0&&det*det>1e-24f){                                        // the creases over the joints and the lines of the palm
            const float x=h.sample({q.x+st,q.y}).x-h.sample({q.x-st,q.y}).x,y=h.sample({q.x,q.y+st}).x-h.sample({q.x,q.y-st}).x;
            T=norm(T-s.n*dot(T,s.n));B=norm(B-s.n*dot(B,s.n));s.n=norm(s.n-(T*clamp(x,-.4f,.4f)+B*clamp(y,-.4f,.4f))*(w*(1-c.z)));}
        const auto grain=[&](float size){return Noise::n(q.x/size+.37f*number,q.y/size);};
        V tone=Faces::calm(faces().tone)*m.a*faces().light;const V flesh=(l.her?mix(tone,V{1,1,1}*luma(tone)*1.1f,.10f):tone)*mix(V{1,1,1},V{1.10f,.86f,.82f},c.y);
        s.ink=(l.spliced?Faces::pale(flesh):flesh)*(l.her?c.x:powf(max(c.x,.05f),1.4f))*(1+.04f*grain(.021f)+.03f*grain(.006f)*fade(.02f));
        if(c.z>0){                                                      // a nail is horn over blood, and white where it is free; hers are done in the colour of her lips
            const float done=l.her?ss(.6f,.95f,m.scale):0;const V bare=mix(tone*V{1.06f,.88f,.86f},V{.62f,.56f,.50f},ss(1.05f,1.35f,c.x)*(l.her?1:.35f));
            s.ink=mix(s.ink,mix(bare,m.b*.9f,done),c.z);s.rough=mix(s.rough,mix(l.her?.26f:.36f,.10f,done),c.z);s.oil*=1-c.z;s.mirror=mix(s.mirror,V{.045f,.045f,.045f},c.z);s.free=mix(s.free,SKIN*.35f,c.z*done);}
        break;}
    case EYE:{                                                          // white, wet, and an iris that lies deep behind clear water
        s.rough=.05f;s.mirror={.025f,.025f,.025f};                      // the film of tears: water, n = 1.376 on the cornea
        const float rim=len(q);const P mid=(k.uv[0]+k.uv[1]+k.uv[2])/3.f;const float far_=len(mid);
        if(far_>.24f){s.ink={.40f,.17f,.14f};s.free=SKIN;s.rough=.17f;break;}                    // the wet edge of the lid
        // The frame of the eye, out of the slope that its surface has there: ahead is where it looks.
        const float slope=(Eye::high(far_+.001f)-Eye::high(max(0.f,far_-.001f)))/(far_>.001f?.002f:.001f+far_),sx=slope*mid.x/max(far_,1e-5f),sy=slope*mid.y/max(far_,1e-5f);
        const float size=sqrtf(dot(T,T)/(1+sx*sx));T=T/size;B=B/size;V Z=cross(T,B);if(dot(Z,s.n)<0)Z=Z*-1.f;Z=norm(Z+T*sx+B*sy);const V X=T-Z*sx,Y=B-Z*sy;
        // Snell: light bends on its way in, and the iris is three millimetres behind the top of the cornea.
        const float c0=-dot(d,s.n),inner=1/1.336f,root=sqrtf(max(0.f,1-inner*inner*(1-c0*c0)));const V in=d*inner+s.n*(inner*c0-root);
        const float dome=max(0.f,.031f-Eye::CORNEA+sqrtf(max(0.f,sq(Eye::CORNEA)-rim*rim))),away=max(.25f,-dot(in,Z));const P i{q.x+dot(in,X)*dome/away,q.y+dot(in,Y)*dome/away};
        // The iris is a muscle: its fibres run from the pupil to the rim, however wide that is, and when it is drawn back it lies in folds.
        constexpr float R=Eye::IRIS;const float hole=pupil(k.id),r=len(i),w=atan2f(i.y,i.x),f=clamp((r-hole)/(R-hole)),back=ss(.018f,.036f,hole);
        const float wave=w+.10f*Noise::n(w*4,f*3),fibre=.5f+.5f*Noise::n(wave*11+40,f*1.3f)+.40f*Noise::n(wave*31+7,f*2.2f),crypt=ss(.25f,.7f,Noise::n(w*5+3,f*3.2f))*ss(.95f,.7f,f);
        const float collar=ss(.40f,.24f,f+.10f*Noise::n(w*9,2)),folds=.16f*back*sinf(TAU*(f*4.5f+.25f*Noise::n(w*3,5)))*ss(.35f,.6f,f)*ss(1.f,.85f,f);   // the ring round the pupil is of another colour
        V c=mix(a*(.40f+1.0f*fibre),mix(a,V{.62f,.34f,.13f}*(luma(a)*1.6f+.012f),.55f)*(.50f+.8f*fibre),collar)*(1-.45f*crypt*(1-collar))*(1+folds);
        c=c*mix(1.f,.16f,ss(.80f,1.f,r/R));c=mix(c,V{.0025f,.0025f,.003f},ss(hole+.0012f,hole-.0012f,r+.0006f*Noise::n(w*20,1)));
        const float side=fabsf(q.x),vein=(l.spliced?1.9f:1.f)*ss(l.spliced?.40f:.55f,.95f,1-fabsf(Noise::n(q.x*19+7*(q.x>0),q.y*42+3*Noise::n(q.x*24,q.y*24))))*ss(.075f,.15f,side)*fade(.012f);
        const V white=mix(l.spliced?V{.42f,.34f,.25f}:V{.48f,.435f,.405f},l.spliced?V{.40f,.10f,.075f}:V{.46f,.27f,.23f},min(1.f,.55f*ss(.11f,.175f,side)+.30f*vein+(l.spliced?.25f*ss(.05f,.16f,side):0)));
        const float out=ss(.0560f,.0650f,rim);s.ink=mix(c,white,out);
        if(out<.5f){s.flat=Z;s.lens=(X*i.x+Y*i.y)*(1/R);}else{s.flat=s.n;s.free={.034f,.026f,.022f};}
        break;}
    case SCALP:s.ink=a*.55f;s.rough=.7f;
        if(l.spliced){                                                  // bare in patches, with the stumps of what grew there
            const float gone=ss(.30f,.62f,(k.id>>20&15)/15.f+.22f*nap(.09f)),sore=(k.id>>16&15)/15.f;const V tone=Faces::pale(Faces::calm(faces().tone)*l.stuff[0].a*faces().light);
            const auto h=cut(Scan::CALF,.5f,.32f);V c=tone*mix(V{1,1,1},V{1.05f,.52f,.46f},.75f*sore)*(1+.3f*(h.light-1))*(1+.08f*cloud);c=mix(c,a*.5f,.55f*ss(.25f,.60f,Noise::n(q.x*44,q.y*44))*fade(.03f)*(1-sore));
            s.ink=mix(s.ink,c,gone);if(gone>.3f){s.free=SKIN;s.rough=.5f;s.oil=.15f;s.gloss=.30f;s.mirror={.028f,.028f,.028f};}}
        break;
    case HAIR:case LASH:{
        const float one=rnd(uint32_t(q.x)*7919+11);s.hair=true;s.along=norm(B);
        s.ink=a*(.80f+.36f*one)*(.50f+.65f*ss(0,.45f,q.y));s.glint=m.b*((.75f+.4f*one)*ss(-.02f,.30f,q.y));s.rough=.35f;break;}
    // ---- What masks and props are made of ----
    case LACQUER:{                                                      // paint and varnish on paper and glue. 1: well kept; 2: chalky, chipped and stained
        const bool old=m.scale>1.5f;const float n1=nap(.55f),n2=nap(.17f),n3=nap(.045f),mixed=ss(.38f,.62f,paint+.10f*n2+.05f*n3);
        s.ink=mix(a,m.b,mixed)*(1+.10f*n1+.06f*n2);bump(.05f*nap(.09f)+.03f*n3,.05f*Noise::n(q.y/.08f+9,q.x/.11f)*fade(.16f));
        const float crack=ss(.030f,.006f,fabsf(Noise::n(q.x/.115f+2.f*n2,q.y/.10f+7)))*ss(-.1f,.45f,Noise::n(q.x*1.3f+5,q.y*1.5f))*fade(.012f);s.ink=s.ink*(1-(old?.55f:.42f)*crack);
        if(old){
            const float grime=ss(-.25f,.75f,Noise::n(q.x*1.7f+11,q.y*1.9f)+.5f*n2+.25f*n3),chip=ss(.62f,.70f,.75f*Noise::n(q.x*2.9f+31,q.y*3.1f)+.35f*Noise::n(q.x*9,q.y*9+4)+.12f*n3);
            s.ink=mix(s.ink,m.b*.75f,.62f*grime);s.ink=mix(s.ink,V{.115f,.075f,.045f},chip);
            const float drop=.62f*Noise::n(q.x*2.3f+61,q.y*1.5f+3)+.40f*Noise::n(q.x*7+3,q.y*4.6f)+.16f*n3,blood=ss(.40f,.52f,drop),thin=ss(.18f,.46f,drop);
            s.ink=mix(s.ink,s.ink*V{.70f,.25f,.17f},.60f*thin);s.ink=mix(s.ink,V{.060f,.0065f,.005f},.88f*blood);s.rough=mix(.52f,.30f,blood);s.oil=.12f;s.gloss=.24f;s.mirror={.035f,.035f,.035f};}
        else{const float scuff=ss(.35f,.8f,Noise::n(q.x*2.1f+3,q.y*2.6f)+.4f*n3);s.rough=.42f+.18f*scuff;s.oil=.62f*(1-.7f*scuff);s.gloss=.105f+.05f*clamp(.5f+n2);s.mirror={.045f,.045f,.045f};}
        break;}
    case GILT:{                                                         // leaf on red clay, rubbed through where hands have been
        const float n1=nap(.23f),n2=nap(.06f),n3=nap(.02f),gone=ss(.46f,.62f,.55f*Noise::n(q.x*3.1f+number,q.y*2.7f)+.35f*n1+.28f*n2);
        bump(.10f*n2+.06f*n3,.10f*nap(.05f));s.mirror=mix(a*(1+.10f*n1),V{.045f,.04f,.04f},gone);s.ink=mix(a*.10f,m.b,gone);s.rough=mix(.25f+.10f*clamp(.5f+n2),.55f,gone);break;}
    case PLUME:{                                                        // barbs in a slant from the shaft; the down at its root is paler
        const float x=q.x-2*roundf(q.x/2),ax=fabsf(x),one=rnd(uint32_t(int(roundf(q.x/2)))*7919+number),slant=q.y-ax*.16f;
        const float barb=Noise::n(slant/.008f,ax*2+one*90)*fade(.012f),group=Noise::n(slant/.05f+one*31,ax*1.5f),band=ss(.15f,.6f,Noise::n(slant/.22f+one*17,1));
        s.ink=mix(a,m.b,clamp(.15f+.80f*paint+.28f*(one-.5f)-.30f*band))*(1+.22f*barb+.16f*group)*(1-.30f*ss(.30f,.45f,ax)*clamp(.5f+group));
        const float shaft=ss(.030f,.018f,ax*(1+paint));s.ink=mix(s.ink,mix(a,m.b,.8f)*1.05f,.7f*shaft);
        bump((x>0?.25f:-.25f)*(1-shaft)+.10f*barb,.35f*barb);s.along=norm(B+T*(x>0?.6f:-.6f));s.along=norm(s.along-s.n*dot(s.along,s.n));s.stretch=.5f;s.rough=.46f;s.fuzz=.8f;s.through=.24f;s.mirror={.030f,.030f,.030f};break;}
    case GLASS:{                                                        // coloured in the mass; `scale` over 1 is how strong a lens it is
        s.rough=.045f;s.mirror={.043f,.043f,.043f};s.ink=a;s.clear=1;bump(.004f*nap(.5f),.004f*nap(.4f));
        const float dirt=.10f*ss(.1f,.8f,Noise::n(q.x*3+2,q.y*3)+.4f*nap(.08f));s.clear-=dirt;s.bent=m.b*(1-.6f*dirt);s.ink=V{.09f,.085f,.07f};if(m.scale>1){s.power=m.scale;s.lens=T*q.x+B*q.y;}break;}
    case STEEL:{                                                        // `scale` under 1: plated, and kept clean
        const bool plain=m.scale>.5f;const float n1=nap(.7f),n2=nap(.16f),n3=nap(.035f),scratch=ss(.55f,.8f,Noise::n(q.x/.35f+q.y/.006f,q.y/.9f))*fade(.01f)+ss(.62f,.85f,Noise::n(q.x/.007f,q.y/.4f+q.x))*fade(.01f);
        const float rust=plain?ss(.18f,.55f,.55f*Noise::n(q.x*1.1f+3,q.y*1.4f)+.35f*n2+.20f*n3+.15f*n1):.0f,soot=plain?ss(-.2f,.7f,Noise::n(q.x*.8f+13,q.y*.7f)+.3f*n1):.15f;
        bump(.05f*n2+.05f*n3*(1+2*rust),.05f*nap(.12f));s.mirror=mix(a*(.80f-.45f*soot+.25f*scratch),V{.03f,.03f,.03f},rust);s.ink=mix(a*(.10f+.10f*soot),m.b*(.8f+.5f*n3+.4f*n2),rust);s.rough=mix((plain?.36f:.22f)+.10f*n2+.10f*soot,.80f,rust);break;}
    case PAPER:{
        const float n1=nap(.4f),n3=nap(.03f),mixed=ss(.44f,.56f,paint+.02f*n3);s.ink=mix(a,m.b,mixed)*(1+.05f*n1+.05f*n3);bump(.06f*nap(.12f),.06f*nap(.15f)+.03f*n3);
        s.ink=s.ink*mix(V{1,1,1},V{.72f,.62f,.45f},.45f*ss(.0f,.7f,Noise::n(q.x*1.2f+7,q.y*1.1f)+.3f*n1));s.rough=.58f;s.fuzz=.15f;s.through=.14f;s.mirror={.035f,.035f,.035f};break;}
    case SACK:{                                                         // jute: no two threads are alike
        const float w=.052f*m.scale,x=q.x/w+.35f*Noise::n(q.x*2,q.y*3),y=q.y/w+.35f*Noise::n(q.x*3+9,q.y*2);const int i=int(floorf(x)),j=int(floorf(y));const float u_=x-i-.5f,v_=y-j-.5f;const bool over=(i+j)&1;
        const float on=fade(w*1.2f),wide=.36f+.10f*rnd(uint32_t(over?i*7919:j*104729)+3),across=over?u_:v_,along=over?v_:u_,round=sqrtf(max(0.f,1-sq(across/wide))),gap=ss(wide*.80f,wide*1.15f,fabsf(across))*ss(.30f,.5f,fabsf(along));
        const float ply=Noise::n((over?q.y:q.x)/.014f+across*3,over?float(i):float(j)+50)*fade(.02f);
        bump(on*(over?.9f*across/wide:.35f*sinf(along*3.1f)),on*(over?.35f*sinf(along*3.1f):.9f*across/wide));
        s.ink=mix(a,m.b,paint)*mix(1.f,(.55f+.5f*round)*(1-.75f*gap)*(1+.22f*ply),on)*(1+.12f*cloud+.10f*nap(.3f));s.fuzz=.7f;s.rough=.85f;s.through=.10f;break;}
    case WOOD:{
        const float ring=Noise::n(q.x/.09f+.6f*Noise::n(q.x*2,q.y*.5f),q.y/1.6f),pore=ss(.35f,.8f,Noise::n(q.x/.008f,q.y/.16f))*fade(.012f);
        s.ink=mix(a,m.b,ss(-.5f,.6f,ring))*(1-.35f*pore)*(1+.06f*cloud);bump(.10f*pore,0);s.rough=.45f;s.oil=.35f;s.gloss=.22f;break;}
    default:break;
    }
    if(l.spliced&&m.kind!=EYE&&m.kind!=FACE&&m.kind!=HAIR&&m.kind!=LASH&&m.kind!=SCALP){
        // What the years below have left on it: dirt that is ground in, and lies thickest at the hems and in the hollows; blood, that soaks and dries brown.
        const uint32_t h=k.id>>16&255;const bool flesh=m.kind==HAND||m.kind==BARE||m.kind==NYLON;const float dirt=h?(h&15)/15.f:flesh?.5f:.45f,blood=h?(h>>4)/15.f:m.kind==HAND?.46f:.1f;
        const auto spot=[&](float size,float a){return Noise::n(q.x/size+a+.71f*number,q.y/size+a)*fade(size*1.6f);};
        const float rough=.45f*spot(1.1f,3)+.30f*spot(.42f,7)+.18f*spot(.15f,1)+.12f*spot(.05f,5);
        const float soil=ss(.12f,.95f,dirt+.62f*rough),wet=ss(flesh?.45f:.40f,flesh?.57f:.62f,blood+(flesh?.8f:.55f)*rough);
        s.ink=mix(s.ink,s.ink*V{.38f,.32f,.245f}+V{.013f,.0095f,.0062f},soil*(flesh?.62f:.88f));s.rough=mix(s.rough,.75f,.6f*soil);s.mirror=s.mirror*(1-.6f*soil);s.oil*=1-soil;
        s.ink=mix(s.ink,(flesh?V{.085f,.0075f,.006f}:s.ink*V{.26f,.030f,.024f}+V{.022f,.0020f,.0016f})*(1+.35f*spot(.12f,9)),.95f*wet);s.rough=mix(s.rough,.36f,.7f*wet);s.fuzz*=1-.7f*max(soil,wet);s.free=s.free*(1-.8f*wet);}
    if(s.free.x>0&&m.kind!=EYE)s.flat=smooth;                            // pores are in the shine: the light from below comes out of them all alike
    if(behind&&m.kind!=HAIR&&m.kind!=LASH)s.ink=s.ink*.8f;
    return s;
}
}
