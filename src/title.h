#pragma once
#include "sign.h"
// The owner's sign, hauled out of the second sea in the last shot. Heights here
// are in the sign's units, measured from the water it comes out of.
struct Hoist {
    static constexpr float K=.92f,EYE=46,FAR=1350,X=1246;           // pixels to a unit, lens above the water, distance, centre
    static constexpr float FROM=38.5f,FALL=420;                     // first seen, in seconds of film; gravity, as on the owner's page
    static constexpr float DEEP=-335;
    float t;
    // The haul, as speeds at given moments. It drags as the letters meet the
    // surface, surges when the water lets go, overshoots and takes its own weight.
    static constexpr float haul[][2]={{38.5f,0},{39.2f,190},{40.f,178},{40.34f,98},{40.56f,112},{40.80f,250},{41.04f,262},{41.42f,84},{41.62f,0},{41.80f,-36},{42.02f,0}};
    static float lift(float t){
        float y=DEEP;
        for(size_t i=1;i<std::size(haul);i++){
            const float a=haul[i-1][0],b=haul[i][0],f=clamp((t-a)/(b-a));
            y+=(b-a)*f*(haul[i-1][1]+.5f*f*(haul[i][1]-haul[i-1][1]));
        }
        return y+1.5f*ss(42.02f,42.9f,t)*sinf(2.1f*(t-42.02f));     // then it only breathes with the swell
    }
    static float speed(float t){return (lift(t+.01f)-lift(t-.01f))*50;}
    // It hangs from two points and comes up a little crooked, S first.
    static float rise(float x,float t){
        x/=600;const float a=max(0.f,t-40.5f),e=expf(-1.5f*a);
        return lift(t)-11*x*ss(39.2f,40.2f,t)*e*cosf(3.4f*a)+7*e*sinf(4.4f*a)*x*x-.7f*x*ss(42,43,t)*sinf(1.5f*(t-42));
    }
    // When a part of the sign at height y came out of the water.
    static float clears(float y,float x=0){
        float a=FROM,b=41.6f;if(rise(x,b)+y<0)return 1e3f;
        for(int i=0;i<18;i++){float m=(a+b)/2;(rise(x,m)+y>0?b:a)=m;}
        return b;
    }
    // The optic turns a panel past the lens on every beat, and its light crosses
    // the letters from the tower side: on the title chord, and fainter after it.
    static float sweep(float x,float t){
        float s=0;
        for(auto [at,power]:{std::pair{42.f,1.f},{42.75f,.30f},{43.5f,.16f}})s+=power*expf(-sq((x-(t-at)*2300)/250));
        return s;
    }
    float dry[Sign::H/3+2];                                         // seconds in the air, by height
    explicit Hoist(float now):t(now){for(int i=0;i<int(std::size(dry));i++)dry[i]=now-clears(Sign::Y0+i);}
    // Depth of the running film. A sheet falls away at once; what is left gathers
    // into lanes, and beads run down the lanes and slow as the metal drains.
    float film(P p)const{
        float y=clamp(p.y-Sign::Y0,0,std::size(dry)-1.01f);int i=int(y);const float a=mix(dry[i],dry[i+1],y-i);
        if(a<=0)return 1;
        const float x=p.x*.42f+3*(Sign::vn({p.x*.05f,p.y*.035f})-.5f),lane=ss(.50f,.84f,Sign::vn({x,p.y*.012f+3}));
        const float down=p.y+62*(1-expf(-a*.8f))/.8f+9*a,run=ss(.42f,.86f,Sign::vn({x+9,down*.075f})),flow=expf(-a/1.3f);
        return min(2.4f,1.2f*expf(-a/.20f)+lane*(flow*(.25f+1.15f*run)+.20f+.42f*run));
    }
};

