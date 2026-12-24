#pragma once
#include "plate.h"
#include <omp.h>
// The title sign. The owner drew it as a WebGL page, "Second Sea, ray-marched":
// cast letters with brass and patina panels, rivets, barnacles and torn plate.
// The outlines, tables and formulas here are that page's, in its own units: one
// unit is a pixel of the original logo, x to the right and y up. The page solves
// its running water step by step. A frame of this film cannot lean on the frame
// before it, so here the water is worked out from the clock.
struct Sign {
    static constexpr int W=3600,H=600;                              // letter maps, three texels to a unit
    static constexpr float X0=-600,Y0=-100,BW=1200,BH=200,BACK=-38,STEP=BW/W;
    static inline const V KEY=norm(V{-.52f,.60f,.61f});             // key light, high on the left
    struct Level {int w,h;vector<F4> p;};
    typedef vector<Level> Maps;
    // relief: distance to the outline, height, normal x and y
    // paint:  square root of the colour, metalness
    // finish: roughness, occlusion, key shadow, overhang of the growth
    Maps relief,paint,finish;
    struct Lip {float x,y;uint32_t id;float drop=1e4f;};            // drop: how far down the next metal is
    vector<Lip> lips;                                               // the low points where water gathers and falls

    // ---- the page's own hash and noise
    static float h21(P p){
        V q={fract(p.x*.1031f),fract(p.y*.1031f),fract(p.x*.1031f)};float d=q.x*(q.y+33.33f)+q.y*(q.z+33.33f)+q.z*(q.x+33.33f);
        q=q+V{d,d,d};return fract((q.x+q.y)*q.z);
    }
    static P h22(P p){
        V q={fract(p.x*.1031f),fract(p.y*.1030f),fract(p.x*.0973f)};float d=q.x*(q.y+33.33f)+q.y*(q.z+33.33f)+q.z*(q.x+33.33f);
        q=q+V{d,d,d};return {fract((q.x+q.y)*q.z),fract((q.x+q.z)*q.y)};
    }
    static float vn(P p){
        P i={floorf(p.x),floorf(p.y)},f=p-i;
        auto ease=[](float x){return x*x*x*(x*(x*6-15)+10);};f={ease(f.x),ease(f.y)};
        return mix(mix(h21(i),h21(i+P{1,0}),f.x),mix(h21(i+P{0,1}),h21(i+P{1,1}),f.x),f.y);
    }
    static P turn(P p){return {1.6f*p.x-1.2f*p.y,1.2f*p.x+1.6f*p.y};}
    static P add(P p,float k){return {p.x+k,p.y+k};}
    static float fbm(P p){float a=.5f,s=0;for(int i=0;i<5;i++){s+=a*vn(p);p=add(turn(p),17.3f);a*=.5f;}return s/.97f;}
    static float fbm3(P p){return (.5f*vn(p)+.25f*vn(add(turn(p),7))+.125f*vn(add(turn(turn(p)),19)))/.875f;}

