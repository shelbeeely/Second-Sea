#pragma once
#include "scatter.h"
#include "plate.h"
// A swept body with a moving spine, two pectorals, dorsal fin and two
// independently flexing flukes. World Z points toward the lens. The (u,v)
// coordinates survive rasterization and drive the same material at every scale.
struct Rorqual {
    Plate& p;
    Whale a;
    const Cut& c;
    float t,phase,L;
    // Private supersampled layer covering only the animal.
    int X0=0,Y0=0,W=0,H=0;
    float S=1,fp=0;
    static constexpr float EYE=.0088f;
    static constexpr float METRES=14;    // how long a mother whale is
    P orbit;                       // screen position of the eye
    float squash=1,seen=1;         // its foreshortening, and how far it faces us
    vector<float> depth;
    vector<V> ink;
    vector<V> lit,root;            // with Scatter: the light that goes into the skin, and the root of its colour
    V into,colour;                 // the light that falls on the point just shaded, and the root of its colour
    enum Part { BODY, FLIPPER, FLUKE, DORSAL };
    struct Vertex { V pos,n; P uv; };
    Rorqual(Plate& plate,Whale model):p(plate),a(model),c(plate.c),t(c.t),phase(a.phase),L(a.length){}
    // Length station, dorsal height, belly height, half width (in body lengths).
    static constexpr float stations[][4]={
        {0,-.009f,.012f,.008f},{.009f,-.019f,.030f,.032f},{.032f,-.028f,.047f,.057f},
        {.08f,-.041f,.066f,.080f},{.154f,-.060f,.086f,.104f},{.227f,-.071f,.100f,.118f},
        {.32f,-.073f,.108f,.122f},{.438f,-.075f,.110f,.116f},{.56f,-.071f,.090f,.092f},
        {.65f,-.064f,.069f,.070f},{.73f,-.054f,.053f,.050f},{.812f,-.042f,.039f,.032f},
        {.875f,-.032f,.029f,.021f},{.905f,-.024f,.022f,.016f},{.931f,-.009f,.009f,.007f},
        {.939f,0,0,.001f}
    };
    float profile(float u,int n)const{
        int i=0;while(i<14&&u>stations[i+1][0])++i;
        auto val=[&](int k,int j){return stations[std::clamp(k,0,15)][j];};
        float delta=val(i+1,0)-val(i,0),s=clamp((u-val(i,0))/delta);
        float A=val(i,n),B=val(i+1,n);
        float m=(B-val(i-1,n))/(val(i+1,0)-val(i-1,0));
        float l=(val(i+2,n)-A)/(val(i+2,0)-val(i,0));
        return cubic(A,A+delta*m/3,B-delta*l/3,B,s);
    }
    float spine(float u)const{
        return .103f*sq(ss(.29f,1.17f,u))*sinf(phase-6.8f*u)+.014f*sq(u)*cosf(phase-3*u)+a.arch*u*u;
    }
    float lip(float u)const{
        return -.245f-.135f*sinf(14.1f*u)+.41f*ss(.068f,.225f,u);
    }
    V place(float u,float y,float z)const{
        float flex=atanf((spine(u+.001f)-spine(u-.001f))*500);
        return stand({-u+y*sinf(flex),spine(u)+y*cosf(flex),z});
    }
    // Body frame to the lens: roll about her own axis, yaw, camera elevation,
    // then pitch in the picture plane. All lengths are in body lengths.
    V turned(V q)const{return orient(a,q);}
    static V orient(const Whale& a,V q){
        float s=sinf(a.roll),k=cosf(a.roll);q={q.x,q.y*k-q.z*s,q.y*s+q.z*k};
        s=sinf(a.yaw);k=cosf(a.yaw);q={q.x*k-q.z*s,q.y,q.x*s+q.z*k};
        s=sinf(a.tilt);k=cosf(a.tilt);q={q.x,q.y*k+q.z*s,q.z*k-q.y*s};
        P o=rot(P{q.x,q.y},a.pitch);return{o.x,o.y,q.z};
    }
    bool physical=false; // expose the deformed surface before lens projection
    V stand(V q)const{
        q=turned(q);if(physical)return q;float near=1/(1-a.depth*q.z);
        return{a.nose.x+q.x*L*near,a.nose.y+q.y*L*near,q.z*L};
    }
    // The far flank mirrors the near one: angles run once round the body.
    static float facing(float angle){return angle>PI*.5f?PI-angle:angle;}
    V body(float u,float angle)const{
        float hi=profile(u,1),lo=profile(u,2),r=profile(u,3);
        float ca=cosf(angle),sa=sinf(angle);
        float papilla=ss(.246f,.112f,u)*ss(.001f,.016f,u);
        float node=field.n(57*u+3,angle*4.9f+7);
        float bumps=papilla*(.0007f*ss(.34f,.95f,node)*ss(1.1f,.2f,abs(facing(angle)+.55f))+.00016f*field.n(u*158,angle*11));
        float lipDelta=facing(angle)-lip(u);
        float margin=ss(.244f,.18f,u);
        // A heavy lower lip, a little ahead of the upper jaw. Along the top the
        // rostrum rises to the splash guard of the blowhole, then dips.
        float extra=bumps+.0042f*margin*bell((lipDelta-.12f)*8);
        extra+=(.0065f*bell((u-.190f)/.032f)-.0035f*bell((u-.250f)/.026f)+.0022f*ss(.02f,.06f,u)*ss(.19f,.14f,u))*bell((1+sa)/.16f);
        u-=.0085f*ss(.0f,.10f,lipDelta)*ss(.075f,.0f,u);
        float y=mix(hi,lo,.5f+.5f*sa)+extra*sa;
        float z=r*ca+extra*ca;
        return place(u,y,z);
    }
    // A short leaf of a flipper, set low behind the jaw and swept back.
    // `face` picks the upper or lower skin: it has the section of a wing and
    // grows out of the flank through a broad shoulder.
    V fin(float r,float v,int side,int face=0)const{
        float move=.23f*sinf(phase*.82f+side*.42f-.91f*r);
        float u=.352f+.098f*r+.030f*r*r;
        float width=(.0235f+.0095f*sinf(PI*powf(r,.62f)))*powf(max(0.f,1-powf(r,2.6f)),.72f)+.021f*sq(max(0.f,1-r/.20f));
        const float ly=.105f+move*.34f,lz=.074f-.20f*move,li=1/sqrtf(ly*ly+lz*lz);
        const float thick=face*(.0125f*(1-.70f*r)+.012f*sq(max(0.f,1-r/.20f)))*sqrtf(max(0.f,1-v*v))*sqrtf(max(0.f,1-powf(r,6.f)));
        float y=.066f+(.105f+move*.34f)*r-.012f*r*r;
        float z=(.096f+.012f*ss(0,.21f,r)+(.074f-.20f*move)*r-.010f*r*r)*side;
        // The far one begins well inside her: seen from below its root shows past the curve of her belly.
        if(side<0){const float in=sq(max(0.f,1-r/.24f));u-=.040f*r;y-=.022f*r+.034f*in;z+=.062f*in;}
        return place(u+v*width,y-.62f*v*width+.006f*sinf(3*r)-thick*lz*li,
                     z+v*width*.31f+thick*ly*li*side);
    }
    V fluke(float r,float v,int side)const{
        // Fan about a single caudal joint. Every chord shares the tangent at
        // the peduncle, avoiding a fold as the travelling wave turns over.
        const float theta=.07f*sinf(phase-5.1f);
        float op=.87f,alpha=atanf((spine(op+.001f)-spine(op-.001f))*500);
        // A swept crescent: the chord closes to a point at tips that trail well
        // behind the joint, with a shallow notch and a lightly worn hind edge.
        float leading=.852f+.030f*r+.122f*powf(r,1.8f);
        float trailing=leading+.091f*powf(max(0.f,1-powf(r,1.55f)),.80f)+.010f*sinf(PI*r)*r-.024f*expf(-r/.045f);
        trailing+=(.0004f*sinf(83*r)+.0007f*sinf(41*r+1))*ss(.10f,.24f,r)*ss(1,.80f,r);
        float reach=side*.152f*r;
        float chord=mix(leading,trailing,v);
        float taper=1-r*r;
        // The tips droop on the upstroke and lift on the down.
        float arc=.030f*r*r*sinf(phase-6.1f)+.006f*taper*sinf(PI*v);
        P offset=rot(P{op-chord,reach*sinf(theta)+arc},-alpha);
        return stand({offset.x-op,offset.y+spine(op),reach*cosf(theta)});
    }
    // A tall hooked fin two thirds of the way back: long rising front edge,
    // hollow hind edge, the tip trailing behind its own root.
    // Both edges flare into the back, so it grows out of her.
    V dorsal(float r,float v,int face=0)const{
        const float foot=sq(clamp(1-(v-.12f)/.50f));
        const float front=.600f+.050f*powf(v,.75f)+.046f*v*v*v-.030f*foot,rear=.664f+.028f*sq(v)-.010f*sinf(PI*v)+.046f*foot;
        const float u=mix(front,max(front,rear),r);
        return place(u,profile(u,1)+.020f-.068f*v,.0f+face*(.0080f*(1-v)+.016f*foot)*sinf(PI*r));
    }
    // Raised round growths: a jittered cell pattern. Returns ring and centre.
    static P barnacle(P q,uint32_t seed,float chance){
        int i=int(floorf(q.x)),j=int(floorf(q.y));P best;
        for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){
            uint32_t h=hash32((i+a)*7919u+(j+b)*104729u+seed);
            if(rnd(h)>chance)continue;
            P o={i+a+.2f+.6f*rnd(h+1),j+b+.2f+.6f*rnd(h+2)};
            float r=.16f+.26f*rnd(h+3),d=len(q-o)/r;
            if(d<1.5f){best.x=max(best.x,ss(1.35f,.92f,d)*ss(.30f,.62f,d));best.y=max(best.y,ss(.62f,.20f,d));}
        }
        return best;
    }
    // Relief of the eye region in units of the eye's radius: a soft mound,
    // three uneven lid folds and fine skin creases that follow them.
    // Height at the point and a step to its right and below, which is what the
    // slope needs. All three are worked out together.
    struct Lid {float h[3],fold;};
    static Lid relief(P o,float k){
        const float X[3]={o.x,o.x+k,o.x},Y[3]={o.y,o.y,o.y+k};
        const F8 g=Noise::n8(F8{X[0]*.9f+3,X[1]*.9f+3,X[2]*.9f+3,X[0]*2.7f,X[1]*2.7f,X[2]*2.7f},F8{Y[0]*.9f,Y[1]*.9f,Y[2]*.9f,Y[0]*2.7f+8,Y[1]*2.7f+8,Y[2]*2.7f+8});
        F8 r={},dx={},dy={},ex={},ey={};
        for(int i=0;i<3;i++){
            P v={X[i],Y[i]},d=v/(len(v)+1e-4f),e=v/(len(P{v.x*.75f,v.y})+1e-4f);
            r[i]=sqrtf(sq((v.x+.12f)*.60f)+sq((v.y+.02f)*(v.y<0?.98f:1.12f)))+(.10f*g[i]+.055f*g[i+3]);
            // Noise is read around a circle, so nothing breaks where the angle wraps.
            dx[i]=d.x;dy[i]=d.y;ex[i]=e.x;ey[i]=e.y;
        }
        auto two=[](F8 a,F8 b)LANES_FN{return F8{a[0],a[1],a[2],b[0],b[1],b[2]};};
        const F8 n=Noise::n8(two(dx*2.2f+40,dx*5.1f),two(dy*2.2f+r*.9f,dy*5.1f+17));
        const F8 m=Noise::n8(two(ex*1.6f+3,ex*1.8f+8),two(ey*1.6f,ey*1.8f+5));
        const F8 q=Noise::n8(dx*3.1f+r*7,dy*3.1f+r*6);
        const F8 top=.5f-.5f*lo8(all8(1),hi8(all8(-1),ey));
        auto hump=[](F8 v)LANES_FN{return exp8(-(v*v));};
        F8 f={};
        f+=(.40f+.60f*top)*hump((r-.93f)/.055f);
        f+=(.18f+.72f*top)*(.75f+.5f*F8{m[0],m[1],m[2]})*hump((r-1.30f-.10f*top)/.075f);
        f+=(.10f+.50f*top)*(.60f+.8f*F8{m[3],m[4],m[5]})*hump((r-1.92f)/.12f);
        f+=.28f*(1-top)*hump((r-1.62f)/.09f);
        const F8 mound=.95f*hump(r/1.75f)-.155f*f;
        Lid l;l.fold=f[0];
        for(int i=0;i<3;i++){
            float a=n[i],b=n[i+3];
            float fine=sinf(r[i]*17+a*4.2f)*.0115f*(1+b)+q[i]*.030f+sinf(r[i]*41+a*7+b*4)*.0042f;
            l.h[i]=mound[i]+fine*ss(3.4f,1.2f,r[i])*ss(.7f,1.f,r[i]);
        }
        return l;
    }
    P eyeAt(float x,float y)const{P v=rot(P{x-orbit.x,y-orbit.y},-a.pitch)/(L*EYE);v.x/=squash;return v;}
    // The octaves of the hide: frequency and offset. Those finer than a pixel
    // vanish, and how much of each remains is the same all over one animal.
    enum Band {B7,B17,B41,B92,B214,B490,B1050,B2400,B3600,B5600,B3300,B120,B90,B3100,B33,B120b,B1300,B37,B63,BANDS};
    static constexpr float hz[24]={7.3f,17,41,92,214,490,1050,2400, 3600,5600,3300,120,90,3100,33,120, 1300,37,63};
    static constexpr float shift[24]={1,5,9,13,21,33,41,55, 61,67,5,3,6,83,71,83, 91,97,120};
    float left[24]={};
    void bands(){for(int k=0;k<BANDS;k++)left[k]=ss(.75f,.28f,hz[k]*fp);}
    V material(Part part,V n,P uv,float x,float y){
        float u=uv.x,v=part==BODY?facing(uv.y):uv.y;
        // Skin coordinates in body lengths. Octaves finer than a pixel vanish.
        P q=part==BODY?P{u,v*.095f}:part==FLIPPER?P{u*.33f+3,v*.030f}:P{u*.17f+7,v*.075f};
        auto N=[&](float f,float o){float k=ss(.75f,.28f,f*fp);return k>0?k*field.n(q.x*f+o,q.y*f+o*1.7f):0.f;};
        float B[24];
        auto octaves=[&](int o,F8 x,F8 y)LANES_FN{F8 k;memcpy(&k,left+o,32);k*=Noise::n8(x,y);memcpy(B+o,&k,32);};
        for(int o=0;o<16;o+=8){
            F8 f,at;memcpy(&f,hz+o,32);memcpy(&at,shift+o,32);
            octaves(o,q.x*f+at,q.y*f+at*1.7f);
        }
        // Three more octaves, the pits, and where scars may fall.
        P scars[3];for(int k=0;k<3;k++)scars[k]=rot(q,k==0?.32f:k==1?-.55f:1.15f);
        const F8 rest=Noise::n8(F8{q.x*1300+91,q.x*37+97,q.x*63+120,q.x*1500+q.y*1300,q.x*19,q.x*19+57,q.x*19+2*57},
                                F8{q.y*1300+91*1.7f,q.y*37+97*1.7f,q.y*63+120*1.7f,q.y*1500-q.x*1300+73,q.y*19,q.y*19+13,q.y*19+2*13});
        for(int k=0;k<3;k++)B[16+k]=left[16+k]*rest[k];
        const float warpX=2.5f*B[B120],warpY=3.f*B[B90];
        const F8 cuts=Noise::n8(F8{q.x*760+warpX,scars[0].x*26,scars[1].x*(26+9)+31,scars[2].x*(26+9*2)+2*31},
                                F8{q.y*2900+warpY,scars[0].y*520.f,scars[1].y*520.f,scars[2].y*330.f});
        float low=.50f*B[B7]+.30f*B[B17]+.20f*B[B41];
        float mid=.50f*B[B92]+.30f*B[B214]+.20f*B[B490];
        float tiny=.55f*B[B1050]+.45f*B[B2400];
        V pigment=mix(V{.0125f,.0155f,.0255f},V{.050f,.058f,.080f},clamp(.40f+.85f*low+.42f*mid+.18f*tiny));
        // Close to the lens the hide resolves into fine ridges, pits and nicks.
        float ridge=(B[B3600]+.6f*B[B5600])*.5f,pit=ss(.30f,.85f,rest[3]*.7f+.5f*B[B3300])*.45f*ss(.75f,.28f,1990*fp);
        float grainy=cuts[0]*ss(.75f,.28f,2900*fp);
        n.x+=.13f*ridge+.05f*grainy;n.y+=.16f*B[B3100]+.17f*grainy-.30f*pit;
        pigment*=1+.34f*ridge+.22f*grainy-.55f*pit;
        float line=0,groovy=0,plates=0,edge=0;
        n.x+=.10f*mid+.055f*tiny+.10f*B[B33];n.y+=.10f*B[B120b]+.055f*B[B1300]+.10f*B[B37];
        if(part==BODY){
            float seam=v-lip(u),mouth=ss(.235f,.195f,u);
            // White below: it follows the jaw, climbs the flank behind the
            // flipper and runs out along the keel. Its edge is torn, not drawn.
            float flank=1.13f-1.10f*expf(-sq((u-.365f)/.125f));
            float margin=mix(lip(u)+.17f,flank,ss(.165f,.27f,u));
            float tear=abs(field.n(u*150+v*9,3.1f+v*5.f))+.6f*abs(field.n(u*390-v*14+9,v*11))+.35f*abs(field.n(u*900,v*26));
            float boundary=margin+.05f*sinf(31*u)+.20f*low+.09f*mid-(.080f*tear-.035f)*ss(.20f,.30f,u);
            plates=ss(boundary-.022f,boundary+.040f+.10f*ss(.30f,.17f,u),v)*ss(.93f,.80f,u)*ss(.004f,.03f,u);
            // Pleats are uneven: they wander, crowd, run into each other and give
            // out toward the navel. Finer than three pixels they are only a tone.
            const float run=(v-(1.19f-.55f*ss(.31f,.095f,u))*.54f+u*1.37f+.032f*sinf(21*u)+.012f*low)*17.f;
            const float groove=fract(run+.62f*field.n(u*6.5f+2,run*.23f)+.30f*field.n(u*17+9,run*.51f));
            const float last=.36f+.13f*rnd(hash32(uint32_t(int(floorf(run*.5f))+400))),keep=ss(last+.07f,last-.05f,u)*ss(1.7f,4.2f,.0059f/fp);
            const float deep=keep*plates*(.60f+.55f*field.f(run*.37f,u*3));
            groovy=ss(.24f,.02f,abs(groove-.5f))*deep;
            V belly=mix(V{.080f,.098f,.106f},V{.235f,.265f,.262f},clamp(.46f+.85f*low+.45f*mid+.25f*tiny+.3f*grainy));
            belly*=1-.50f*groovy-.10f*plates*ss(.42f,.30f,u)*ss(4.2f,1.7f,.0059f/fp);
            pigment=mix(pigment,belly,plates);
            n.y+=deep*.46f*sinf(TAU*groove)*(1-.3f*groovy);
            line=mouth*(bell((seam+.0035f)*42)+.35f*bell((seam-.045f)*22));
            pigment*=1-.9f*line;
            n.y-=mouth*.55f*bell((seam-.07f)*26);
            // Growths gather on the chin, the rostrum and behind the blowhole.
            float place=ss(.075f,.015f,u)*ss(-.1f,.7f,v)+.55f*ss(.05f,.12f,u)*ss(.26f,.16f,u)*ss(-.35f,-.9f,v);
            if(place>.02f){
                // Crusted colonies: sparse, irregular, mostly the colour of the skin.
                float colony=ss(.05f,.42f,field.n(q.x*52+5,q.y*52+2)+.5f*N(120,7));
                P w=P{q.x,q.y}*215+P{N(310,3),N(310,8)}*.30f;
                P g=barnacle(w,11,.80f*clamp(place)*colony);float chalk=.45f+.55f*clamp(.5f+N(700,2));
                pigment=mix(pigment,V{.185f,.172f,.112f}*chalk,.80f*max(g.x,g.y));pigment*=1-.30f*g.y;
                n.y-=.55f*(g.x-.5f*g.y)*(.5f+N(400,9));
            }
            // Lone round barnacles, scattered over the head and the back.
            if(v<.05f&&u<.72f){
                const float cling=ss(.05f,-.35f,v)*ss(.72f,.45f,u)*ss(-.10f,.35f,field.n(q.x*17+4,q.y*17+9))*(1-.9f*bell((u-.231f)/.03f)*ss(-.6f,-.1f,v));
                P g=barnacle(P{q.x*150+.20f*N(300,3),q.y*150+.20f*N(300,8)},77,.34f*cling);
                const float crust=max(g.x,g.y),pock=ss(.1f,.5f,N(620,7)+.5f*N(1500,2));
                pigment=mix(pigment,V{.200f,.182f,.105f}*(.60f+.7f*clamp(.5f+N(410,2))),.78f*crust*(1-.35f*pock));
                pigment*=1-.22f*g.y;n.y-=.40f*(g.x-.4f*g.y)+.25f*crust*pock;
            }
            edge=ss(-.48f,-1.33f,v)*ss(.18f,.39f,u);
            P e=eyeAt(x,y);float far=e.x*e.x*.4f+e.y*e.y;
            if(far<14){
                const float k=.02f;const Lid lid=relief(e,k);float h=lid.h[0],on=ss(14,7,far);
                on*=seen;
                float dx=(lid.h[1]-h)/k,dy=(lid.h[2]-h)/k;
                n.x-=dx*.95f*on;n.y-=dy*.95f*on;
                pigment*=1-.62f*on*clamp(lid.fold);
            }
        }else{
            float white=0;
            if(part==FLIPPER){
                // Pale leaf, dark at the root, with ink blots down the middle.
                float blot=ss(.02f,.20f,field.n(u*13+a.phase*0+2,v*2.1f+5)+.5f*field.n(u*31,v*4.6f)-.34f+.42f*expf(-sq((u-.52f)/.26f)-sq((v+.05f)/.42f)));
                white=(.92f-.9f*blot)*ss(.02f,.17f,u+.10f*mid);
            }
            if(part==FLUKE)white=.75f*ss(.22f,.42f,field.n(u*7+3,v*3+1)+.4f*mid)*ss(.10f,.35f,u)*ss(.98f,.80f,u);
            pigment=mix(pigment,V{.235f,.265f,.262f}*(.80f+.4f*mid),white);
            if(n.z<0)n=n*(-1);
            if(part==FLIPPER){V root=turned({0,.39f,.92f});if(root.z<0)root=root*(-1);n=norm(mix(root,n,ss(.02f,.26f,u)));}
            if(part==DORSAL){V back=turned({0,-.92f,.39f});if(back.z<0)back=turned({0,-.92f,-.39f});n=norm(mix(back,n,ss(.26f,.72f,v)));pigment*=.86f+.14f*ss(.9f,.3f,v);}
        }
        // Healed scratches: long, thin and in families of a common direction.
        for(int k=0;k<3;k++){
            float f=(k==2?330.f:520.f),fade=ss(.8f,.3f,f*fp);
            float cut=cuts[1+k],where=rest[4+k];
            float scar=ss(.93f,1.f,cut)*ss(.30f,.62f,where)*fade;
            pigment+=V{.050f,.066f,.072f}*(scar*(1-plates*.7f));
        }
        float patch=.35f*ss(.30f,.62f,low+.45f*mid+.25f*B[B63])*(1-plates);
        pigment+=V{.055f,.078f,.086f}*patch;
        n=norm(n);if(n.z<0)n.z=-n.z;
        return light(part,n,uv,pigment,x,y,groovy,line,edge);
    }
    V light(Part part,V n,P uv,V pigment,float x,float y,float crease,float line,float edge){
        float u=uv.x;V color;
        float rim=powf(1-clamp(n.z),3.2f);
        float hide=(1-.55f*crease)*(1-.85f*line);
        // Under water: blue from the surface with moving caustics, green
        // from the streets below, and the beacon through the swell.
        float up=clamp(-n.y*.78f+.22f),down=clamp(n.y*.80f+.16f);
        float depthLight=c.shot==2?.40f:c.shot==4?1.f:c.shot==6?.62f*mix(.66f,1.f,p.day):.80f;
        float net=p.net(P{x+.30f*y+c.now*L*.020f,y*1.25f-.2f*x}*(1/(L*.046f)));
        float key=(.42f+2.1f*net*ss(.22f,.80f,up))*up;
        into=V{.34f,.92f,1.18f}*(1.55f*depthLight*key)+V{.05f,.12f,.16f}*(.75f+.4f*n.z);
        color=pigment*into;
        // While the city is still out of sight only a part of its light gets up to her,
        // with a touch of amber in it from the forges.
        const float early=(c.glow-c.city)*(c.shot==4?.27f:.42f),city=c.city*(c.shot==4?1.05f:c.shot==6?.52f:.95f)+early;
        const V streets=V{.16f,1.05f,.62f}*(2.1f*city*down)+V{1.20f,.36f,.03f}*(2.2f*early*down*bell((x-560)/200)*ss(480,860,y));
        color+=pigment*streets;into+=streets;
        float s=powf(clamp(dot(n,norm(V{.10f,-.80f,.60f}))),20);
        color+=V{.16f,.46f,.56f}*(s*(.10f+.65f*net)*depthLight*hide);
        color+=V{.07f,.26f,.33f}*(rim*(.12f+.75f*up)*depthLight);
        color+=V{.03f,.33f,.19f}*(rim*down*city*.95f);
        if(c.shot==2){
            float back=powf(1-clamp(n.z),2.2f)*clamp(-n.y*.9f+.25f*n.x+.1f);
            color+=V{.95f,.52f,.20f}*(.36f*back*(.5f+.5f*c.power)*bell((x-1330)/420)*(.5f+1.2f*net));
            // The bright disc overhead rims her back and fills the raised fin.
            color+=V{.16f,.42f,.50f}*(powf(1-clamp(n.z),1.7f)*clamp(-n.y*.9f+.25f)*(.45f+.9f*net));
            color+=pigment*V{.30f,.85f,1.05f}*(.42f*clamp(.35f-n.y*.5f));into+=V{.30f,.85f,1.05f}*(.42f*clamp(.35f-n.y*.5f));
        }
        if(c.shot==6&&a.among>0){
            // The one close to the lens, over the lit city: pale pleats and flippers from the streets below, a
            // cold edge from the surface, and the searchlights that slide along her as she crosses them.
            const float pale=clamp(1.8f*(pigment.x+pigment.y+pigment.z)/3),beamed=bell((x+.35f*y-620)/90)+bell((x-.30f*y-1010)/110);
            color+=pigment*V{.55f,1.25f,1.15f}*((.40f+.9f*down)*pale*hide+1.1f*beamed*(.3f+.7f*n.z));
            color+=V{.10f,.40f,.52f}*(powf(1-clamp(n.z),2.4f)*(.25f+.75f*up)*(.6f+.6f*net));
        }
        // The call reaches her: warm light rakes the brow on every note.
        float warm=c.shot==4?c.answer*.20f:c.shot==6?.5f*c.flash:c.shot==2?.32f*c.power:0;
        float rake=clamp(dot(n,norm(V{.55f,-.62f,.52f})));
        color+=(pigment*V{1,.52f,.20f}*(3.1f*rake)+V{1,.55f,.22f}*(.10f*powf(rake,9)))*(warm*(.5f+1.1f*net));into+=V{1,.52f,.20f}*(3.1f*rake*warm*(.5f+1.1f*net));
        const float dim=part==FLIPPER?.60f+.40f*ss(.02f,.5f,u):part==FLUKE?.42f+.30f*ss(0,.6f,u):1;
        if(part==FLIPPER||part==FLUKE)color*=dim;
        (void)edge;
        // With Scatter only what the surface throws back stays here. The rest goes into the skin
        // through one half of the pigment, and `run` lets it out again through the other.
        if(Scatter::on){color+=pigment*into*-dim;colour={sqrtf(max(0.f,pigment.x)),sqrtf(max(0.f,pigment.y)),sqrtf(max(0.f,pigment.z))};into=into*colour*(dim*(1-murk()));}
        return veil(color,y);
    }
    // Aerial perspective through air or water.
    float murk()const{return c.shot==2?.34f:c.shot==4?.035f:.20f+.16f*clamp((900-L)/700)+(c.shot==6?a.among<-900?.16f:a.among>0?-.04f:.13f:0);}
    V veil(V color,float y)const{
        const float k=murk();
        V water=mix(V{.0045f,.030f,.045f},V{.006f,.090f,.060f},(c.city+.5f*(c.glow-c.city))*ss(330,816,y));
        if(c.shot==6)water*=p.day;
        return mix(color,water,k);
    }
    void triangle(const Vertex& a,const Vertex& b,const Vertex& d,Part part){
        P o=a.pos.xy(),ab=b.pos.xy()-o,ad=d.pos.xy()-o;
        float det=ab.x*ad.y-ab.y*ad.x;
        if(abs(det)<1e-6f)return;
        // The far side of a closed body is never seen.
        if(part==BODY&&a.n.z<-.02f&&b.n.z<-.02f&&d.n.z<-.02f)return;
        float inv=1.f/det;
        int left=max(0,int(floorf(o.x+min({0.f,ab.x,ad.x})))),right=min(W-1,int(o.x+max({0.f,ab.x,ad.x})));
        int top=max(0,int(floorf(o.y+min({0.f,ab.y,ad.y})))),bottom=min(H-1,int(o.y+max({0.f,ab.y,ad.y})));
        for(int j=top;j<=bottom;j++)for(int i=left;i<=right;i++){
            P v={i+.5f-o.x,j+.5f-o.y};
            float l=(v.x*ad.y-v.y*ad.x)*inv,r=(v.y*ab.x-v.x*ab.y)*inv,q=1-l-r;
            if(l<-.0001f||r<-.0001f||q<-.0001f)continue;
            int id=j*W+i;
            float z=a.pos.z*q+b.pos.z*l+d.pos.z*r;
            if(z<depth[id])continue;
            P uv=a.uv*q+b.uv*l+d.uv*r;
            V shade=material(part,norm(a.n*q+b.n*l+d.n*r),uv,(i+X0)/S,(j+Y0)/S);
            const float over=part==FLIPPER&&z>0&&uv.x<.09f&&depth[id]>-1e5f?ss(.01f,.09f,uv.x):1;
            if(over<1)shade=mix(ink[id],shade,over);
            depth[id]=z;ink[id]=shade;
            if(Scatter::on){lit[id]=over<1?mix(lit[id],into,over):into;root[id]=over<1?mix(root[id],colour,over):colour;}
        }
    }
    template<class F>void mesh(Part part,int nu,int nv,float first,float last,float bottom,float top,F fn){
        vector<Vertex> vertices((nu+1)*(nv+1));
        auto at=[&](int i,int j)->Vertex&{return vertices[std::clamp(i,0,nu)*(nv+1)+std::clamp(j,0,nv)];};
        for(int i=0;i<=nu;i++)for(int j=0;j<=nv;j++){
            float u=mix(first,last,float(i)/nu),v=mix(bottom,top,float(j)/nv);
            auto& e=at(i,j);
            e.uv={u,v};e.pos=fn(u,v)*S;e.pos.x-=X0;e.pos.y-=Y0;
        }
        for(int i=0;i<=nu;i++)for(int j=0;j<=nv;j++){
            auto &vertex=at(i,j);
            V du=at(i+1,j).pos-at(i-1,j).pos,dv=at(i,j+1).pos-at(i,j-1).pos;
            vertex.n=norm(cross(dv,du));
            if(i&&j){
                triangle(at(i-1,j-1),at(i-1,j),vertex,part);
                triangle(at(i-1,j-1),vertex,at(i,j-1),part);
            }
        }
    }
    // A whale's eye: small, dark, deep in folded skin, with a broad
    // horizontal pupil. In close-up its wet surface carries the whole story:
    // the bright sea above, the beacon's flash, and the first city lights.
    // The same cornea, blink, city reflection and optic for the raster and ray paths.
    void shadeEye(V& col,P v,const Pyramid& before,const V* reflected=nullptr)const{
        const V skin=col;
        const float a=L*EYE;
        float blink=ss(23.10f,23.28f,t)*ss(23.66f,23.38f,t);
        float open=1-.97f*blink;
        float wide=1+.10f*c.answer+.75f*c.near;      // it opens as the lens goes in
            // Lid opening: a rounded slot, drooping toward the outer corner.
            float px0=v.x*.80f,half=(.66f*powf(max(0.f,1-px0*px0),.60f)-.05f*px0)*open*wide;
            float mid=.05f*sinf(v.x*1.2f)-.02f+.16f*blink;
            float over=(v.y-mid+half),below=(mid+half*.92f-v.y);
            float inside=min(over,below);
            col*=1-.55f*ss(.0f,.16f,-inside)*0-.50f*expf(-sq((inside+.01f)/.075f));
            // Wet rim of the lid.
            col+=(V{.16f,.34f,.40f}+V{.40f,.20f,.07f}*c.answer)*((.22f+.40f*ss(-.3f,.6f,field.n(v.x*5.5f+2,c.now*.7f)))*expf(-sq((inside+.050f)/.020f))*ss(.55f,-.5f,v.y)*ss(1.3f,.8f,abs(v.x))*ss(.12f,.55f,open));
            if(inside>0&&abs(v.x)<1.25f){
                P gaze={.17f+.055f*cosf(.81f*t)+.05f*c.answer,.02f+.030f*sinf(t*.9f)};
                P f=v-gaze;f.y-=mid*.4f;
                float r=len(f)/.70f,ang=atan2f(f.y,f.x);
                float fibre=.5f+.5f*field.n(ang*23,r*2.2f+3)+.35f*field.n(ang*61+5,r*4);
                V iris=mix(V{.022f,.018f,.015f},V{.098f,.080f,.060f},clamp(fibre))*(.55f+.75f*ss(.3f,.95f,r));
                iris=iris*(V{1,1,1}+V{3.0f,1.15f,.10f}*c.answer)+V{.004f,.018f,.014f}*(c.city*fibre);
                float limbus=ss(.80f,1.0f,r);
                V sclera=V{.016f,.013f,.012f}*(1-.4f*abs(v.x));
                V ball=mix(iris*(1-.75f*limbus),sclera*.55f,ss(.95f,1.04f,r));
                // The pupil is a horizontal bar with a sagging upper edge.
                // As the eye becomes the lamp it draws together into the round middle of the lens, and lights up.
                const float round=ss(0,.6f,c.turning),glass=ss(.35f,1,c.turning),shut=1-.34f*c.answer;
                P e={(f.x+.010f*round)/mix(.44f,.132f,round),(f.y-.035f*(1-round)*cosf(f.x*5)+.078f*round)/mix(.21f*shut,.132f,round)};
                ball=mix(mix(V{.0016f,.0022f,.0030f},V{.80f,.36f,.085f},ss(.45f,1,round)),ball,ss(.90f,1.10f,sqrtf(sq(e.x)+sq(e.y))));
                // Light falling on a sphere, plus the shadow of the lid.
                ball*=(.30f+.85f*ss(-.1f,.55f,over))*(.55f+.45f*ss(0,.25f,below))*(.75f+.5f*ss(.5f,-.6f,v.y));
                // Cornea: the environment, compressed. Normal from the curve.
                V nrm=norm(V{v.x*.60f,v.y*.88f,1});
                float ref=.05f+.65f*powf(max(0.f,1-nrm.z),1.5f);
                float wob=.05f*sinf(c.now*2.1f+v.x*4);
                // The bright disc of the surface, small and curved high on the eye.
                P disc={(v.x+.06f+.10f*v.y)/.66f,(v.y+.40f+.16f*sq(v.x))/.17f};
                float sea=(1-round)*ss(1.12f+wob,.66f+wob,len(disc))*(.45f+1.5f*this->p.net({v.x*.8f+c.now*.1f,v.y*2}));
                ball+=V{.10f,.33f,.42f}*(sea*(.45f+ref)*.62f);
                // A warm square of light: the optic, seen as she sees it.
                // It ends as the glint on the lamp's glass, smaller and higher.
                P b={(v.x-gaze.x+mix(.40f,.20f,round))/mix(.092f,.045f,round),(v.y-mix(0.f,gaze.y,round)+mix(.22f,.26f,round))/mix(.125f,.045f,round)};
                float panel=expf(-powf(b.x*b.x+b.y*b.y,1.6f));
                ball+=V{1,.60f,.24f}*(panel*(.28f+4.2f*c.answer));
                ball+=V{1,.62f,.28f}*((1-round)*c.answer*.30f*expf(-sq((v.y+.22f)/.05f)-sq((v.x-gaze.x+.40f)/.62f)));
                // The drowned city, wrapped round the lower half of the cornea. It is the very one that
                // the lens goes down to later, and as in any mirror its left is on the right.
                if(c.city>0){
                    const float bend=1+.42f*sq(v.x),X=(v.x-gaze.x)*bend,base=.47f-.24f*sq(v.x),yy=(base-v.y)*(1+.25f*sq(v.x));
                    const float wave=.006f*field.n(v.x*5+c.now*.5f,v.y*7-c.now*.3f);
                    V town=reflected?*reflected:before.at(840-(X+wave)*690,727-(yy+wave)*690,690*bend/(a*S));
                    const float in=ss(.51f,.30f,yy)*ss(-.20f,-.04f,yy);town=town*(2.4f*in);
                    const float left=c.city*(1-round);      // the city goes out as the lamp comes on
                    const float over=left*ss(1.2f,.8f,abs(v.x));ball=ball*(1-.86f*over*in)+town*over;
                }
                if(glass>0){
                    // The very glass of the lamp, seen from a little below, with a lens square on us.
                    const P q=(v-gaze)/.70f;const float up=.111f,z=sqrtf(max(0.f,1-dot(q,q)));
                    static const Scene none;Rig g;g.lamp=.45f;const Shader shader{none,g,1};
                    const V n={q.x,-q.y*cosf(up)-z*sinf(up),z*cosf(up)-q.y*sinf(up)};
                    V lens=shader.glassPanel(norm(n),{0,sinf(up),-cosf(up)},.01f)*V{.62f,.40f,.19f}*ss(0,.35f,z);   // through the rain-wet outer glass it is this much deeper
                    lens+=V{1,.92f,.80f}*(1.6f*expf(-powf(b.x*b.x+b.y*b.y,1.2f)));
                    ball=mix(ball,mix(V{.006f,.010f,.014f},lens,ss(1.01f,.985f,len(q))),glass);
                }
                if(c.shot!=4)ball*=c.shot==2?.42f:.60f;
                col=mix(col,ball,ss(0,.045f,inside));
            }
            if(seen<1)col=mix(skin,col,seen);
    }
    void eye(){
        P center=orbit;
        float a=L*EYE;
        if(seen<=0||center.x<-6*a||center.x>WIDTH+6*a||center.y>HEIGHT+6*a||center.y<-6*a)return;
        static const Pyramid none;const Pyramid& before=c.city>0?Plate::before(this->p.cache):none;
        int i0=max(0,int((center.x-6*a)*S)-X0),i1=min(W,int((center.x+6*a)*S)-X0),j0=max(0,int((center.y-4*a)*S)-Y0),j1=min(H,int((center.y+4*a)*S)-Y0);
        for(int j=j0;j<j1;j++)for(int i=i0;i<i1;i++){
            float x=(i+.5f+X0)/S,y=(j+.5f+Y0)/S;
            V& col=ink[j*W+i];
            P v=eyeAt(x,y);
            shadeEye(col,v,before);
        }
    }
    void run(float scale=0){
        // The closer the lens, the more exactly the eye has to be where it is wanted.
        if(c.near>0)a.nose=a.nose+(c.iris-body(.231f,.158f).xy())*c.near;
        // Bounds from the spine and both sets of fins.
        P lo={1e6f,1e6f},hi={-1e6f,-1e6f};
        auto grow=[&](V q){lo={min(lo.x,q.x),min(lo.y,q.y)};hi={max(hi.x,q.x),max(hi.y,q.y)};};
        for(int i=0;i<=40;i++){
            float k=i/40.f;for(int q=0;q<8;q++)grow(body(k*.939f,q*PI/4-PI/2));grow(dorsal(k,1));
            for(int side:{-1,1})for(int e:{-1,0,1}){grow(fin(k,e,side));grow(fluke(k,.5f+.5f*e,side));}
        }
        orbit=body(.231f,.158f).xy();
        seen=ss(.10f,.45f,turned({0,-.12f,.99f}).z);squash=max(.35f,turned({1,0,0}).x);
        float q=c.shot==4?1.35f:2;S=scale>0?scale:p.s*q;fp=1/(L*S);bands();
        // Of a part of the picture no more than what is in it, and a little beside that.
        const P from=p.close()?P{max(0.f,-p.ox-6),max(0.f,-p.oy-6)}:P{},to=p.close()?P{p.w*p.px-p.ox+6,p.h*p.px-p.oy+6}:P{WIDTH,HEIGHT};
        X0=max(int(from.x*S),int((lo.x-6)*S));Y0=max(int(from.y*S),int((lo.y-6)*S));
        W=min(int(to.x*S),int((hi.x+6)*S))-X0;H=min(int(to.y*S),int((hi.y+6)*S))-Y0;
        if(W<=0||H<=0)return;
        depth.assign(size_t(W)*H,-1e6f);ink.assign(size_t(W)*H,V{});
        if(Scatter::on){lit.assign(size_t(W)*H,V{});root.assign(size_t(W)*H,V{});}
        for(int face:{-1,1})mesh(FLIPPER,96,20,0,1,-1,1,[&](float u,float v){return fin(u,v,-1,face);});
        for(int face:{-1,1})mesh(DORSAL,40,24,0,1,0,1,[&](float u,float v){return dorsal(u,v,face);});
        for(int side:{-1,1})mesh(FLUKE,96,18,0,1,0,1,[&](float u,float v){return fluke(u,v,side);});
        mesh(BODY,420,220,0,.939f,-PI*.5f,PI*1.5f,[&](float u,float v){return body(u,v);});
        for(int face:{-1,1})mesh(FLIPPER,120,24,0,1,-1,1,[&](float u,float v){return fin(u,v,1,face);});
        if(Scatter::on){const vector<V> out=Scatter::skin(lit,depth,W,H,L*S/METRES);for(size_t i=0;i<ink.size();i++)ink[i]+=out[i]*root[i];}
        eye();
    }
    // Area-average the layer onto the plate. `keep` can clip at a waterline.
    template<class K> void lay(K keep){
        if(W<=0||H<=0)return;
        const float k=S/p.s,X=X0+p.ox*S,Y=Y0+p.oy*S;
        int x0=max(0,int(X/k)),x1=min(p.w,int((X+W)/k)+1),y0=max(0,int(Y/k)),y1=min(p.h,int((Y+H)/k)+1);
        for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){
            float m=keep((i+.5f)*p.px-p.ox,(j+.5f)*p.px-p.oy);if(m<=0)continue;
            V sum;float cover=0,total=0;
            float ax=i*k-X,bx=ax+k,ay=j*k-Y,by=ay+k;
            for(int y=int(floorf(ay));y<by;y++)for(int x=int(floorf(ax));x<bx;x++){
                float area=(min(bx,x+1.f)-max(ax,float(x)))*(min(by,y+1.f)-max(ay,float(y)));
                if(area<=0)continue;
                total+=area;
                if(x<0||y<0||x>=W||y>=H||depth[y*W+x]<-1e5f)continue;
                sum+=ink[y*W+x]*area;cover+=area;
            }
            if(cover>0){V& d=p.pix(i,j);d=mix(d,sum/cover,m*cover/total);}
        }
    }
};

void Plate::whale(Whale a){
    if(a.gone>=1)return;
    Rorqual animal(*this,a);animal.run();
    // In the city she goes between the houses: what stands nearer than she swims hides her.
    if(c.shot==6){const vector<float>& off=a.among<-900?hid:fore;
        animal.lay([&](float x,float y){const int i=column(x),j=int((y+oy)*s);return ss(-2,10,y-lap(x))*(off.empty()||i<0||j<0||i>=w||j>=h?1.f:1-off[size_t(j)*w+i])*(1-a.gone);});}
    else animal.lay([](float,float){return 1.f;});
}