// The word in the last shot. It hangs where shot 7 left it while the lens draws
// back, and is let down on to the desk beside the bottle: at rest on the last
// chord. Until then its place is worked out in the picture, so it never jumps.
struct Word {
    static constexpr float SIZE=.0195f,YAW=-.16f,DESK=-13;           // centimetres to a unit; how it is turned; the top of the desk
    P mid;float k,away;                                             // its middle, pixels to a unit, and centimetres from the lens
    V at;float size,yaw,down;                                       // where that is in the room; how far it has been let down
    explicit Word(const Cut& c){
        const Pull& q=c.pull;const V rest={25.8f,DESK+69*SIZE+.05f,-1.5f},d=rest-q.eye;
        down=smooth((c.t-Pull::FROM)/(Pull::LAND-Pull::FROM));
        // Aim for its last place in the frame, then for the place itself.
        const float near=ss(46.2f,Pull::LAND,c.t);
        const P to=mix(P{1312,701},P{q.centre.x-q.F*d.x/d.z,q.centre.y+q.F*d.y/d.z},near);
        const float kf=mix(.392f,-q.F*SIZE/d.z,near),far=mix(101.f,-d.z,near);
        mid=mix(P{Hoist::X,286+(Hoist::EYE-Hoist::lift(c.t))*Hoist::K},to,down);
        k=Hoist::K*powf(kf/Hoist::K,down);away=3*powf(far/3,down);
        at=q.eye+V{(mid.x-q.centre.x)/q.F,(q.centre.y-mid.y)/q.F,-1}*away;size=k*away/q.F;yaw=YAW*down;
    }
};