    // ---- outlines
    struct Glyph {vector<vector<P>> loop;P lo={1e9f,1e9f},hi={-1e9f,-1e9f};};
    vector<Glyph> glyph;
    void outlines(){
        static const P upper[]={
       {-466,53},{-474,62},{-486,70.5f},{-500,75.5f},{-514,76},{-528,72},{-539,64},{-546,53},{-549,42},{-547,31},
       {-542,21},{-534,11},{-524,1.5f},{-513,-8},{-503,-17},{-496.5f,-26},{-495,-35},{-500,-42},{-508,-44.5f},
       {-517,-42},{-525,-34},{-531,-24}};
        static const P lower[]={
       {-555,-39},{-549,-50},{-539,-60},{-525,-67},{-508,-70},{-491,-69},{-477,-62.5f},{-467.5f,-52},
       {-463.5f,-38},{-465.5f,-24},{-472,-10.5f},{-481.5f,2},{-492.5f,13},{-503.5f,22},{-512,30},{-516.5f,38},
       {-514,45},{-506,49},{-497,46},{-488,38}};
        auto spline=[](const P* p,int n,vector<P>& out){
            auto at=[&](int i){return p[std::clamp(i,0,n-1)];};
            for(int i=0;i<n-1;i++)for(int k=0;k<6;k++){
                float t=k/6.f;P a=at(i-1),b=at(i),c=at(i+1),d=at(i+2);
                out.push_back((b*2+(c-a)*t+(a*2-b*5+c*4-d)*(t*t)+(b*3-a-c*3+d)*(t*t*t))*.5f);
            }
            out.push_back(p[n-1]);
        };
        auto arc=[](vector<P>& out,float x,float y,float r,float a,float b,int n){
            for(int i=0;i<=n;i++){float t=(a+(b-a)*i/n)*PI/180;out.push_back({x+r*cosf(t),y+r*sinf(t)});}
        };
        auto put=[&](vector<vector<P>> loops,float dx=0){
            Glyph g;for(auto& l:loops)for(P& p:l){p.x+=dx;g.lo={min(g.lo.x,p.x),min(g.lo.y,p.y)};g.hi={max(g.hi.x,p.x),max(g.hi.y,p.y)};}
            g.loop=std::move(loops);glyph.push_back(std::move(g));
        };
        vector<P> s;spline(upper,std::size(upper),s);spline(lower,std::size(lower),s);
        const vector<P> e={{-451,-69},{-451,75},{-372,75},{-372,43.5f},{-424,43.5f},{-424,22},{-372,22},{-372,-8},{-424,-8},{-424,-38},{-372,-38},{-372,-69}};
        vector<P> c,o,hole,d={{66,-69},{66,75}},eye={{93,-42},{93,47}};
        arc(c,-286.5f,3.5f,73.5f,36.8f,323.2f,110);arc(c,-286.5f,3.5f,42.3f,327,31.5f,80);
        arc(o,-152.5f,3.5f,72.5f,0,357,119);arc(hole,-152.5f,3.5f,41,0,356,89);
        arc(d,108,3,72,90,-90,80);arc(eye,106.5f,2.5f,44.5f,90,-90,60);
        put({s});put({e});put({c});put({o,hole});
        put({{{-68,-69},{-68,75},{-38,75},{12.6f,-10},{12.6f,75},{45.6f,75},{45.6f,-69},{15,-69},{-35.6f,14},{-35.6f,-69}}});
        put({d,eye});put({s},785);put({e},786.6f);
        put({{{421,-69},{472,75},{502,75},{555.6f,-69},{523.6f,-69},{513.5f,-40},{461.5f,-40},{451,-69}},{{468,-15.6f},{488,37},{506.4f,-15.6f}}});
    }
    struct Edge {P a,v;float inv,len;};
    // Signed distance to the nearest letter. `ink` says which letter covers the
    // point. At a corner the longer perpendicular wins, which mitres the bevel.
    static float distance(P p,int ink,const vector<Glyph>& glyph,const vector<vector<Edge>>& edge){
        float best=1e4f;
        for(size_t l=0;l<glyph.size();l++){
            const Glyph& g=glyph[l];float far=len(P{max(0.f,max(g.lo.x-p.x,p.x-g.hi.x)),max(0.f,max(g.lo.y-p.y,p.y-g.hi.y))});
            if(far>44||far>best){best=min(best,far);continue;}
            float d=1e8f,line=0;
            for(const Edge& e:edge[l]){
                P w=p-e.a,k=w-e.v*clamp(dot(w,e.v)*e.inv);float k2=dot(k,k);
                if(k2<d-1e-3f){d=k2;line=abs(e.v.x*w.y-e.v.y*w.x)/e.len;}
                else if(k2<d+1e-3f)line=max(line,abs(e.v.x*w.y-e.v.y*w.x)/e.len);
            }
            d=sqrtf(d);best=min(best,ink==int(l)+1?-min(d,max(line,d*.34f)):d);
        }
        return best;
    }
    static float beads(P p,float g){                                // the gravelly crust between barnacles
        P id={floorf(p.x/g),floorf(p.y/g)};float h=0;
        for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
            P j=id+P{float(x),float(y)},r=h22(j);float R=g*(.42f+.34f*h21(add(j,3.7f)));
            float q=len(p-P{(j.x+.15f+.7f*r.x)*g,(j.y+.15f+.7f*r.y)*g});if(q<R)h=max(h,sqrtf(R*R-q*q)*(.75f+.5f*r.x));
        }
        return h;
    }
    static constexpr float RIVET[][3]={
       {-532,-48,6.6f},{-432.4f,56.4f,6.6f},{-387.6f,57,6.6f},{-389.4f,7.6f,6.6f},{-432.6f,-53,6.6f},
       {-254.6f,51.4f,6.6f},{-250.4f,-44,6.6f},{-51,56.4f,6.6f},{29,56.4f,6.6f},{-51.6f,-52,6.6f},
       {28.6f,-52,6.6f},{23.4f,21,2.4f},{24,8,2.4f},{35.6f,1.4f,2.4f},{81.6f,56.4f,6.6f},{82,-52,6.6f},
       {155,-28.4f,5.8f},{87.6f,-5.4f,2.4f},{87.6f,-16.8f,2.4f},{72,7,2.6f},{72,-24.4f,2.6f},{253,-45,6.6f},
       {352,57,6.6f},{398.6f,58,6.6f},{398.6f,8,6.6f},{352.6f,-52,6.6f},{345,13.6f,2.4f},{357.4f,-.4f,2.4f},
       {356.6f,-11.4f,3.3f},{364.5f,-9,2.4f},{488,56.4f,6.6f},{440.6f,-52,6.6f},{533.4f,-52,6.6f},{503,13,2.4f},
       {509,-2,2.4f}};
    static constexpr float SHELL[][4]={                             // barnacles; a negative radius is a scallop, with its angle
       {-527,70,7,0},{-530,55,9.5f,0},{-512,63,6,0},{-519.5f,62.5f,4,0},{-541.6f,45,5,0},{-547,50,4,0},
       {-538,33.6f,7,0},{-476.4f,-27,3.8f,0},{-477,-35,4.8f,0},{-484.4f,-43.5f,7,0},{-466.6f,-44,5.5f,0},
       {-492.6f,-57.4f,9,0},{-475.4f,-56.6f,6,0},{-506.4f,-59.6f,4.6f,0},{-439,-6,-6,.3f},{-443,-16,5,0},
       {-329,46,9,0},{-340,-10,4.6f,0},{-343,-41,6.8f,0},{-328,-49,9,0},{-312,-48,5,0},{-302,-54,7.2f,0},
       {-313.6f,-63,5,0},{-284,-62,4.2f,0},{-130,69,6,0},{-110,60,9.2f,0},{-126.6f,54,6.5f,0},{-119,42,6,0},
       {-104,46,5.2f,0},{-194,49,7.5f,0},{-100.6f,-23.6f,6,0},{-111,-34,9,0},{-95.6f,-36.5f,6,0},
       {-122.6f,-44,5,0},{-112.4f,-54.5f,8,0},{-95,5,-9.2f,-.25f},{170,-13,-7.5f,.7f},{142,-45,4.6f,0},
       {132.6f,-58.4f,4,0},{150,-41,3.6f,0},{243,64,5.2f,0},{257.4f,55,8.6f,0},{267,61.4f,4.4f,0},
       {271,68.5f,4.4f,0},{246.6f,43.6f,8.4f,0},{236,53,4.2f,0},{240.6f,26,5.4f,0},{237,34.5f,4,0},
       {251,20,4.5f,0},{312.6f,-35,4.4f,0},{307,-44.6f,7,0},{295.4f,-52.5f,8.2f,0},{279.4f,-60.6f,5.6f,0},
       {303.6f,-61,4,0},{517,24,4,0},{524,-7,4.2f,0}};
    static constexpr float CRUST[][3]={
       {-520,69,13},{-539,53,13},{-543,32,9},{-539,17,6},{-509,8,5},{-477,-30,9},{-470,-47,12},{-489,-59,15},
       {-510,-65,8},{-530,-66,5},{-498,74,6},{-448,3,6},{-445,-14,8},{-448,-27,5},{-331,53,15},{-344,36,9},
       {-317,69,8},{-354,-12,6},{-347,-30,10},{-330,-51,15},{-311,-59,12},{-291,-67,7},{-332,-14,4},{-203,53,11},
       {-215,37,6},{-138,69,9},{-125,65,15},{-109,55,14},{-99,38,9},{-211,-28,8},{-199,-44,8},{-181,-60,5},
       {-107,-39,17},{-120,-55,13},{-91,-26,8},{-141,-66,8},{-87,4,4},{99,73,9},{112,71,7},{88,75,4},
       {146,-47,11},{161,-36,7},{130,-63,8},{176,-13,5},{264,70,13},{247,56,14},{239,36,10},{246,20,7},
       {308,-37,8},{315,-46,11},{296,-58,14},{275,-65,8},{252,-66,4},{340,2,7},{338,-14,8},{341,-28,7},
       {514,35,7},{517,21,9},{521,6,9},{526,-9,7},{531,-19,4}};
    static constexpr float RUST[][4]={
       {-425,-56,30,1},{-393,62,17,.75f},{-243,56,20,.7f},{-250,-38,20,.85f},{-160,-58,24,1},{-221,8,9,.7f},
       {173,28,15,.9f},{78,-50,17,.6f},{146,53,11,.85f},{284,8,18,.75f},{262,30,12,.7f},{263,-58,15,.85f},
       {395,-52,14,.7f},{-446,24,9,.5f},{-545,-46,9,.6f},{-206,-6,7,.6f}};
    static float across(P p,float x,float y){return dot(p-P{x,y},P{.55f,.84f}/sqrtf(.55f*.55f+.84f*.84f));}

    // Cast one point: distance, height, crust, what it is made of.
    static F4 cast(P p,float d){
        auto seg=[&](P a,P b){P q=p-a,e=b-a;return len(q-e*clamp(dot(q,e)/dot(e,e)));};
        const float in=-d;
        float H=-1.6f+4.6f*ss(-.6f,3.6f,in)-.55f*expf(-sq((in-4.5f)/.34f))-3.7f*ss(5.3f,6.7f,in);
        H+=(vn(p*.050f)-.5f)*1.1f*ss(6,9,in)+(fbm(p*.5f)-.5f)*.07f;
        float kind=0;                                               // 0 plate 1 rivet 2 crust 3 scallop 4 torn steel 5 strap 6 barnacle
        if(d<0&&p.x>10&&p.x<60){                                    // torn plate on the N
            P q=p-P{39,22};float a=atan2f(q.y,q.x),t=len(P{q.x,q.y*.62f})-9.5f-3*(vn({a*2.6f+4,1})-.5f)-2.4f*(vn(p*.45f)-.5f);
            H=mix(H,-5.5f+3*fbm(p*.55f)+1.1f*vn(p*1.3f),ss(.5f,-.5f,t));H+=1.7f*expf(-sq((t-.9f)/.8f));if(t<0)kind=4;
        }
        if(p.x>330&&p.x<372&&d<0){                                  // brass lapped over patina on the second E
            float q=across(p,351,2)+2.2f*(vn(p*.3f)-.5f);if(p.y>-10||q>0)H+=1.5f*ss(-.5f,.5f,q)*(1-ss(9,16,q));
        }
        {                                                           // latch on the D
            P e={abs(p.x-73.3f)-10.4f+2.6f,abs(p.y+8.8f)-20.8f+2.6f};
            float t=len(P{max(e.x,0.f),max(e.y,0.f)})+min(max(e.x,e.y),0.f)-2.6f;d=min(d,t);if(t<0){H=4.6f*ss(0,1.5f,-t)+1.2f;kind=5;}
        }
        {                                                           // straps and bolts
            float t=min({seg({83,-11.3f},{96,-11.3f}),seg({14,15},{27,15}),seg({496,3.5f},{511,9})})-1.5f;
            if(t<0&&d<2){H=max(H,2.8f+1.6f*sqrtf(max(0.f,1-sq(1+t/1.5f))));kind=5;d=min(d,t);}
        }
        {float t=seg({-414,-1},{-400,17});H-=1.5f*expf(-t*t*1.6f);} // gouge across the first E
        for(int i=0;i<int(std::size(RIVET));i++){
            const float* r=RIVET[i];float q=len(p-P{r[0],r[1]})/r[2];if(q>=1.5f)continue;
            H-=.8f*ss(1.45f,1.05f,q);
            if(q<1){H=max(H,(i==19||i==20?5.2f:-.6f)+r[2]*.66f*sqrtf(1-q*q*.94f));kind=1+.02f*i;}
        }
        float k=-1e3f;
        for(auto& c:CRUST)k=max(k,c[2]-len(p-P{c[0],c[1]}));
        if(k>-12&&d<16)k+=6.5f*(fbm(add(p*.13f,3))-.5f)+3*(vn(p*.6f)-.5f);
        if(k>-3&&d<6){
            float a=ss(-.6f,4.5f,k),g=.80f*beads(p,2.7f)+.62f*beads(add(p,7),1.5f);
            d=min(d,max(-k,d-4.6f+2*vn(p*.4f)));float top=-1.6f+4.6f*ss(-.6f,3.6f,-d);
            if(k>0){H=max(H,min(top,1.f)+a*(.6f+2.6f*fbm3(add(p*.13f,9)))+a*g);kind=2;}
        }
        for(auto& b:SHELL){
            P q=p-P{b[0],b[1]};float R=abs(b[2]),r=len(q);if(r>R*1.35f)continue;
            if(b[2]>0){                                             // ribbed cone, rolled lip, dark well with two plates
                float th=atan2f(q.y,q.x),w=1+.07f*sinf(th*7+b[0])+.05f*sinf(th*13+b[1]);r/=R*w;if(r>1)continue;
                float cone=R*.95f*ss(1.04f,.40f,r)*(1+.10f*sinf(th*17+b[0]*3)*ss(.45f,.75f,r)),well=R*1.15f*ss(.43f,.27f,r);
                float beak=r<.3f?R*.34f*(1-r/.3f)*ss(0,.05f,abs(dot(q/R,P{cosf(b[0]),sinf(b[0])}))):0;
                H=max(H-(r<=.43f?1e3f:0),1.6f+cone-well+beak);kind=r<.36f?6.5f:6;d=min(d,(r-1)*R);
            }else{                                                  // ribbed dome, fanning from its hinge
                P e=P{(q.x*cosf(b[3])+q.y*sinf(b[3]))*.86f,-q.x*sinf(b[3])+q.y*cosf(b[3])}/R;float s=len(e);if(s>1)continue;
                float fan=atan2f(e.x,e.y+1.15f);
                H=max(H,1.2f+R*.62f*sqrtf(1-s*s)+.22f*sinf(fan*46)*ss(1,.7f,s)+.12f*sinf(s*24));kind=3;d=min(d,(s-1)*R);
            }
        }
        return F4{d,H,k,kind};
    }

    Sign(){
        outlines();
        vector<vector<Edge>> edge(glyph.size());
        for(size_t l=0;l<glyph.size();l++)for(auto& c:glyph[l].loop)for(size_t i=0;i<c.size();i++){
            P a=c[i],v=c[(i+1)%c.size()]-a;if(len(v)>1e-4f)edge[l].push_back({a,v,1/dot(v,v),len(v)});
        }
        vector<F4> raw(size_t(W)*H);vector<float> bare(raw.size());
        #pragma omp parallel for schedule(dynamic,4)
        for(int j=0;j<H;j++){
            const float y=Y0+(j+.5f)*STEP;vector<uint8_t> ink(W);vector<float> xs;
            for(size_t l=0;l<glyph.size();l++){                     // which letter covers each texel, one scanline at a time
                xs.clear();
                for(const Edge& e:edge[l]){float y0=e.a.y,y1=e.a.y+e.v.y;if((y0<=y)!=(y1<=y))xs.push_back(e.a.x+(y-y0)*e.v.x/(y1-y0));}
                std::sort(xs.begin(),xs.end());
                for(size_t k=0;k+1<xs.size();k+=2)
                    for(int i=max(0,int(ceilf((xs[k]-X0)/STEP-.5f))),b=min(W,int(ceilf((xs[k+1]-X0)/STEP-.5f)));i<b;i++)ink[i]=l+1;
            }
            for(int i=0;i<W;i++){
                P p={X0+(i+.5f)*STEP,y};float d=distance(p,ink[i],glyph,edge);
                bare[j*W+i]=d;raw[j*W+i]=d>28?F4{d,-1.6f,-1e3f,0}:cast(p,d);
            }
        }
        for(Maps* m:{&relief,&paint,&finish})m->assign(1,{W,H,vector<F4>(raw.size())});
        auto height=[&](int i,int j){
            const F4& v=raw[size_t(std::clamp(j,0,H-1))*W+std::clamp(i,0,W-1)];return v[0]>0?mix(v[1],-12.f,ss(0,.8f,v[0])):v[1];
        };
        #pragma omp parallel for schedule(dynamic,4)
        for(int j=0;j<H;j++)for(int i=0;i<W;i++){
            const size_t id=size_t(j)*W+i;const F4 v=raw[id];
            if(v[0]>10){relief[0].p[id]=F4{v[0],v[1],0,0};paint[0].p[id]=F4{};finish[0].p[id]=F4{.6f,1,1,0};continue;}
            weather(i,j,v,bare[id],height,relief[0].p[id],paint[0].p[id],finish[0].p[id]);
        }
        for(Maps* m:{&relief,&paint,&finish})while(m->back().w>8){
            const Level& a=m->back();Level b{max(1,a.w/2),max(1,a.h/2),{}};b.p.resize(size_t(b.w)*b.h);
            for(int j=0;j<b.h;j++)for(int i=0;i<b.w;i++){
                int x=min(a.w-1,2*i+1),y=min(a.h-1,2*j+1);
                b.p[size_t(j)*b.w+i]=(a.p[size_t(2*j)*a.w+2*i]+a.p[size_t(2*j)*a.w+x]+a.p[size_t(y)*a.w+2*i]+a.p[size_t(y)*a.w+x])*.25f;
            }
            m->push_back(std::move(b));
        }
        edges(raw);
    }

    // Which metal it is and what the sea has done to it.
    template<class Height> static void weather(int i,int j,F4 v,float bareD,Height& hh,F4& G,F4& A,F4& R){
        const P p={X0+(i+.5f)*STEP,Y0+(j+.5f)*STEP};const float d=v[0],H0=v[1],kind=v[3];
        const float hx=(hh(i+1,j)-hh(i-1,j))/(2*STEP),hy=(hh(i,j+1)-hh(i,j-1))/(2*STEP);
        // Cast plate is never dead flat: slow dents bend the reflections.
        const V n=norm(V{-hx-(fbm3(add(p*.030f,2))-.5f)*.13f,-hy-(fbm3(add(P{p.y,p.x}*.026f,13))-.5f)*.13f,1});
        float occ=0,cur=0;const float turnBy=h21({float(i),float(j)})*6.283f;P arm={cosf(turnBy),sinf(turnBy)};
        for(int r=0;r<3;r++){                                       // three rings of eight, each turned a little further
            const float reach=float(1<<r)*1.5f;P o=arm;
            for(int a=0;a<8;a++){
                const float s=hh(i+int(o.x*reach/STEP),j+int(o.y*reach/STEP));o=P{o.x-o.y,o.x+o.y}*.70710678f;
                occ+=clamp((s-H0)/reach-.05f,0,1.4f);if(r==1)cur+=(H0-s)/reach;
            }
            arm=P{arm.x*.5403023f-arm.y*.8414710f,arm.x*.8414710f+arm.y*.5403023f};
        }
        const float ao=clamp(1-occ/13,.06f,1);cur/=8;
        float sh=1;                                                 // key shadow through the relief, with a soft edge
        for(int k=1;k<34;k++){
            float t=.35f*k*(1+.05f*k),s=hh(i+int(KEY.x*t/STEP),j+int(KEY.y*t/STEP));
            sh=min(sh,.5f+(H0+.05f+KEY.z*t-s)*2.6f/(.6f+t*.35f));
        }
        sh=clamp(sh);
        const float n1=fbm(add(p*.045f,3)),n2=fbm(add(p*.17f,11)),fine=fbm(p*.9f),grit=vn(p*3.1f),run=fbm({p.x*.55f+5,p.y*.045f+5});
        const bool frame=-d<6.6f;
        const float lap=across(p,351,2)+2.2f*(vn(p*.3f)-.5f);
        const bool gold=(p.x>-75&&p.x<56)||p.x>416
            ||(p.x<-455&&p.y<30&&p.y>-24+16*(n2-.5f)&&dot(p-P{-509,9},P{30,-11}/len(P{30,-11}))>4*(vn(p*.3f)-.5f))
            ||(p.x>-120+6*(n2-.5f)&&p.x<-75&&p.y>-9+7*(n2-.5f)&&p.y<37)
            ||(p.x>328&&p.x<416&&(p.y>-10||p.x<372)&&(p.x>369||lap>0)&&p.y>-9.5f);
        const float dirt=clamp(ss(.05f,-.45f,cur)*.8f+ss(.75f,.35f,ao)*.7f),wear=ss(.10f,.42f,cur+.25f*(n2-.5f));
        float rust=0;for(auto& r:RUST)rust=max(rust,r[3]*(1-ss(.35f,1.15f,len(P{p.x-r[0],(p.y-r[1])*.8f})/r[2]+.9f*(n2-.5f))));
        V alb;float met,rou;
        if(gold){
            alb=mix(V{.80f,.53f,.185f},V{.55f,.33f,.10f},ss(.35f,.75f,n1))*(.90f+.20f*fine);
            float tarn=ss(.40f,.92f,n2*.6f+run*.5f+.08f*(grit-.5f));
            alb=mix(alb,V{.20f,.115f,.036f},tarn*.62f);met=1;rou=.33f+.18f*tarn+.08f*(fine-.5f);
            alb=mix(alb,V{.96f,.72f,.32f},wear*.7f);rou=mix(rou,.17f,wear*.8f);
            alb*=mix(1.f,.16f,dirt);rou+=.35f*dirt;
            float spot=ss(.72f,.80f,vn(add(p*.34f,31))*.7f+fine*.35f);alb=mix(alb,V{.10f,.055f,.02f},spot*.7f);met-=.5f*spot;rou+=.2f*spot;
        }else{
            const V deep={.010f,.050f,.054f};float m=n1*.55f+n2*.45f;
            alb=mix(deep,V{.045f,.185f,.185f},ss(.30f,.52f,m));alb=mix(alb,V{.165f,.40f,.365f},ss(.50f,.74f,m+.22f*(run-.5f)))*(.72f+.56f*fine);
            met=.12f;rou=.50f+.18f*(fine-.5f);
            float ru=clamp(rust+ss(.60f,.76f,run*.75f+n2*.3f)*.75f+ss(.62f,.78f,n2)*.35f);
            alb=mix(alb,mix(V{.055f,.018f,.007f},V{.30f,.095f,.022f},ss(.25f,.75f,fine*.6f+n2*.4f)),ru*.92f);rou=mix(rou,.74f,ru);met*=1-ru;
            float bare=wear*(frame?1:.55f)*ss(.30f,.55f,n1+.2f);    // metal shows where the ridge has been rubbed
            alb=mix(alb,(p.x<-215&&p.x>-262)||p.x<-455?V{.62f,.44f,.18f}:V{.36f,.47f,.43f},bare*.8f);met=mix(met,.85f,bare);rou=mix(rou,.30f,bare);
            alb*=mix(1.f,.17f,dirt);
            if(!frame)alb=mix(alb,deep*.6f,ss(.69f,.71f,vn(add(p*.12f,40))*.8f+n2*.25f)*(1-ru)*.75f);
        }
        if(kind>=1&&kind<2){
            float id=floorf((kind-1)*50+.5f);bool brass=gold||(p.x>62&&p.x<92&&p.y<20&&p.y>-32);
            alb=(brass?V{.80f,.55f,.20f}:h21({id,3})>=.6f?V{.30f,.13f,.06f}:V{.17f,.20f,.18f})*((.6f+.7f*fine)*mix(1.f,.3f,dirt));met=.9f;rou=.27f+.2f*n2;
        }
        if(kind==4){alb=mix(V{.035f,.036f,.038f},V{.13f,.115f,.10f},fine)*(.5f+ao*.5f);met=.75f;rou=.55f;}
        if(kind==5){alb=mix(V{.88f,.62f,.24f}*(.80f+.35f*fine),V{.22f,.12f,.04f},ss(.55f,.8f,n2)*.5f)*mix(1.f,.3f,dirt);met=1;rou=.2f+.12f*n2;}
        if(kind==2){
            float lift=ss(.1f,.75f,ao)*(.55f+.45f*ss(-.3f,.5f,cur));
            alb=mix(V{.030f,.022f,.014f},mix(V{.30f,.225f,.135f},V{.55f,.485f,.37f},ss(.35f,.65f,vn(add(p*.21f,2)))),lift)*(.7f+.6f*fine);
            alb=mix(alb,V{.05f,.085f,.055f},ss(.55f,.75f,fbm(add(p*.11f,20)))*.55f);met=0;rou=.78f;if(ao<.33f)alb*=.22f;
        }
        if(kind>=6){
            alb=mix(V{.17f,.135f,.09f},V{.66f,.60f,.48f},ss(.2f,.9f,ao)*(.35f+.65f*ss(-.25f,.35f,cur)))*(.80f+.36f*fine);
            alb=mix(alb,V{.33f,.27f,.16f},ss(.5f,.8f,n2)*.45f);if(kind>6.2f)alb*=.10f;met=0;rou=.6f;
        }
        if(kind==3){alb=mix(V{.50f,.26f,.16f},V{.70f,.55f,.42f},fine)*(.55f+.45f*ao);met=0;rou=.42f;}
        alb=mix(alb,alb*V{.62f,.72f,.70f},ss(-20,-66,p.y+10*(n1-.5f))*.55f);        // salt line toward the feet
        G=F4{d,H0,n.x,n.y};A=F4{sqrtf(clamp(alb.x)),sqrtf(clamp(alb.y)),sqrtf(clamp(alb.z)),met};
        R=F4{clamp(rou,.05f,1),ao,sh,clamp((bareD-d)/8)};
    }

    // Every bottom edge drains to a few low points, and only those drip.
    void edges(const vector<F4>& raw){
        const int hop=5;vector<Lip> all;
        for(int i=hop;i<W-hop;i+=hop)for(int j=1;j<H;j++)
            if(raw[size_t(j)*W+i][0]<-.15f&&raw[size_t(j-1)*W+i][0]>=-.15f)all.push_back({X0+(i+.5f)*STEP,Y0+(j+.5f)*STEP,uint32_t(all.size())});
        vector<std::pair<float,int>> rank;
        for(size_t k=0;k<all.size();k++){
            bool steep=false;                                       // water runs along a slope and leaves at its foot
            for(const Lip& q:all)if(abs(q.x-all[k].x)<8&&q.y<all[k].y-5&&all[k].y-q.y<14)steep=true;
            rank.push_back({all[k].y+5*rnd(911+all[k].id)+(steep?40:0),int(k)});
        }
        std::sort(rank.begin(),rank.end());
        for(auto [v,k]:rank){
            const Lip& a=all[k];bool clear=true;
            for(const Lip& q:lips)if(abs(q.x-a.x)<9+9*rnd(77+a.id)&&abs(q.y-a.y)<30)clear=false;
            if(clear)lips.push_back(a);
        }
        std::sort(lips.begin(),lips.end(),[](const Lip& a,const Lip& b){return a.id<b.id;});
        for(Lip& a:lips){
            const int i=int((a.x-X0)/STEP);
            for(int j=int((a.y-Y0)/STEP)-6;j>=0;j--)if(raw[size_t(j)*W+i][0]<-.4f){a.drop=a.y-(Y0+(j+.5f)*STEP);break;}
        }
    }

    // ---- reading the maps
    static F4 tap(const Level& a,float u,float v){
        float x=clamp(u*a.w-.5f,0,a.w-1.001f),y=clamp(v*a.h-.5f,0,a.h-1.001f);int i=int(x),j=int(y);x-=i;y-=j;
        const int right=a.w>1,down=a.h>1?a.w:0;                     // the smallest copies are a single row high
        const F4* p=&a.p[size_t(j)*a.w+i];const F4 q=p[0]+(p[right]-p[0])*x,r=p[down]+(p[down+right]-p[down])*x;return q+(r-q)*y;
    }
    static F4 tap(const Maps& m,P u,float lod){
        lod=clamp(lod,0,m.size()-1.001f);int l=int(lod);float f=lod-l;const F4 a=tap(m[l],u.x,u.y);
        return f>0?a+(tap(m[l+1],u.x,u.y)-a)*f:a;
    }
    static P uv(V p){return {(p.x-X0)/BW,(p.y-Y0)/BH};}
    static float skin(float z){return 8*ss(-6,-13,z);}              // growth sits on the face and does not run down the sides
    P side(P u,float z)const{                                       // outward normal of the cast sides
        const float e=2.2f/W,f=2.2f/H,k=skin(z);
        auto at=[&](float x,float y){return tap(relief[0],x,y)[0]+(k>0?k*tap(finish[0],x,y)[3]:0);};
        P g={at(u.x+e,u.y)-at(u.x-e,u.y),at(u.x,u.y+f)-at(u.x,u.y-f)};
        return g/sqrtf(dot(g,g)+1e-8f);
    }
    // Sphere-trace the relief: distance to the outline outside it, height inside.
    float trace(V o,V d,int steps,float& near,float& at)const{
        near=1e3f;at=0;
        auto safe=[](float x){return abs(x)<1e-7f?1e-7f:x;};d={safe(d.x),safe(d.y),safe(d.z)};
        const V a={(X0-o.x)/d.x,(Y0-o.y)/d.y,(BACK-o.z)/d.z},b={(X0+BW-o.x)/d.x,(Y0+BH-o.y)/d.y,(14-o.z)/d.z};
        float t=max({min(a.x,b.x),min(a.y,b.y),min(a.z,b.z),0.f}),end=min({max(a.x,b.x),max(a.y,b.y),max(a.z,b.z)});
        if(t>=end)return -1;
        for(int i=0;i<steps;i++){
            V p=o+d*t;P u=uv(p);F4 g=tap(relief[0],u.x,u.y);float r;
            if(p.z<-6&&g[0]<8)g[0]+=skin(p.z)*tap(finish[0],u.x,u.y)[3];
            if(g[0]>0){r=p.z>g[1]?min(max(g[0],(p.z-g[1])*.7f+.06f),g[0]+1):g[0];if(p.z<1.5f&&g[0]<near){near=g[0];at=t;}}
            else r=(p.z-g[1])*.5f;
            if(r<.05f)return t;
            t+=max(r,.05f);if(t>end)return -1;
        }
        return near<.5f?t:-1;
    }

    // ---- what the metal sees: the owner's studio lights, hung in the film's own night
    struct Light {
        V key=V{1,.90f,.74f}*3.1f;                                  // warm, high on the left, where the lighthouse stands
        V low={.0030f,.0066f,.0080f},high={.0006f,.0013f,.0018f},cloud={.0125f,.0225f,.0250f};
        V rim=V{.29f,.42f,.43f}*.34f,sea={.0025f,.013f,.015f};      // glow along the horizon behind; dark water below
        V fill={.075f,.085f,.082f},under={.018f,.036f,.038f};       // ambient from above and from below
        V moonDir={0,0,-1},moon={};
        P moonAt={};V edge={};                                      // where the moon stands beside the letters, and the rim it draws
        float warm=1;                                               // strength of the warm lights
        V pool={};                                                  // light thrown up by the moving water
        V sky(V d,float r)const{
            const float up=max(d.y,0.f);
            V c=mix(low,high,ss(0,.42f,up));
            if(up>.05f){P q=P{d.x,d.z}/(.22f+up);float v=vn(add(q*1.7f,3))*.65f+vn(add(q*4.3f,9))*.35f;c+=cloud*(ss(.40f,.80f,v)*ss(.05f,.40f,up)*(1-.6f*r));}
            const float back=ss(.2f,-.3f,d.z),ax=d.x/(.25f+abs(d.z));
            c+=rim*(back*expf(-sq((ax-.03f)/(.36f+r)))*(.74f*expf(-up/(.055f+.3f*r))+.26f*expf(-up/(.15f+.3f*r))));
            // Three soft lights: a warm box high on the left, a cool strip on the right, a warm strip on the left.
            struct Box {V n,a,b;P half;V ink;float gain,dull,soft;};
            static const auto lamp=[](V n,P half,V ink,float gain,float dull,float soft){V a=norm(cross(V{0,1,0},n));return Box{n,a,cross(n,a),half,ink,gain,dull,soft};};
            static const Box boxes[]={lamp(KEY,{.34f,.17f},{1,.90f,.72f},13,7,.75f),lamp(norm(V{.88f,.22f,.42f}),{.05f,.5f},{.45f,.78f,.85f},5,9,.5f),lamp(norm(V{-.74f,.10f,.66f}),{.06f,.55f},{1,.88f,.70f},6,11,.5f)};
            for(const Box& b:boxes){                                // the cool one stays; the warm ones are the lamp
                float k=dot(d,b.n);if(k<=0)continue;
                k=max(k,.05f);float e=.03f+r*b.soft;P q={abs(dot(d,b.a)/k)-b.half.x,abs(dot(d,b.b)/k)-b.half.y};
                c+=b.ink*((&b==boxes+1?1:warm)*b.gain/(1+b.dull*r)*(1-ss(-e,e,q.x))*(1-ss(-e,e,q.y)));
            }
            const float m=dot(d,moonDir);if(m>.9f)c+=moon*(expf((m-1)/(.0012f+.05f*r*r))/(1+30*r));
            // Broken cloud for the flat faces to look into.
            float b=vn({(d.x+d.y*.75f)*6.5f+3.1f,d.y*1.5f});b=mix(ss(.32f,.76f,b),.38f,ss(.06f,.62f,r));
            return c+V{1,.87f,.66f}*(ss(-.15f,.4f,d.z)*(.055f+1.55f*b)*ss(-.42f,.42f,d.y+.16f));
        }
        static float p5(float x){x=clamp(x);return x*x*x*x*x;}
        V world(V d,float r)const{
            return d.y>=0?sky(d,r):mix(sea,sky({d.x,-d.y,d.z},r+.12f),(.02f+.98f*p5(1+d.y))*.8f);
        }
    };
    V normal(V p)const{
        const P u=uv(p);const F4 g=tap(relief,u,1);if(p.z<g[1]-.6f){P n=side(u,p.z);return {n.x,n.y,0};}
        return norm(V{g[2],g[3],sqrtf(max(.02f,1-g[2]*g[2]-g[3]*g[3]))});
    }
    float shade(V p)const{const F4 f=tap(finish,uv(p),1);return f[1]*(.6f+.4f*f[2]);}
    V colour(V p,float lod)const{
        P u=uv(p);const F4 g=tap(relief,u,1);if(p.z>=g[1]-.6f)return rgb3(tap(paint,u,lod));
        const P n=side(u,p.z);u=u-P{n.x*2.6f/BW,n.y*2.6f/BH};       // cast sides: scale, not a stretched picture of the face
        return (rgb3(tap(paint,u,4.5f))*.35f+V{.020f,.027f,.025f})*(.75f+.5f*vn(P{p.x+p.y*.7f,p.z}*.35f));
    }
    static V reflect(V d,V n){return d-n*(2*dot(d,n));}
    static V rgb3(F4 a){return {a[0]*a[0],a[1]*a[1],a[2]*a[2]};}
    // One point of a letter, seen along d. `film` gives the depth of running
    // water at a point of the face, `ripple` the light thrown up by the sea.
    template<class Film,class Ripple> V surface(V p,V d,float lod,const Light& L,bool soaked,Film film,Ripple ripple)const{
        P u=uv(p);const F4 g=tap(relief,u,lod),g0=tap(relief,u,0);const float skirt=tap(finish,u,0)[3];
        const bool wall=p.z<g0[1]-.6f&&g0[0]+skin(p.z)*skirt>-.6f;
        P out;float over=0;V n;
        if(wall){
            out=side(u,p.z);over=ss(.01f,.05f,tap(finish,u-P{out.x*2.6f/BW,out.y*2.6f/BH},0)[3]);
            n={out.x,out.y,0};u=u-P{out.x*2.6f/BW,out.y*2.6f/BH};
        }else n=norm(V{g[2],g[3],sqrtf(max(.02f,1-g[2]*g[2]-g[3]*g[3]))});
        const float grown=over*ss(-13,-8,p.z);
        float th=0;P dh;
        if(soaked){
            const float e=1.6f,l=film({p.x-e,p.y}),r=film({p.x+e,p.y}),b=film({p.x,p.y-e}),t=film({p.x,p.y+e});
            th=.4f*film({p.x,p.y})+.15f*(l+r+b+t);
            const float calm=wall?0.f:ss(.3f,1.9f,-g0[0])*ss(.85f,.45f,sqrtf(g[2]*g[2]+g[3]*g[3]));
            dh=P{r-l,t-b}*(calm/(2*e));
            if(!wall)u=u-P{clamp(dh.x*th*2.2f,-1.2f,1.2f)/BW,clamp(dh.y*th*2.2f,-1.2f,1.2f)/BH};   // the film bends what is under it
        }
        const F4 a=tap(paint,u,wall?max(lod,mix(4.5f,lod,grown)):lod),f=tap(finish,u,lod);
        V alb=rgb3(a);float met=a[3],rou=f[0],ao=f[1],sh=f[2];
        const V R=reflect(d,n);const bool metal=!wall&&met>.3f;const float facing=dot(n,KEY);
        // One extra ray: toward the key from the sides, along the mirror from bright metal.
        float x=1e3f,y=0,t2=-1;
        if(metal||(wall&&facing>0))t2=trace(p+n*(wall?.9f:.35f)+V{0,0,wall?0:.25f},wall?KEY:R,wall?24:12,x,y);
        if(wall){                                                   // cast sides: scale, soot, stains that run downhill
            const float hz=ss(.55f,.85f,abs(n.y)),m=fbm3(P{p.x+p.y,p.z*1.3f}*.085f),pit=vn(P{p.x+p.y*.7f,p.z}*.55f),
                str=mix(fbm3({p.z*.42f,p.y*.05f+p.x*.02f}),fbm3({p.x*.30f,p.z*.12f}),hz);
            V face=mix(mix(alb*.40f,V{.060f,.070f,.066f},over),V{.018f,.024f,.023f},.25f+.55f*m)*(.85f+.25f*pit);
            alb=mix(mix(face,V{.040f,.022f,.013f},ss(.55f,.85f,str)*.22f),alb*(.45f+.4f*pit),grown);met=.45f*(1-grown);rou=.55f;
            ao=mix(.35f,.9f,ss(BACK-6,4,p.z));sh=t2>0||facing<=0?0:ss(0,2.2f,x);
        }
        if(soaked){alb*=mix(.50f,.86f,met)*(1-.22f*min(th,1.5f)*(wall?0:1));rou*=.62f;}
        const float nv=clamp(-dot(n,d),.02f,1),p5=Light::p5(1-nv);
        const V f0=mix(V{.035f,.035f,.035f},alb,met),Fr={f0.x+(max(1-rou,f0.x)-f0.x)*p5,f0.y+(max(1-rou,f0.y)-f0.y)*p5,f0.z+(max(1-rou,f0.z)-f0.z)*p5};
        const float so=clamp(powf(nv+ao,1+2*rou)-1+ao);
        V env=L.world(R,rou)*mix(1.f,sh,ss(.35f,.8f,dot(R,KEY)));
        if(metal&&t2>0&&t2<40){                                     // metal sees the metal beside it
            const P v=uv(p+R*t2);const F4 k=tap(finish,v,2);
            env=mix((rgb3(tap(paint,v,2))*(L.key*(.25f*k[2])+V{.12f,.12f,.12f}))*k[1],env,ss(8,40,t2));
        }
        const V amb=mix(L.under,L.fill,n.y*.5f+.5f)+V{.06f,.05f,.036f}*max(n.z,0.f);
        const float lit=max(facing,0.f)*sh;
        V c=alb*(1-met)*(L.key*lit+amb*(ao*2.2f))+alb*L.key*(met*.13f*lit)+env*Fr*(so*mix(1.f,gain.metal,met));
        {                                                           // the moon catches the edges turned toward it
            const P to=L.moonAt-p.xy();const float far=len(to),face=max(0.f,(n.x*to.x+n.y*to.y)/(far+1));
            c+=(alb*.75f+V{.035f,.042f,.046f})*L.edge*(face*sqrtf(face)*(.35f+.65f*bell(far/380))*ao);
        }
        c+=alb*L.pool*(ripple(p)*(.35f+max(-n.y,0.f)*1.4f)*(wall?1.f:.55f)*.85f*ao);
        if(soaked){                                                 // a clear coat with the water's own normal
            const P sl={clamp(dh.x*7.5f,-1.5f,1.5f),clamp(dh.y*7.5f,-1.5f,1.5f)};const V nc=norm(n+V{-sl.x,-sl.y,0}),rc=reflect(d,nc);
            const float cv=clamp(-dot(nc,d),.02f,1),fc=.02f+.98f*Light::p5(1-cv),on=ss(.05f,.32f,th)*(wall?.55f:1.f),kc=mix(1.f,sh,ss(.35f,.8f,dot(rc,KEY)));
            c*=1+1.7f*clamp(-(sl.x*KEY.x+sl.y*KEY.y)*.5f,-.24f,.55f)*on;          // rivulets lens the key onto the metal behind them
            c=c*(1-fc*on)+L.world(rc,mix(.10f,.03f,on))*(fc*max(.6f,on)*kc*mix(so,1.f,.5f)*2.1f);
            c+=V{1,.92f,.78f}*(ss(.10f,.75f,len(sl))*on*max(dot(nc,KEY),0.f)*sh*.085f*(wall?.4f:1.f));
        }
        return c;
    }
};
inline const Sign& sign(){static const Sign s;return s;}
