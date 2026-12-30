#pragma once
#include "wardrobe.h"
// What the people of wardrobe.h are made of: wool and satin, leather, skin with its paint, hair. A light asks `made` what
// it falls on, and `Stuff::back` how much of it goes to the eye.
namespace Wardrobe {
struct Stuff {
    V ink,mirror{.04f,.04f,.04f},n,along;                               // colour, how much shines back straight on, the normal, and the way of a thread or a hair
    float rough=.6f,fuzz=0,flesh=0,stretch=0;bool hair=false;V glint;   // the bloom of wool; light that wanders under a skin; satin; and a hair's own colour where it catches the light
    static float ggx(float c,float r){const float a=r*r,d=c*c*(a*a-1)+1;return a*a/(3.14159f*d*d);}
    // For light from `l` to the eye at `v`, with the cosine in it. A wall in full light gives 1.
    V back(V l,V v)const{
        if(hair){                                                       // Kajiya and Kay, with the second glint in the hair's own colour
            const float sl=sqrtf(max(0.f,1-sq(dot(along,l)))),facing=ss(-.35f,.55f,dot(n,l));const V h=norm(l+v);
            const auto lobe=[&](float shift,float p){const V t=norm(along+n*shift);const float c=dot(t,h);return powf(sqrtf(max(0.f,1-c*c)),p);};
            return (ink*(sl*.75f)+V{1,1,1}*(.09f*lobe(-.10f,160))+glint*(.42f*lobe(.09f,42)))*facing;
        }
        const float c=dot(n,l),e=max(.02f,dot(n,v));V o;
        if(flesh>0){                                                    // red goes farthest under the skin, so the edge of a shadow is red
            const auto wrap=[&](float w){return max(0.f,(c+w)/((1+w)*(1+w)));};
            const V soft{wrap(.42f*flesh),wrap(.16f*flesh),wrap(.09f*flesh)};o=ink*soft;
        }else o=ink*max(0.f,c);
        if(c<=0)return o;
        const V h=norm(l+v);const float ch=max(0.f,dot(n,h)),f=powf(1-max(0.f,dot(h,v)),5);
        const V F=mirror+(V{1,1,1}-mirror)*(f*(1-.8f*rough));
        float d=ggx(ch,rough);
        if(stretch>0){const float t=dot(along,h),b=dot(cross(n,along),h),x=rough*(1+stretch),y=rough*(1-.6f*stretch);const float q=sq(t/(x*x))+sq(b/(y*y))+ch*ch;d=1/(3.14159f*sq(x*y)*q*q);}
        const float k=sq(rough+1)/8,g=1/((c*(1-k)+k)*(e*(1-k)+k));
        o+=F*(min(d*g*.25f*3.14159f,60.f)*c);
        if(fuzz>0)o+=(ink*.6f+V{.02f,.02f,.02f})*(fuzz*powf(1-e,3)*c);
        return o;
    }
};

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
    vector<uint8_t> map[Closet::LOOKS];
    static float gone(V c){return ss(1.56f,1.38f,c.x/max(c.y,1e-4f));}  // hair in the map is as brown as it is red; skin is redder
    Faces(){
        const auto& r=Jack::rig();const auto& d=Jack::Rig::diffuse();float a=0,b=0;
        for(int i=0;i<int(r.count);i++){
            const auto& v=r.vertices[i];const V p{v.p[0]*.001f,v.p[1]*.001f,v.p[2]*.001f};
            if(i>=4809&&p.z>.25f&&p.y>6.8f&&p.y<7.95f&&fabsf(p.x)<.7f){const V c=d.sample(d.vertex(i,1),4);if(gone(c)<.05f){tone+=c;a++;}}
            if(i<4809&&p.y<-.7f&&p.y>-2&&fabsf(p.x)>3){palm+=d.sample(d.vertex(i,1),4);b++;}}
        tone=tone/a;palm=palm/b;light=.32f/luma(tone);
        #pragma omp parallel for schedule(dynamic)
        for(int l=0;l<Closet::LOOKS;l++)bake(l);
    }
    V paint(const Look& l,V p,V c,float fine)const{
        const Material &face=l.stuff[0],&hair=l.stuff[2];const float a=fabsf(p.x),bright=luma(tone);
        const float brow=ss(.02f,.07f,a-.06f)*ss(.86f,.80f,a)*ss(7.36f,7.42f,p.y)*ss(7.84f,7.76f,p.y)*ss(.1f,.2f,p.z),old=gone(c),bald=max(old,ss(-.36f,-.14f,grows(p,l.her))*ss(.38f,.62f,a));  // and what is left of its edge in the map
        const float grain=.5f*Noise::n(p.x*60,p.y*60+17*p.z)+.5f*Noise::n(p.x*23+9,p.y*23-7*p.z);
        const V skin=tone*(1+.07f*grain);
        c=mix(c,skin,bald*(1-(l.her?0:brow)));                          // his own hair goes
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
            // Brows drawn in an arch, a line along the lashes that runs out in a wing, a little rouge, and red lips with a full bow.
            const float t=clamp((a-.13f)/.62f),arch=7.570f+.080f*ss(0,.62f,t)-.095f*ss(.58f,1.f,t),thick=.034f*(1-.75f*t)*ss(0,.07f,t);
            const float drawn=ss(thick+.014f,thick-.008f,fabsf(p.y-arch))*ss(1.02f,.96f,t)*ss(.095f,.14f,a)*ss(.1f,.2f,p.z);
            c=mix(c,(hair.a*.5f+V{.012f,.007f,.005f})/light,drawn*(.74f+.20f*fine));
            const float ex=(a-.352f)/.235f,ey=(p.y-7.315f)/.115f,ring=sqrtf(ex*ex+ey*ey),up=ss(-.25f,.25f,ey);
            const float shade=ss(2.3f,1.0f,ring)*up*ss(.1f,.2f,p.z);c=mix(c,c*V{.66f,.58f,.60f},.40f*look*shade);
            c=mix(c,V{.012f,.009f,.008f},look*(ss(1.30f,1.05f,ring)*up*.92f+ss(1.12f,1.0f,ring)*(1-up)*.35f)*ss(.1f,.2f,p.z));
            const float cheek=expf(-sq((a-.60f)/.20f)-sq((p.y-6.99f-.18f*(a-.6f))/.15f))*ss(-.1f,.15f,p.z);c=mix(c,c*V{1.05f,.70f,.70f},.45f*look*cheek);
        }
        const float m=clamp(1-sq(a/.300f)),bow=.018f*expf(-sq(a/.045f))-.010f*expf(-sq((a-.085f)/.05f));
        const float top=6.578f+.082f*powf(m,.75f)-bow,low=6.578f-.098f*powf(clamp(1-sq(a/.265f)),.70f);
        const float lip=ss(top+.010f,top-.008f,p.y)*ss(low-.010f,low+.008f,p.y)*ss(.305f,.285f,a)*ss(.2f,.3f,p.z),seam=expf(-sq((p.y-6.578f)/.010f))*ss(.30f,.25f,a);
        V o=calm(c)*face.a*light;
        if(l.her)o=mix(o,face.b*(.85f+.25f*fine)*(1-.72f*seam),look*lip);else o=mix(o,o*mix(V{1,1,1},face.b*2.2f,.5f),.6f*lip);
        // Where the hair grows the skin is dark with it.
        const float root=ss(.0f,.20f,grows(p,l.her)+.05f*Noise::n(p.x*31+p.z*20,p.y*31))*ss(.90f,.86f,p.y>7.5f||p.z<-.72f?0:a);
        return mix(o,hair.a*.55f,.92f*root);
    }
    void bake(int number){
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
        const auto& m=map[number];const float x=(t.x-floorf(t.x))*4*N-.5f,y=(t.y-2)*N-.5f;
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
// `d` goes from the eye to the place, and `px` is how large a pixel is there, in units.
inline Stuff made(const Mesh::Skin& k,const Mesh::Face& f,float u,float v,V d,float px){
    const int number=k.id>>8&255;const Look& l=closet().looks[number];const Material& m=l.stuff[k.id&255];
    Stuff s;s.n=norm(k.n[0]*(1-u-v)+k.n[1]*u+k.n[2]*v);const bool behind=dot(cross(f.e,f.f),d)>0;if(behind)s.n=s.n*-1;
    if(dot(s.n,d)>-.02f)s.n=norm(s.n-d*(dot(s.n,d)+.02f));
    const P q=k.uv[0]*(1-u-v)+k.uv[1]*u+k.uv[2]*v,e=k.uv[1]-k.uv[0],g=k.uv[2]-k.uv[0];
    const float det=e.x*g.y-e.y*g.x;V T=fabsf(det)>1e-12f?(f.e*g.y-f.f*e.y)*(1/det):f.e,B=fabsf(det)>1e-12f?(f.f*e.x-f.e*g.x)*(1/det):f.f;
    px/=max(.25f,fabsf(dot(s.n,d)));
    const auto fade=[&](float size){return ss(size*.9f,size*.35f,px);}; // a pattern goes before it is finer than the picture
    const auto nap=[&](float size){return Noise::n(q.x/size+.37f*number,q.y/size)*fade(size*2);};
    const auto bump=[&](float x,float y){T=norm(T-s.n*dot(T,s.n));B=norm(B-s.n*dot(B,s.n));s.n=norm(s.n+T*x+B*y);if(dot(s.n,d)>-.02f)s.n=norm(s.n-d*(dot(s.n,d)+.02f));};
    // The threads of a plain weave, over and under.
    const auto weave=[&](float size,float deep){const float w=fade(size);if(w<=0)return 0.f;const float a=TAU*q.x/size,b=TAU*q.y/size;bump(deep*w*cosf(a)*(sinf(b)>0),deep*w*cosf(b)*(sinf(a)>0));return w*(.5f*sinf(a)*sinf(b));};
    const V a=m.a;s.ink=a;const float slub=.5f*nap(.050f)+.5f*nap(.013f),cloud=Noise::n(q.x*.9f+3,q.y*.9f);
    switch(m.kind){
    case WOOL:{                                                         // flannel: a melange of threads under a nap
        s.ink=mix(a,m.b,clamp(.35f+.40f*nap(.012f)+.22f*nap(.028f)));s.ink=s.ink*(1+.035f*cloud);weave(.012f,.20f);bump(.05f*nap(.03f),.05f*nap(.024f));s.rough=.85f;s.mirror={.02f,.02f,.02f};s.fuzz=1.1f;break;}
    case TWEED:{                                                        // herringbone
        const float w=m.scale,c=q.x/w,side=(int(floorf(c))&1)?1.f:-1.f,t=q.y/(w*.42f)+side*(c-floorf(c))*1.2f,z=.5f+.5f*sinf(TAU*t),on=fade(w*.42f);
        s.ink=mix(a,m.b,mix(.42f,ss(.30f,.70f,z+.25f*nap(.018f)),on*.75f));s.ink=s.ink*(1+.10f*slub);bump(.10f*on*side*cosf(TAU*t),.10f*on*cosf(TAU*t));s.rough=.9f;s.mirror={.02f,.02f,.02f};s.fuzz=1.0f;break;}
    case COTTON:s.ink=a*(1+.05f*slub+.03f*weave(.0085f,.18f));s.rough=.72f;s.mirror={.03f,.03f,.03f};s.fuzz=.35f;break;
    case GINGHAM:{
        const auto half=[&](float x){x=x/m.scale;const float t=fabsf(x-2*floorf(x/2)-1),w=max(px/m.scale,.03f);return mix(.5f,ss(.5f-w,.5f+w,t),fade(m.scale*3));};
        const float x=half(q.x),y=half(q.y);s.ink=mix(m.b,a,.5f*(x+y))*(1+.05f*slub);weave(.0085f,.18f);s.rough=.74f;s.mirror={.03f,.03f,.03f};s.fuzz=.35f;break;}
    case DOTS:{                                                         // spots in quincunx
        const float w=m.scale;const P c=q/w;const int row=int(roundf(c.y*1.1547f));const P o{c.x+(row&1?.5f:0),c.y-row/1.1547f};const float r=sqrtf(sq(far(T*(o.x-roundf(o.x))+B*o.y,{}))),e=max(px/w,.02f);   // round on her, however the cloth is drawn
        
        s.ink=mix(a,m.b,mix(.13f,ss(.205f+e,.205f-e,r),fade(w*1.6f)))*(1+.05f*slub);weave(.0085f,.15f);s.rough=.62f;s.mirror={.035f,.035f,.035f};s.fuzz=.3f;break;}
    case DENIM:{                                                        // white under blue in a slant, worn where it is rubbed
        const float t=sinf(TAU*(q.x+q.y)/.017f),w=fade(.017f),old=clamp(.24f+.09f*cloud+.07f*nap(.30f)+.07f*Noise::n(q.x*34,q.y*2.2f)*fade(.06f)+.10f*nap(.03f));
        s.ink=mix(a,m.b,clamp(old+w*.28f*max(0.f,t)));bump(.16f*w*cosf(TAU*(q.x+q.y)/.017f),.16f*w*cosf(TAU*(q.x+q.y)/.017f));s.rough=.82f;s.mirror={.025f,.025f,.025f};s.fuzz=.4f;break;}
    case KNIT:{                                                         // stitches lie in columns like plaits
        const float w=.034f*m.scale,c=q.x/w,x=(c-floorf(c))*2-1,y=q.y/(w*.72f)+.45f*fabsf(x),z=sinf(TAU*y),on=fade(w);
        s.ink=a*(1-on*.30f*(1-ss(0,.5f,1-fabsf(x)))-on*.14f*(z<0?-z:0)+.05f*slub);bump(on*.45f*x,on*.30f*cosf(TAU*y));s.rough=.88f;s.mirror={.02f,.02f,.02f};s.fuzz=.9f;break;}
    case FELT:s.ink=a*(1+.12f*nap(.02f)+.10f*nap(.06f)+.05f*cloud);bump(.10f*nap(.012f),.10f*nap(.015f));s.rough=.95f;s.mirror={.015f,.015f,.015f};s.fuzz=1.3f;break;
    case TERRY:s.ink=a*(1+.10f*nap(.02f));{const float on=fade(.05f);bump(.30f*on*sinf(TAU*q.x/.045f),.12f*nap(.02f));}s.rough=.9f;s.mirror={.02f,.02f,.02f};s.fuzz=.8f;break;
    case LACE:{const float on=fade(.10f),r=len(q);bump(.20f*on*sinf(TAU*atan2f(q.x,q.y)*30),.10f*on*sinf(TAU*r/.10f));s.ink=a*(1-.10f*on*(sinf(TAU*r/.10f)>.5f));s.rough=.7f;s.fuzz=.5f;break;}
    case SATIN:{                                                        // floats of silk: a broad shine across them, and a tie's stripes if it has a second colour
        const float stripe=(q.x+q.y)/(.17f*m.scale);if(far(a,m.b)>.01f){const float t=stripe-floorf(stripe);s.ink=mix(a,m.b,ss(.72f,.75f,t)*ss(.95f,.92f,t));}
        s.along=norm(B-s.n*dot(B,s.n));s.stretch=.45f;s.rough=.42f;const float rich=max({s.ink.x,s.ink.y,s.ink.z,.02f});s.mirror=V{.022f,.022f,.022f}+s.ink/rich*(.10f+.12f*rich);bump(.03f*nap(.012f),.02f*nap(.3f));s.ink=s.ink*.85f;s.fuzz=.35f;break;}
    case LEATHER:{const float big=Noise::n(q.x*9,q.y*9);s.ink=a*(1+.16f*big+.10f*nap(.03f));bump(.10f*nap(.020f)+.05f*big,.10f*nap(.017f)+.05f*Noise::n(q.y*11,q.x*8));s.rough=.40f+.08f*big;s.mirror={.05f,.05f,.05f};break;}
    case POLISH:s.ink=a*(1+.10f*nap(.2f));bump(.015f*nap(.05f),.015f*nap(.06f));s.rough=.17f;s.mirror={.05f,.05f,.05f};break;
    case RUBBER:s.ink=a;s.rough=.38f;s.mirror={.045f,.045f,.045f};break;
    case METAL:s.ink=a*.12f;s.mirror=a;s.rough=.24f+.05f*nap(.03f);break;
    case PEARL:{const float g=1+dot(s.n,d);s.ink=a*.86f;s.rough=.20f;s.mirror=V{.10f,.095f,.10f}+V{.05f,-.01f,.04f}*sinf(6*g);s.flesh=.5f;break;}
    case JEWEL:s.ink=a*.6f;s.rough=.09f;s.mirror={.12f,.12f,.12f};break;
    case DIAL:s.rough=.12f;break;
    case BARE:case NYLON:{
        const V tone=Faces::calm(faces().tone)*l.stuff[0].a*faces().light;s.ink=tone*(1+.05f*nap(.03f)+.05f*cloud);if(l.her)s.ink=mix(s.ink,V{1,1,1}*luma(s.ink)*1.1f,.10f);s.flesh=1;s.rough=.55f;s.mirror={.026f,.026f,.026f};
        if(m.kind==NYLON){const float g=1+dot(s.n,d);s.ink=mix(s.ink*V{.80f,.70f,.62f},m.b,.18f+.55f*g*g);s.rough=.40f;s.flesh=.5f;s.mirror={.045f,.045f,.045f};s.fuzz=.4f;}
        break;}
    case FACE:{
        const auto at=[&](P t){return faces().sample(number,t,px);};s.ink=at(q);const float y=luma(s.ink),w=ss(.006f,.0025f,px);
        if(w>0){                                                        // pores and creases, out of the light and dark of the map
            const float st=1.f/Faces::N;const float x=luma(at({q.x+st*.25f,q.y}))-luma(at({q.x-st*.25f,q.y})),z=luma(at({q.x,q.y+st}))-luma(at({q.x,q.y-st}));
            T=norm(T-s.n*dot(T,s.n));B=norm(B-s.n*dot(B,s.n));s.n=norm(s.n-(T*clamp(x/max(y,.02f),-.5f,.5f)+B*clamp(z/max(y,.02f),-.5f,.5f))*(.55f*w));}
        s.flesh=1;s.rough=.52f;s.mirror={.026f,.026f,.026f};
        if(l.her&&m.scale>.5f&&far(s.ink/luma(s.ink),m.b/luma(m.b))<.55f){s.rough=.26f;s.mirror={.045f,.045f,.045f};}         // lipstick
        break;}
    case HAND:{
        const V c=Jack::Rig::diffuse().sample(q,px);const V even=faces().tone*(luma(c)/luma(faces().palm));const float y=max(luma(c)/luma(faces().palm),.05f);
        s.ink=Faces::calm(mix(c*(luma(faces().tone)/luma(faces().palm)),even,l.her?.85f:.65f))*powf(y,l.her?-.55f:-.30f)*m.a*faces().light;s.flesh=1;s.rough=.55f;s.mirror={.026f,.026f,.026f};break;}
    case EYE:{                                                          // iris, pupil, the dark rim and the wet of it
        const float r=len(q)*.74f,w=atan2f(q.y,q.x),ray=.5f+.5f*Noise::n(w*14+40,r*60);const V white=V{.62f,.57f,.54f}*(1-.45f*ss(.09f,.21f,r));
        V c=mix(a*(.55f+1.1f*ray)*(1.f+.9f*ss(.062f,.030f,r)),a*.14f,ss(.050f,.064f,r));c=mix(c,V{.004f,.004f,.004f},ss(.027f,.023f,r));s.ink=mix(c,white,ss(.062f,.070f,r))*(1-.70f*ss(.02f,.115f,q.y));
        s.rough=.05f;s.mirror={.035f,.035f,.035f};s.flesh=.4f;break;}
    case SCALP:s.ink=a*.55f;s.rough=.7f;break;
    case HAIR:case LASH:{
        const float one=rnd(uint32_t(q.x)*7919+11);s.hair=true;s.along=norm(B);
        s.ink=a*(.80f+.36f*one)*(.50f+.65f*ss(0,.45f,q.y));s.glint=m.b*((.75f+.4f*one)*ss(-.02f,.30f,q.y));s.rough=.35f;break;}
    default:break;
    }
    if(behind&&m.kind!=HAIR&&m.kind!=LASH)s.ink=s.ink*.8f;
    return s;
}
}