void Plate::hoist(){
    if(c.shot!=6||c.t<Hoist::FROM)return;
    typedef Hoist G;
    // In the last shot the word goes with the lens, and the sea closes up behind it.
    const Word at(c);const float SX=c.held?at.mid.x:G::X,SK=c.held?at.k:G::K,HY=c.held?at.mid.y-(G::EYE-G::lift(c.t))*SK:c.horizon,m=c.held?ss(43.5f,44.5f,c.t):0;
    const Sign& S=sign();const G rig(c.t);const float t=c.t,level=HY+G::EYE*SK,k=SK*s;
    const float lod=max(log2f(3/k)-.35f,0.f),height=G::lift(t);
    const int x0=max(0,int((SX-660*SK)*s)),x1=min(w,int((SX+660*SK)*s)+1);
    auto place=[&](float x,float y){return P{SX+x*SK,HY+(G::EYE-y)*SK};};
    // How far a point of the sign's own plate is from metal.
    auto metal=[&](float x,float y){return abs(y)>99||abs(x)>599?40.f:Sign::tap(S.relief[2],(x-Sign::X0)/Sign::BW,(y-Sign::Y0)/Sign::BH)[0];};
    vector<float> edge(w),chop(w);
    for(int i=0;i<w;i++){
        const float x=(i+.5f)*px;edge[i]=lap(x);
        chop[i]=2.2f*field.f(x*1.1f+t*21,t*13)+1.2f*sinf(x*.021f+t*2.3f)+.9f*sinf(x*.047f-t*3.1f);
    }
    // ---- the sea heaps up over the word before it breaks
    const float heap=ss(39.82f,40.28f,t)*ss(40.62f,40.34f,t);
    if(heap>0){
        const vector<V> was=img;
        for(int i=x0;i<x1;i++){
            const float x=(i+.5f)*px,X=(x-SX)/SK;
            const float up=heap*ss(640,470,abs(X))*(8.5f+3.5f*field.f(x*.8f+t*14,31)+2.f*field.f(x*2.7f-t*25,7));
            for(int j=max(0,int((level-20)*s));j<min(h,int((level+12)*s));j++){
                const float y=(j+.5f)*px,top=level-up;if(y<top-1||y>level+12)continue;
                // The heap is the water in front of it, tipped toward the lens and darker.
                const float a=clamp((y-top)/(up+12));const int from=min(h-1,int((level+1+11*a)*s));
                const float crest=expf(-sq((y-top-1)/1.3f)),lean=ss(-1,1.5f,y-top)*ss(1,.55f,a);
                V q=was[size_t(from)*w+i]*(.58f+.42f*a)+V{.10f,.15f,.17f}*(crest*heap*(.35f+.9f*ss(-.2f,.6f,field.f(x*4.1f+t*30,y*9))));
                pix(i,j)=mix(pix(i,j),q,lean*ss(0,4,up));
            }
        }
    }
    // ---- light. The moon is behind the word and cools it; the lamp is the only
    // warm source, low until its beam comes round.
    Sign::Light L;
    const float lamp=.38f+.10f*c.power;
    L.low={.020f,.046f,.066f};L.high={.010f,.022f,.036f};L.cloud={.026f,.049f,.062f};L.rim=V{.20f,.36f,.44f}*.50f;
    L.sea={.003f,.020f,.018f};L.fill={.082f,.122f,.146f};L.under=V{.014f,.056f,.042f}*(.6f+.6f*c.city);
    L.moonDir=norm(V{(c.moon.x-960)/c.lens,(c.horizon-c.moon.y)/c.lens,-1});L.moon=V{.75f,.92f,1.05f}*5.f;
    L.moonAt={(c.moon.x-SX)/SK,G::EYE+(HY-c.moon.y)/SK-height};L.edge=V{.42f,.60f,.70f}*1.5f;
    L.pool=V{.20f,.60f,.46f}*(.30f+.70f*ss(160,40,height));
    auto lit=[&](float x){Sign::Light A=L;A.warm=lamp+1.25f*G::sweep(x,t);A.key=V{1.05f,.84f,.58f}*(3.3f*A.warm);return A;};
    auto film=[&](P p){return rig.film(p);};
    auto ripple=[&](V p){
        return expf(-max(0.f,p.y+height)/60)*(.25f+2.2f*net({p.x*.012f+t*.05f,(p.y*.55f+p.z)*.015f-t*.07f}));
    };
    // ---- the sign itself, above the water and below it, into its own plate
    vector<V> ink(img.size());vector<float> mask(img.size());
    const float YC=c.held?cosf(at.yaw):1,YS=c.held?sinf(at.yaw):0;
    auto turn=[&](V v){return V{v.x*YC-v.z*YS,v.y,v.z*YC+v.x*YS};};      // into the frame of a sign that is being turned
    const int spp=s>1.4f?2:s>.7f?3:4;const float SWELL=1.10f;       // water magnifies what is in it
    box(SX-600*SK*SWELL,0,SX+600*SK*SWELL,HEIGHT,[&](V& back,float cx,float cy){
        const int i=std::clamp(int(cx*s),0,w-1),j=std::clamp(int(cy*s),0,h-1);
        const bool wet=!c.held&&cy>edge[i];
        if(!wet&&cy>level+8)return;
        const Sign::Light A=lit((cx-SX)/SK);
        V sum;float got=0;
        for(int q=0;q<spp;q++){
            const float x=cx+(fract(.7548777f*(q+.5f))-.5f)*px,y=cy+((q+.5f)/spp-.5f)*px,down=y-edge[i];
            // Under water the surface meets the sign at the lens line, and the swell bends it.
            const float stir=wet?(1.2f+3.2f*expf(-down/55))*field.n(x*.021f+t*1.3f,y*.050f-t*.9f):0,grow=wet?mix(1.f,1/SWELL,ss(0,60,down)):1;
            const float X=(x-SX)/SK*(wet?1/1.03f:1)+stir,Y=wet?-down*grow/SK+.5f*stir:G::EYE-(y-HY)/SK;
            const float up=G::rise(X,t);if(Y-up>104||Y-up<-104)continue;
            const V eye={(960-SX)/SK*mix(.55f,1.f,m),(wet?-20:G::EYE+(HY-c.horizon)/SK)-up,mix(G::FAR,c.lens/SK,m)},d=turn(norm(V{X,Y-up,0}-eye));
            const V from=turn(eye);float miss,at;const float hit=S.trace(from,d,56,miss,at);const bool on=hit>0;
            float cv=on?1:at>0?1-ss(0,1.05f/k,miss):0;if(cv<=0)continue;
            V p=from+d*(on?hit:at);
            if(!on){const P g=S.side(Sign::uv(p),p.z);p.x-=g.x*(miss+.25f);p.y-=g.y*(miss+.25f);}
            const float above=p.y+up;V col;
            if(!wet){
                cv*=ss(-1.2f,1.2f,above-chop[i]);if(cv<=0)continue;
                col=S.surface(p,d,on?lod:lod+.5f,A,true,film,ripple);
                col*=.45f+.55f*ss(0,16,above);                      // dark and streaming at the very edge of the water
            }else{
                // Seen through the second sea: a black shape against the city first,
                // then colour, as it climbs into the lace of light from above.
                const float deep=max(0.f,-above);const V n=S.normal(p);const float lace=net({p.x*.0095f+t*.06f,(p.y+p.z)*.013f-t*.05f});
                const V light=V{.13f,.35f,.40f}*((.30f+2.4f*lace*ss(240,10,deep))*max(0.f,.22f+.70f*n.y+.40f*n.z))
                    +V{.05f,.22f,.15f}*(c.city*(.20f+.45f*max(0.f,-n.y)))+V{.42f,.34f,.20f}*(.30f*max(0.f,dot(n,Sign::KEY)));
                const float clear=expf(-deep/125);
                col=(S.colour(p,lod)*light*1.7f+V{.06f,.15f,.16f}*(sq(max(0.f,n.y))*.22f*(.4f+lace)))*(.25f+.75f*S.shade(p));
                col=col*clear+(V{.0018f,.0120f,.0105f}+back*.07f)*(1-clear);cv*=ss(G::FROM,G::FROM+.45f,t)*(.93f+.07f*clear);
            }
            sum+=col*cv;got+=cv;
        }
        if(got<=0)return;
        ink[j*w+i]=sum/spp;mask[j*w+i]=got/spp;
    });
    // ---- reflection: the letters again, drawn out toward the lens and cut into
    // slivers by the same chop that breaks the moon's path
    {
        vector<V> up(img.size()),on(img.size());
        for(size_t i=0;i<up.size();i++)if(int(i/w)<level*s){up[i]=ink[i];on[i]={mask[i],0,0};}
        Pyramid tint,held;tint.build(up,w,h,s,6);held.build(on,w,h,s,6);
        const float rest=clamp((height-69)*SK*.8f,0,40);
        for(int i=x0;i<x1;i++)for(int j=max(0,int((level-2)*s));j<min(h,int(edge[i]*s)+1);j++){
            const float x=(i+.5f)*px,y=(j+.5f)*px,down=y-level-chop[i]*.5f;if(down<0)continue;
            const float wave=field.f(x*.55f+t*17,y*13+t*6),fine=field.f(x*1.5f-t*29,y*37-t*11);
            V sum;float a=0;
            for(int q=0;q<3;q++){
                // A steep facet looks well up into the air, so the word shows although it hangs clear.
                const float sy=level-3-down*(1.2f+1.5f*q)-(rest+18*q)*(1+.5f*wave),sx=x+(3+down*.25f)*(fine+.6f*wave);
                sum+=tint.at(sx,sy,3+2*q)/3;a+=held.at(sx,sy,3+2*q).x/3;
            }
            const float cut=ss(-.30f,.40f,wave+.9f*fine),f=cut*ss(0,7,down)*.70f;V& p=pix(i,j);
            const float grey=dot(sum,V{.25f,.60f,.15f});
            p=p*(1-clamp(a*f))+(sum*.62f+V{grey*.36f,grey*.42f,grey*.40f})*(f*.95f);
        }
    }
    // ---- set it in the picture, with a little of the night between it and the lens
    const V night=air.at(960,c.horizon-30,120);
    if(c.held){
        for(size_t i=0;i<img.size();i++)ink[i]=mix(ink[i],night*mask[i],.06f);
        letters=std::move(ink);plate=std::move(mask);spark.assign(img.size(),{});
    }else for(size_t i=0;i<img.size();i++)if(mask[i]>0){
        const bool sky=int(i/w)<=int(edge[i%w]*s);img[i]=img[i]*(1-mask[i])+(sky?mix(ink[i],night*mask[i],.06f):ink[i]);
    }
    // ---- silt from the sea floor streams off it on the way up
    const float silt=ss(38.7f,39.3f,t)*ss(41.0f,40.2f,t);
    if(silt>0)for(int i=x0;i<x1;i++){
        const float x=(i+.5f)*px,X=(x-SX)/SK/1.03f,foot=edge[i]+(74-G::rise(X,t))*SK*SWELL;
        float body=0;for(int q=-3;q<=3;q++)body+=ss(12,-4,min(metal(X+q*9,-66),metal(X+q*9,40)))*(4-abs(q))/16;
        for(int j=max(0,int(max(edge[i]+4,foot-150)*s));j<min(h,int((foot+190)*s));j++){
            const float y=(j+.5f)*px,trail=y-foot+90,n=field.f(x*.9f+9*field.f(y*.4f,t*3),y*.42f-height*.16f)+.55f*field.f(x*2.6f,y*1.1f-height*.42f+50);
            const float a=silt*body*ss(-60,40,trail)*expf(-max(0.f,trail-40)/85)*ss(-.25f,.85f,n);
            V& p=pix(i,j);p=mix(p,V{.020f,.075f,.052f}*(.5f+.8f*c.city)+p*.35f,a*.62f);
        }
    }
    // Lens stars where polished brass faces the lamp, as on the original.
    static constexpr float star[][4]={{-512,-5.5f,1.3f,1},{14,15.2f,1.7f,1},{96,-11.2f,2.1f,.8f},{451,14,1.1f,1},{499,4.6f,2.4f,.6f}};
    if(c.held)std::swap(img,spark);
    for(auto& g:star){
        const float Y=g[1]+G::rise(g[0],t),x=SX+g[0]*SK,y=HY+(G::EYE-Y)*SK,a=(.18f+.10f*sinf(t*g[2]*2+g[0])+1.1f*G::sweep(g[0],t))*g[3]*ss(8,34,Y);
        if(a>0)box(x-26,y-26,x+26,y+26,[&](V& p,float u,float v){
            const float dx=(u-x)/SK,dy=(v-y)/SK;
            p+=V{1,.84f,.54f}*(a*(1.3f*expf(-(dx*dx+dy*dy)*.55f)+.34f*expf(-abs(dy)*2.6f-abs(dx)*.24f)+.24f*expf(-abs(dx)*2.6f-abs(dy)*.34f)));
        });
    }
    if(c.held){std::swap(img,spark);if(t>44.4f)return;}           // the last ring has gone
    // ---- water leaving the sign. Every drop is a throw worked out from the moment
    // it let go, tied to the one before it until the thread between them breaks.
    // Clear water turns the view over: it is dark above, holds the sky in its belly,
    // and flashes only where the moon's path or the lamp is behind it.
    const V sky=air.at(1240,c.horizon-70,150);
    auto bead=[&](P top,P foot,float r,float alpha,float tail){
        const float cover=min(1.f,sq(r*s*1.15f)+.10f);r=max(r,.62f*px);
        const V glint=V{.42f,.56f,.64f}*(.30f+1.7f*bell((foot.x-c.moon.x)/170))+V{.46f,.30f,.14f}*(.45f*bell((foot.x-c.lamp.x)/420));
        const P d=foot-top;const float l=max(len(d),1e-3f);const P u=d/l,o={-u.y,u.x};
        box(min(top.x,foot.x)-r-px,min(top.y,foot.y)-r-px,max(top.x,foot.x)+r+px,max(top.y,foot.y)+r+px,[&](V& p,float x,float y){
            const P q=P{x,y}-top;const float a=clamp(dot(q,u)/l),b=dot(q,o),past=dot(q,u)-clamp(dot(q,u),0,l);
            const float wide=r*mix(1.f,sqrtf(a)*(1.08f-.26f*sq(a)),tail),in=wide-sqrtf(b*b+past*past);
            const float m=clamp(in*s+.5f)*min(1.f,2.2f*wide*s)*alpha*cover;if(m<=0)return;
            const float e=clamp(abs(b)/(wide+1e-4f)),side=.5f-.5f*b/(wide+1e-4f);
            V col=mix(p*.50f,sky*1.55f+V{.012f,.018f,.020f},.25f+.60f*a)*(1-.42f*e*e);
            col+=glint*(expf(-sq((side-.36f)/.17f))*(.25f+.75f*a));
            p=mix(p,col,m);
        });
    };
    auto ring=[&](P o,float since,float size){
        const float r=(2+30*since)*size,fade=sq(1-since/.6f);
        line({o.x-r,o.y},{o.x+r,o.y},.95f*size,sky*1.9f+V{.10f,.14f,.16f}*bell((o.x-c.moon.x)/200),.40f*fade,false,1);
        line({o.x-r*.7f,o.y+1.5f*size},{o.x+r*.7f,o.y+1.5f*size},.9f*size,sky*.35f,.30f*fade,false,1);
    };
    const float sea=1;
    // One drop: let go at e from (x,y) with a given volume. Returns where it is now.
    auto fall=[&](const Sign::Lip& lip,float e,float vol,float h1,float h2,bool& air,P& at,float& full,float& half){
        const float age=t-e,v0=-7-6*h2+.35f*max(0.f,G::speed(e));full=.80f*cbrtf(vol);air=false;
        const float x=lip.x+(h1-.5f)*.8f+(1.4f*sinf(e*2.3f+lip.id)+2.2f*(h2-.5f))*age,from=lip.y+G::rise(lip.x,e)-.8f,y=from+v0*age-.5f*G::FALL*age*age,v=v0-G::FALL*age;
        if(y<sea){                                                  // landed: a ring lying flat, and a bead thrown back
            const float hit=(v0+sqrtf(v0*v0+2*G::FALL*max(0.f,from-sea)))/G::FALL,since=age-hit;
            if(lip.drop<1e3f)return 0;
            if(since>.6f)return since>1?-1:0;
            const float big=clamp(full/1.7f,.4f,1.6f),vy=(48+56*h1)*(h2>.35f?1:0),up=vy*since-.5f*G::FALL*since*since;
            ring(place(x,sea-3.f*h2),since,big);
            if(up>0){const P q=place(x+(h1-.5f)*30*since,sea+up);bead({q.x,q.y-.6f},{q.x,q.y+.6f},.42f*full*SK,.9f,0);}
            return 0;
        }
        if(lip.y+G::rise(lip.x,t)-y>lip.drop)return 0;              // it struck a lower part of the letter
        half=.5f*(full*2.f+max(0.f,abs(v)*.0085f));at=place(x,y);air=true;return 1;
    };
    for(const Sign::Lip& lip:S.lips){
        const float born=G::clears(lip.y,lip.x);if(born>t)continue;
        // A few low points carry nearly all the water. The rest let go once or twice.
        const float luck=rnd(lip.id*7+1),main=ss(.55f,.80f,luck),T=.36f,f0=3+15*main,f1=.04f+.55f*main*rnd(lip.id*3+2);
        auto count=[&](float a){return f0*T*(1-expf(-a/T))+f1*a;};
        const int last=int(count(t-born)+.35f*luck);bool tied=false;P prev;
        for(int n=last;n>=max(0,last-40);n--){
            float a=0,b=t-born;for(int q=0;q<16;q++){float m=(a+b)/2;(count(m)+.35f*luck<n?a:b)=m;}      // the moment this one let go
            const float h1=rnd(lip.id*131+n*17),h2=rnd(lip.id*57+n*29+5),e=born+b,age=t-e;if(age<=0)continue;
            const float vol=(2.4f+4.2f*h1*h1)*(.45f+.55f*main)*(1+3.4f*main*expf(-b/.30f));
            bool air;P at;float full,half;const int now=fall(lip,e,vol,h1,h2,air,at,full,half);
            if(now<0)break;
            if(!air){tied=false;continue;}
            const float pinch=ss(.15f,.42f+.30f*h1,age),gap=len(prev-at)/SK;
            if(tied&&gap<74&&gap>1&&b<1.1f&&pinch<1&&prev.y<at.y)
                bead(prev,at,min(.8f*full,sqrtf(vol*1.15f/gap))*(1-.94f*pinch)*SK,.95f*(1-.4f*pinch),0);
            bead({at.x,at.y-half*SK},{at.x,at.y+half*SK},min(full,sqrtf(vol*1.05f/(2*half)))*SK,.95f,1);
            tied=true;prev=at;
        }
    }
    // The last of it: one heavy drop off the foot of the D, on its own.
    for(const Sign::Lip& lip:S.lips)if(lip.drop>1e3f&&abs(lip.x-108)<9&&lip.y<-60){
        const float e=43.30f,swell=ss(42.3f,e,t);bool air;P at;float full,half;
        if(t<e){const P q=place(lip.x,lip.y+G::rise(lip.x,t)-1.5f*swell);bead({q.x,q.y-1.2f},{q.x,q.y+1.6f*swell},1.9f*swell*SK,.95f,.6f);}
        else if(fall(lip,e,26,.5f,.6f,air,at,full,half)&&air)bead({at.x,at.y-half*SK},{at.x,at.y+half*SK},full*.95f*SK,1,1);
        break;
    }
    // ---- where it cuts the surface: a bright line at the metal, froth torn into
    // streaks that drift off, thrown spray and a breath of mist
    const float churn=ss(40.16f,40.5f,t)*ss(43.0f,41.4f,t);
    if(churn>0){
        vector<float> cut(w),wake(w);
        for(int i=x0;i<x1;i++){
            const float x=(i+.5f)*px,X=(x-SX)/SK,ragged=15*field.f(x*1.3f+t*5,71)+8*field.f(x*4.3f-t*9,13);float a=0,b=0;
            for(int q=0;q<14;q++){                                  // metal standing in the water now, and a while ago
                const float then=t-q*.09f,y=-G::rise(X,then);if(abs(y)>84)continue;
                const float d=metal(X,y);if(q==0)a=ss(3,-1,d);
                b=max(b,ss(24+q*2.f,-4,d+ragged)*expf(-q*.13f));
            }
            cut[i]=a;wake[i]=b;
        }
        const V froth=air.at(960,level*.6f,500)*1.25f+V{.17f,.20f,.20f};const float spread=ss(40.3f,41.9f,t);
        for(int i=x0;i<x1;i++){
            const float a=wake[i]*churn;if(a<.01f)continue;
            const float x=(i+.5f)*px;
            for(int j=max(0,int((level-18)*s));j<min(h,int(min(level+26,edge[i]+1)*s));j++){
                const float y=(j+.5f)*px,d=y-(level-chop[i]*SK);
                const float curl=field.f(x*2.3f+t*19,y*9-t*15)+.8f*field.f(x*6.7f-t*27,y*25+t*9);
                const float tear=field.f(x*.75f+t*10+60*field.f(y*.5f,3),y*19+t*2)+.7f*field.f(x*2.9f-t*6,y*41)+.45f*field.f(x*8.1f+t*4,y*67);
                const float close=d<0?expf(d/(1.4f+4.5f*max(0.f,.5f+curl)*a)):expf(-d/3.4f),far=d<0?0:expf(-d/(5+15*spread));
                const float m=max(close*ss(.95f-.95f*a,1.30f-.55f*a,.62f+.45f*curl+.45f*close),far*a*.95f*ss(.05f+.55f*spread,.55f+.55f*spread,.35f+.75f*tear));
                V& p=pix(i,j);p=mix(p,froth*(.55f+.42f*clamp(.5f+curl)),clamp(m*min(1.f,1.6f*a))*.90f);
                const float line=expf(-sq((d+.4f)/1.15f))*cut[i]*churn*(.55f+.6f*max(0.f,.4f+curl));
                p+=V{.34f,.42f,.44f}*line;
            }
        }
        RNG r{40411};
        for(int i=0;i<900;i++){                                     // spray, thrown while the letters come through
            const float X=r(-560,560),e=mix(40.22f,41.3f,sqrtf(r())),a=t-e,vy=r(40,175)*(.45f+.55f*r()),vx=r(-30,30),z=r(),y=-G::rise(X,e);
            if(a<=0||metal(X,y)>4)continue;
            const float up=vy*a-.5f*G::FALL*a*a;if(up<0)continue;
            const P q=place(X+vx*a,up);const float vv=abs(vy-G::FALL*a)*.008f;
            bead({q.x,q.y-vv-.4f},{q.x,q.y+vv+.4f},.35f+.95f*z*z*z,.9f,0);
        }
        const float breath=ss(40.25f,40.8f,t)*ss(42.6f,41.3f,t);
        if(breath>0)box(SX-660*SK,level-90,SX+660*SK,level+10,[&](V& p,float x,float y){
            const float up=(level-y)/SK,n=field.f(x*.55f+t*8,y*1.3f+t*22)+.5f*field.f(x*1.9f-t*12,y*3.4f+t*37);
            const float a=breath*expf(-max(0.f,up)/22)*ss(-10,0,up)*ss(620,380,abs(x-SX)/SK)*ss(-.35f,.85f,n)*.26f;
            p=mix(p,V{.085f,.125f,.140f}*(1+.8f*bell((x-c.moon.x)/200))+p*.25f,a);
        });
    }
}
