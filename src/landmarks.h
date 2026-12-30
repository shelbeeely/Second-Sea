#pragma once
#include "letters.h"
#include <functional>
// The places of the city that can be told apart, each on its own ground: see
// rapture.h for where, and docs/RAPTURE_MAP.md for why. They are drawn only in the
// farewell, with the other sights of the way down.
struct Landmarks : Letters {
    typedef Rapture R;
    // Colours of GLOW, in solid.h.
    static constexpr uint32_t COPPER=77;                                // the mains, and the green on their collars
    enum Light {PALE=8,AMBER,LAVA,BULB,MINT,RED,WARM,DIM};
    static void stand(Builder& b,P at,float sink=6){b.yaw(0);b.k=1;b.O={at.x,R::ground(at)-sink,at.y};}
    static vector<P> rect(float x0,float x1,float z0,float z1){return{{x0,z1},{x1,z1},{x1,z0},{x0,z0}};}
    // Walls full of lit rooms, round a footprint, under a plain cornice.
    static void rooms(Builder& b,const vector<P>& foot,float y0,float y1,uint32_t id){
        b.mat=CITY;b.id=id;const int n=int(foot.size());float u=0;
        for(int i=0;i<n;i++){
            const P p=foot[i],q=foot[(i+1)%n];const float l=len(q-p);const V a={p.x,y0,p.y},c={q.x,y0,q.y},d={q.x,y1,q.y},e={p.x,y1,p.y};
            b.tri(a,c,d,{u,y0},{u+l,y0},{u+l,y1});b.tri(a,d,e,{u,y0},{u+l,y1},{u,y1});u+=l;
        }
        b.mat=CONCRETE;b.prism(foot,y1-2,y1+4,1.2f);
    }
    static void solid(Builder& b,const vector<P>& foot,float y0,float y1,uint32_t id,float bevel=1.2f,float taper=1){b.mat=CONCRETE;b.id=id;b.prism(foot,y0,y1,bevel,taper);}
    // A skyscraper of the thirties: three setbacks, piers that run past them, a lit crown.
    static void tower(Builder& b,P at,float half,float height,uint32_t id){
        stand(b,at);const float g=b.O.y;const float h=height-g;float y=-40;
        const float step[][2]={{1,.52f},{.76f,.80f},{.52f,.95f}};
        for(int i=0;i<3;i++){
            const float w=half*step[i][0],t=h*step[i][1];rooms(b,rect(-w,w,-w,w),y,t,id+i);
            for(int k:{-1,1})for(int e:{-1,0,1}){                 // piers on the front and the sides
                solid(b,rect(k*w*.62f+e*w*.10f-1.6f,k*w*.62f+e*w*.10f+1.6f,w-1,w+2.4f),y,t+9-3*abs(e),id);
                solid(b,rect(k>0?w-1:-w-2.4f,k>0?w+2.4f:1-w,e*w*.5f-2,e*w*.5f+2),y,t+6,id);}
            y=t;}
        const float w=half*.34f;solid(b,rect(-w,w,-w,w),y,h,id);solid(b,rect(-w*.6f,w*.6f,-w*.6f,w*.6f),h,h+w*.9f,id);
        b.mat=IRON;b.id=0;b.tube({{0,h,0},{0,h+half*1.25f,0}},1.3f,.4f,6);
        b.mat=GLOW;b.id=MINT;for(int k:{-1,0,1})b.tube({{k*w*.55f,h*.955f+3,w+.6f},{k*w*.55f,h-4,w+.6f}},.9f,.9f,6);
        b.id=RED;b.ball({0,h+half*1.25f,0},2,8);
    }
    static void strand(Builder& b,V o,float down,uint32_t seed,float r=1.1f){             // a strand that hangs, or stands if `down` is negative
        b.mat=CONCRETE;b.id=781;const int n=max(5,int(abs(down)/9));vector<V> p;
        for(int i=0;i<=n;i++){const float u=float(i)/n;p.push_back(o+V{(4+3*rnd(seed))*sinf(u*5+seed%7)*u,-down*u,3*sinf(u*4+seed%5)*u});}
        b.tube(p,r,r*.35f,5);
        for(int i=1;i<=n;i++)for(int e:{-1,1}){const V a=p[i],q=a+V{e*(8.f-3*float(i)/n),down>0?-6.f:6.f,(i%2?3.f:-3.f)},m=(a+q)*.5f+V{0,-1.6f,0},t=m+V{0,3.2f,0};b.tri(a,m,q);b.tri(a,q,t);b.tri(a,q,m);b.tri(a,t,q);}
    }
    // A gallery from one house to its neighbour: a flat deck, ribs that spring from it in
    // round arches, long rails, and glass between them. Lamps stand along the deck, struts
    // go back to the walls, and weed hangs from underneath.
    static constexpr float DEEP=12.5f,HIGH=27;                        // half its width, and how high its ribs are
    // `inside` is for those that somebody walks through: glass all round, round ribs with their bolts, and a laid floor.
    static constexpr uint32_t LAID=786;
    static void gallery(Builder& b,V a,V c,uint32_t seed,float k_,bool inside=false){
        b.yaw(0);b.k=k_;b.O=a;c=(c-a)/k_;a={};const V go=c-a;const float l=sqrtf(dot(go,go));const V x=go/l,z=norm(cross(x,V{0,1,0}));const int n=max(4,int(l/17+.5f));
        auto at=[&](float u,float y,float side){return a+x*(u*l)+V{0,y,0}+z*side;};
        const V front=z.z>0?z:z*-1;const float s=dot(front,z);
        b.mat=CONCRETE;b.id=783;
        for(float y:{0.f,-5.5f}){const float w=y?DEEP+1:DEEP+2.4f;const V p[]={at(0,y,-w),at(1,y,-w),at(1,y,w),at(0,y,w)};y?b.quad(p[0],p[1],p[2],p[3]):b.quad(p[3],p[2],p[1],p[0]);
            if(inside&&!y){const float v=DEEP*.97f,g=l;b.id=LAID;const V f[]={at(0,.12f,-v),at(1,.12f,-v),at(1,.12f,v),at(0,.12f,v)};b.tri(f[3],f[2],f[1],{0,v},{g,v},{g,-v});b.tri(f[3],f[1],f[0],{0,v},{g,-v},{0,-v});b.id=783;}}
        for(int e:{-1,1}){const float w=DEEP+2.4f,v=DEEP+1;b.quad(at(0,-5.5f,e*v),at(1,-5.5f,e*v),at(1,0,e*w),at(0,0,e*w));b.quad(at(1,-5.5f,e*v),at(0,-5.5f,e*v),at(0,0,e*w),at(1,0,e*w));}
        auto rib=[&](float u,float grow){vector<V> p;p.push_back(at(u,0,-DEEP*grow));const int m=inside?40:12;for(int i=0;i<=m;i++){const float q=PI*i/m;p.push_back(at(u,9+(HIGH-9)*grow*sinf(q),-DEEP*grow*cosf(q)));}p.push_back(at(u,0,DEEP*grow));return p;};
        for(int i=0;i<=n;i++){
            b.mat=IRON;b.id=0;b.tube(rib(float(i)/n,1.03f),1.75f,1.75f,inside?16:7);
            if(inside){                                                    // a flat flange with bolts, where the panes are let in
                const auto r=rib(float(i)/n,.985f);
                for(size_t k=1;k+1<r.size();k++)if(k%2)for(int e:{-1,1})b.ball(r[k]+x*(e*2.0f),.34f,7);
                for(int e:{-1,1}){vector<V> s;for(const V& p:r)s.push_back(p+x*(e*2.0f));b.tube(s,.42f,.42f,6);}
            }
            b.mat=GLOW;b.id=WARM;if(i<n)b.ball(at((i+.5f)/n,1.6f,s*(DEEP+1.5f)),1.35f,8);
        }
        b.mat=IRON;b.id=0;                                                 // rails along it
        for(float q:{0.f,.95f,PI-.95f,.10f,PI-.10f,PI/2})b.tube({at(0,q==0?1.5f:9+(HIGH-9)*sinf(q),-DEEP*cosf(q)*1.02f),at(1,q==0?1.5f:9+(HIGH-9)*sinf(q),-DEEP*cosf(q)*1.02f)},.85f,.85f,6);
        // The glass is only drawn on the far side, where the light inside falls on it.
        b.mat=TUBE;b.id=seed;for(int i=0;i<8;i++){const float p=PI/2+PI/2*i/8,q=PI/2+PI/2*(i+1)/8;auto pane=[&](float u,float r){return at(u,9+(HIGH-9)*sinf(r),s*DEEP*cosf(r)*.98f);};
            for(int m=0;m<n;m++)b.quad(pane(float(m)/n,p),pane(float(m+1)/n,p),pane(float(m+1)/n,q),pane(float(m)/n,q));
            if(inside)for(int m=0;m<n;m++){auto near_=[&](float u,float r){V v=pane(u,r);return v-z*(2*dot(v-at(u,0,0),z));};b.quad(near_(float(m)/n,q),near_(float(m+1)/n,q),near_(float(m+1)/n,p),near_(float(m)/n,p));}}
        if(inside)for(int k=0;k<n;k++)b.quad(at(float(k+1)/n,0,s*DEEP*.98f),at(float(k)/n,0,s*DEEP*.98f),at(float(k)/n,9,s*DEEP*.98f),at(float(k+1)/n,9,s*DEEP*.98f));
        for(int k=0;k<n;k++)b.quad(at(float(k)/n,0,-s*DEEP*.98f),at(float(k+1)/n,0,-s*DEEP*.98f),at(float(k+1)/n,9,-s*DEEP*.98f),at(float(k)/n,9,-s*DEEP*.98f));
        b.mat=IRON;b.id=0;for(int e:{-1,1})for(float u:{0.f,1.f}){const float q=u>0?.70f:.30f;b.tube({at(u,-46,e*7.f),at(q,-5,e*7.f)},1.9f,1.5f,6);}
        for(int i=0;i<5;i++)strand(b,at(.12f+.19f*i,-5,(i%2?1:-1)*8.f),22+30*rnd(hash32(seed+i)),hash32(seed*7+i),.9f);
    }
    // ---- the south ------------------------------------------------------
    // The field of vents round it, after the owner's picture of the place: spires of rock with
    // forked tips and veins of fire that run together at the foot, on rounded boulders; copper
    // mains with green collars across it all; and coral, where it is not too hot.
    static void boulder(Builder& b,V at,V size,uint32_t seed){
        auto p=[&](int i,int j){const float a=TAU*i/14,c=PI*(.02f+.60f*j/7);const V n={sinf(a)*sinf(c),cosf(c),cosf(a)*sinf(c)};return std::pair{at+n*size*(1+.20f*field.f(n.x*2.1f+seed,n.y*2.1f+n.z*2.7f)),norm(V{n.x/size.x,n.y/size.y,n.z/size.z})};};
        b.mat=BASALT;b.id=70+seed%18;
        for(int j=0;j<7;j++)for(int i=0;i<14;i++){auto [a,k]=p(i,j);auto [c,l]=p(i+1,j);auto [d,m]=p(i+1,j+1);auto [e,o]=p(i,j+1);b.smoothTri(a,d,c,k,m,l);b.smoothTri(a,e,d,k,o,m);}
    }
    static void spire(Builder& b,V at,float h,uint32_t seed,const std::function<float(P)>& floor){
        auto wide=[&](float y,float a){const float u=clamp(y/h);return h*(.080f+.30f*powf(1-u,3.2f)+.05f*(1-u))*(1+.26f*field.f(a*1.9f+seed*7,u*3.f));};
        auto p=[&](float y,float a,float out=1){return at+V{sinf(a)*wide(y,a)*out,y,cosf(a)*wide(y,a)*out};};
        b.mat=BASALT;b.id=70+seed%18;const int n=12,m=9;
        for(int j=0;j<m;j++)for(int i=0;i<n;i++){const float y0=j?h*j/m:-9,y1=h*(j+1)/m,a=TAU*i/n,c=TAU*(i+1)/n;b.quad(p(y0,a),p(y0,c),p(y1,c),p(y1,a));}
        const float t=TAU*rnd(hash32(seed));for(int e:{-1,1}){const V side={e*cosf(t)*.75f,0,e*sinf(t)*.3f};b.tube({at+V{0,h*.90f,0}+side*(h*.05f),at+V{0,h*1.03f,0}+side*(h*.10f),at+V{0,h*(e>0?1.20f:1.13f),0}+side*(h*.11f)},h*.062f,h*.018f,7);}
        b.mat=GLOW;b.id=LAVA;b.ball(at+V{0,h*.99f,0},h*.062f,8);
        for(int i=0;i<7;i++){
            const uint32_t k=hash32(seed*31+i);float a=TAU*(i+.6f*rnd(k))/7;vector<V> run;const float top=h*(.97f-.35f*rnd(k+1)*(i%2));
            for(int j=0;j<=6;j++){const float y=top*(1-j/6.f);run.push_back(p(y,a,1.02f)+V{0,.2f,0});a+=.34f*(rnd(hash32(k+j*13))-.5f);
                if(j==3&&i%2==0){vector<V> fork={run.back()};float c=a;for(int l=1;l<=3;l++){c+=.17f+.12f*rnd(hash32(k+l*5));fork.push_back(p(y*(1-l/3.f),c,1.02f));}b.tube(fork,.020f*h,.014f*h,5);}}
            const float out=wide(0,a);for(int j=1;j<=3;j++){a+=.20f*(rnd(hash32(k+j*29))-.5f);const float r=out+h*.17f*j*(.6f+.6f*rnd(k+2));const V q={at.x+sinf(a)*r,floor({at.x+sinf(a)*r,at.z+cosf(a)*r})+.5f,at.z+cosf(a)*r};if(run.back().y-q.y>h*.16f)break;run.push_back(q);}
            b.tube(run,.014f*h,.026f*h,5);
        }
    }
    static void coral(Builder& b,V at,float r,uint32_t seed){
        b.mat=BASALT;b.id=90+seed%2;for(int i=0;i<15;i++){const uint32_t k=hash32(seed*17+i);const float a=TAU*rnd(k),u=sqrtf(rnd(k+1));b.ball(at+V{r*u*sinf(a),r*.55f*(1-u*u)+r*.18f*rnd(k+2),r*u*cosf(a)},r*(.20f+.16f*rnd(k+3)),7);}
    }
    static void main_(Builder& b,const vector<V>& path,float r){
        b.mat=BRASS;b.id=COPPER;b.tube(path,r,r,12);
        auto collar=[&](V o,V d){b.mat=BRONZE;b.id=COPPER;b.tube({o-d*(r*.55f),o+d*(r*.55f)},r*1.42f,r*1.42f,12);for(int e:{-1,1}){b.tube({o+d*(e*r*.5f),o+d*(e*r*1.5f)},r*1.30f,r*1.03f,12);b.tube({o+d*(e*r*.45f),o+d*(e*r*.70f)},r*1.56f,r*1.56f,12);}};
        for(size_t i=1;i<path.size();i++){const V d=norm(path[i]-path[i-1]);const float l=sqrtf(dot(path[i]-path[i-1],path[i]-path[i-1]));if(i==1)collar(path[0],d);if(l>r*11)collar(path[i-1]+d*(l*.5f),d);if(l>r*4)collar(path[i]-d*(r*1.8f),d);}
    }
    static void field_of_fire(Builder& b){
        const P home=R::at(R::HEPHAESTUS);auto level=[&](P p){return R::ground(home+p)-b.O.y;};auto on=[&](float a,float r,float up=0){const P p=P{sinf(a),cosf(a)}*r;return V{p.x,level(p)+up,p.y};};
        const float hill[][4]={{-1.02f,104,27,19},{-.52f,118,24,15},{.62f,112,26,18},{1.16f,100,24,17},{.05f,150,20,11},{-1.62f,96,25,20},{1.75f,98,22,18},{-.20f,176,24,13},{.42f,172,22,12},{-.80f,168,26,14}};
        for(int i=0;i<int(std::size(hill));i++){const auto& q=hill[i];boulder(b,on(q[0],q[1],-q[3]*.30f),{q[2]*1.15f,q[3],q[2]},uint32_t(i)*5+3);}
        auto top=[&](P p){float y=level(p);for(const auto& q:hill){const V o=on(q[0],q[1],-q[3]*.30f);const float e=sq((p.x-o.x)/(q[2]*1.15f))+sq((p.y-o.z)/q[2]);if(e<1)y=max(y,o.y+q[3]*sqrtf(1-e));}return y;};
        const float vent[][3]={{-1.02f,104,50},{.62f,112,46},{1.16f,102,34},{-.52f,119,30},{-1.62f,97,40},{1.75f,98,36},{.05f,151,30},{-.20f,177,34},{.42f,173,38},{-.80f,169,33},{-1.30f,140,24},{.95f,142,26},{.24f,108,19}};
        for(int i=0;i<int(std::size(vent));i++){const auto& q=vent[i];V o=on(q[0],q[1]);o.y=top({o.x,o.z})-1.5f;spire(b,o,q[2],uint32_t(i)*3+2,top);}
        auto line=[&](std::initializer_list<V> way,float r){vector<V> p;for(V w:way)p.push_back(on(w.x,w.y,w.z));main_(b,p,r);};
        line({{-1.30f,50,14},{-1.24f,84,17},{-.98f,82,15},{-.66f,84,12},{-.36f,92,11},{-.30f,112,8},{-.30f,132,-6}},5.4f);
        line({{1.36f,50,16},{1.30f,82,20},{1.00f,82,16},{.60f,86,12},{.36f,94,10},{.30f,124,9},{.52f,140,6},{.60f,158,-6}},5.0f);
        line({{-1.70f,128,-8},{-1.52f,132,16},{-1.16f,136,14},{-.80f,140,12},{-.42f,144,12},{-.12f,140,12},{.18f,142,12},{.50f,148,11},{.82f,150,12},{1.10f,140,14},{1.36f,130,-6}},6.4f);
        line({{.86f,44,30},{.92f,70,34},{1.10f,96,46},{1.34f,120,30},{1.38f,150,-6}},3.6f);
        for(int i=0;i<22;i++){const uint32_t k=hash32(i*41+9);const float a=-1.5f+3.f*(i+rnd(k))/22,r=112+74*rnd(k+1);V o=on(a,r);o.y=top({o.x,o.z})-1;coral(b,o,6+5*rnd(k+2),uint32_t(i)+4);}
    }
    // The power house, on the lip of the vent it lives off.
    static void hephaestus(Builder& b){
        stand(b,R::at(R::HEPHAESTUS),12);const V o={};
        World::turn(b,{{62,0},{62,16},{58,20}},8,o);solid(b,Builder::octagon(62,24),0,20,790);
        rooms(b,Builder::octagon(46,14),20,78,791);
        b.mat=CONCRETE;b.id=790;World::turn(b,{{44,82},{45,86},{43,96},{34,109},{18,118},{0,121}},24,o);
        for(int i=0;i<8;i++){const float a=TAU*(i+.5f)/8;b.tube({V{45.f*sinf(a),80,45.f*cosf(a)},V{35.5f*sinf(a),109,35.5f*cosf(a)},V{4*sinf(a),122,4*cosf(a)}},2.2f,1.6f,6);}
        // the mouth of the furnace, and a gear about it
        vector<P> arch={{0,34},{-17,22},{17,22},{17,46}};for(int i=1;i<8;i++)arch.push_back({17*cosf(PI*i/8),46+17*sinf(PI*i/8)});arch.push_back({-17,46});arch.push_back({-17,22});
        b.mat=GLOW;b.id=LAVA;b.slab(arch,44,47.5f);
        b.mat=IRON;b.id=0;for(int k=-2;k<=2;k++)b.tube({{k*6.4f,22,49},{k*6.4f,k%2?60.f:62.f,49}},1.1f,1.1f,5);b.tube({{-17,40,49},{17,40,49}},1.2f,1.2f,5);
        vector<V> ring;for(int i=0;i<=20;i++){const float a=PI*i/20;ring.push_back({22*cosf(a),46+22*sinf(a),48});}b.mat=BRASS;b.tube(ring,2.6f,2.6f,8);for(int i=0;i<=10;i++){const float a=PI*i/10;b.tube({{24*cosf(a),46+24*sinf(a),48},{29*cosf(a),46+29*sinf(a),48}},2.4f,2.0f,6);}
        // chimneys, banded, with the glow of the fire in their throats
        const float stack[][4]={{-54,-8,152,9},{-33,-34,184,10},{35,-32,168,10},{57,-6,138,9},{5,-46,202,11}};
        for(const auto& q:stack){const float r=q[3],h=q[2];const V c={q[0],0,q[1]};b.mat=CONCRETE;b.id=792;
            World::turn(b,{{r*1.35f,0},{r*1.25f,30},{r,46},{r*.80f,h-10},{r*1.05f,h-8},{r*1.05f,h}},14,c);for(float y=.35f;y<.9f;y+=.18f)World::turn(b,{{r,h*y},{r*1.08f,h*y+1},{r*1.08f,h*y+4},{r,h*y+5}},14,c);
            b.mat=GLOW;b.id=LAVA;World::turn(b,{{r*.96f,h-1.4f},{r*.6f,h+1.8f},{0,h+3}},14,c);b.id=RED;for(int e:{-1,1})b.ball(c+V{e*r*.9f,h*.72f,r*.5f},1.4f,6);}
        // The rooms of Central Control under the dome, lit all the way round.
        b.mat=GLOW;b.id=WARM;World::turn(b,{{47.5f,81.5f},{47.5f,91}},32,o);b.mat=BRASS;b.id=0;for(float y:{80.5f,92.f})World::turn(b,{{46,y-1.6f},{50,y-1.2f},{50,y+1.2f},{46,y+1.6f}},32,o);
        for(int i=0;i<26;i++){const float a=TAU*(i+.5f)/26;b.tube({V{48.4f*sinf(a),80,48.4f*cosf(a)},V{48.4f*sinf(a),92,48.4f*cosf(a)}},1.1f,1.1f,5);}
        field_of_fire(b);
        b.mat=IRON;b.id=0;b.tube({{-88,122,52},{88,122,52}},1.6f,1.6f,6);for(float x:{-56.f,-20.f,20.f,56.f})b.tube({{x,20,abs(x)>40?40.f:46.f},{x,122,52}},1.4f,1.4f,6);
        b.mat=GLOW;b.id=AMBER;write(b,"HEPHAESTUS",{0,135,53},19,1.6f,AMBER,0,false,.20f);
        write(b,"CENTRAL CONTROL",{0,113,55},9.5f,.95f,AMBER,0,false,.22f);
    }
    // A store with round corners, on the very edge. It leans a little already.
    static void store(Builder& b){
        stand(b,R::at(R::DEPARTMENT_STORE));b.Y=norm(V{-.035f,1,.045f});b.X=norm(cross(b.Y,V{0,0,1}));b.Z=cross(b.X,b.Y);
        solid(b,rect(-62,62,-52,46),-46,6,793);float y=6;
        for(int i=0;i<5;i++){const float w=52-4*i,h=i?40:34;
            vector<P> f;                                           // front corners rounded, back square
            for(int k=0;k<=6;k++){const float a=PI*.5f*k/6;f.push_back({-w+18-18*cosf(a),22+18*sinf(a)});}
            for(int k=0;k<=6;k++){const float a=PI*.5f*k/6;f.push_back({w-18+18*sinf(a),22+18*cosf(a)});}
            f.push_back({w,-44});f.push_back({-w,-44});rooms(b,f,y,y+h,794+i);y+=h+4;}
        b.mat=GLOW;b.id=AMBER;for(int e:{-1,1})b.tube({{e*7.f,20,47},{e*7.f,182,47},{0,190,47}},1.2f,1.2f,6);
        b.mat=IRON;b.id=0;for(float x:{-52.f,-18.f,18.f,52.f})b.tube({{x,190,22},{x,292,24}},1.4f,1.4f,6);b.mat=GLOW;write(b,"FONTAINE'S",{0,276,27},19,1.7f,PALE,0,false,.2f);
    }
    // The computer that thinks for the city, by itself behind a ring wall. Its front is all lamps.
    static void den(Builder& b){
        stand(b,R::at(R::MINERVAS_DEN));
        b.mat=CONCRETE;b.id=795;World::turn(b,{{60,-30},{60,22},{56,26},{54,22},{54,-30}},28,{});
        solid(b,Builder::octagon(40,12),-30,216,796,2);solid(b,Builder::octagon(30,9),216,262,796,2);solid(b,Builder::octagon(18,6),262,284,796,2);
        b.mat=GLOW;for(int i=0;i<9;i++)for(int j=0;j<20;j++){const uint32_t h=hash32(i*131u+j*977u);if(rnd(h)<.42f)continue;b.id=rnd(h+1)<.12f?RED:rnd(h+2)<.25f?AMBER:MINT;b.box(-26+i*6.f,-23+i*6.f,44+j*7.4f,47.2f+j*7.4f,39.5f,41.2f,.2f);}
        b.mat=IRON;b.id=0;for(int e:{-1,1}){b.tube({{e*9.f,284,0},{e*9.f,330,0}},1.2f,.6f,6);}b.tube({{-9,318,0},{9,318,0}},.8f,.8f,5);
        b.mat=GLOW;write(b,"MINERVA'S",{0,247,31},12.5f,1.1f,PALE,0,false,.20f);write(b,"DEN",{0,229,31},12.5f,1.1f,PALE,0,false,.20f);
    }
    // ---- the west -------------------------------------------------------
    static void depot(Builder& b){
        stand(b,R::at(R::ATLANTIC_EXPRESS));const float w=62,spring=78;
        solid(b,rect(-74,74,-84,70),-40,14,800);solid(b,rect(-74,-60,-84,72),14,spring+8,800);solid(b,rect(60,74,-84,72),14,spring+8,800);
        // the shed: a vault of glass on ribs, its front a fan of lit panes
        b.mat=CONCRETE;b.id=801;for(int k=0;k<14;k++){const float a=PI*k/14,c=PI*(k+1)/14;b.quad({-w*cosf(a),spring+w*sinf(a),-84},{-w*cosf(a),spring+w*sinf(a),66},{-w*cosf(c),spring+w*sinf(c),66},{-w*cosf(c),spring+w*sinf(c),-84});}
        vector<P> fan={{0,spring}};for(int k=0;k<=18;k++)fan.push_back({(w-3)*cosf(PI*k/18),spring+(w-3)*sinf(PI*k/18)});b.mat=GLASSHOUSE;b.id=802;
        for(size_t k=1;k+1<fan.size();k++)b.tri({0,spring,64},{fan[k].x,fan[k].y,64},{fan[k+1].x,fan[k+1].y,64},{0,spring},fan[k],fan[k+1]);
        b.mat=IRON;b.id=0;for(int k=0;k<=8;k++){const float a=PI*k/8;b.tube({{12*cosf(a),spring+12*sinf(a),66},{w*cosf(a),spring+w*sinf(a),66}},1.7f,1.7f,6);}
        for(float r:{12.f,36.f,62.f}){vector<V> p;for(int k=0;k<=20;k++)p.push_back({r*cosf(PI*k/20),spring+r*sinf(PI*k/20),66});b.tube(p,r>60?3.2f:1.6f,-1,7);}
        for(float z:{-60.f,-20.f,20.f,50.f}){vector<V> p;for(int k=0;k<=16;k++)p.push_back({(w+1)*cosf(PI*k/16),spring+(w+1)*sinf(PI*k/16),z});b.tube(p,2.4f,2.4f,6);}
        b.mat=GLOW;b.id=AMBER;for(int k=0;k<=16;k++)b.ball({(w+4)*cosf(PI*k/16),spring+(w+4)*sinf(PI*k/16),68},1.7f,8);
        // two lines run out from under it, and an express waits with its lamps lit
        for(int e:{-1,1}){b.mat=TUBE;b.id=803;b.tube({{e*26.f,34,60},{e*26.f,34,96}},17,17,14);b.mat=CONCRETE;b.id=801;b.box(e*26-24,e*26+24,-40,16,60,100,1);}
        b.mat=IRON;b.id=0;b.ball({-26,34,97},14,14);b.mat=GLOW;b.id=PALE;for(int e:{-1,1})b.ball({-26+e*6.f,33,110},2.6f,8);b.ball({-26,42,109},2.2f,8);
        // the clock
        rooms(b,rect(76,110,-30,4),-40,226,804);solid(b,rect(79,107,-27,1),226,262,800);solid(b,rect(84,102,-22,-4),262,280,800,1,.6f);
        vector<V> dial;for(int k=0;k<=24;k++)dial.push_back({93+11*sinf(TAU*k/24),244+11*cosf(TAU*k/24),3});b.mat=GLOW;b.id=AMBER;b.tube(dial,1.3f,1.3f,6);b.tube({{93,244,3},{93,252,3}},.8f,.8f,5);b.tube({{93,244,3},{98,241,3}},.8f,.8f,5);
        write(b,"ATLANTIC",{-6,170,60},15,1.3f,AMBER,0,false,.20f);write(b,"EXPRESS",{-6,150,64},15,1.3f,AMBER,0,false,.20f);
        b.mat=IRON;b.id=0;for(float x:{-52.f,40.f})b.tube({{x,110,58},{x,180,58}},1.4f,1.4f,6);b.tube({{-56,140,58},{44,140,58}},1.4f,1.4f,6);
    }
    static void wharf(Builder& b){
        stand(b,R::at(R::NEPTUNES_BOUNTY)+P{78,0});solid(b,rect(-66,66,-50,60),-60,10,805);
        for(int i=0;i<3;i++){const float x=-44+44.f*i,h=92-10*abs(i-1);rooms(b,rect(x-20,x+20,-44,30),10,h,806+i);
            b.mat=CONCRETE;b.id=805;b.quad({x-23,h,33},{x+23,h,33},{x,h+20,33},{x,h+20,33});b.quad({x+23,h,33},{x+23,h,-46},{x,h+20,-46},{x,h+20,33});b.quad({x-23,h,-46},{x-23,h,33},{x,h+20,33},{x,h+20,-46});
            b.mat=GLOW;b.id=DIM;b.slab({{x,20},{x-9,12},{x+9,12},{x+9,30},{x+5,37},{x-5,37},{x-9,30},{x-9,12}},30,32);}
        b.mat=IRON;b.id=0;b.tube({{52,10,48},{52,132,48}},2.4f,2.f,6);b.tube({{30,120,48},{104,146,48}},2.f,1.4f,6);b.tube({{52,150,48},{104,146,48}},.8f,.8f,5);b.tube({{98,144,48},{98,92,48}},.7f,.7f,5);b.ball({98,88,48},5,8);
        b.mat=GLOW;write(b,"NEPTUNE'S",{4,208,34},17,1.4f,PALE,0,false,.18f);write(b,"BOUNTY",{4,184,34},17,1.4f,PALE,0,false,.18f);
        b.mat=IRON;b.id=0;for(float x:{-40.f,-8.f,24.f})b.tube({{x,96,30},{x,220,32}},1.4f,1.4f,6);
    }
    // A way through the rock between the wharf and Arcadia, for whoever would rather not be seen.
    static void hideout(Builder& b){
        stand(b,R::at(R::SMUGGLERS_HIDEOUT),14);b.mat=BASALT;b.id=71;
        b.net([](V p){const float n=9*field.f(p.x*1.3f+7,p.y*1.4f)+9*field.f(p.z*1.4f+50,p.y*1.2f+p.x*.6f);
            float d=sdf::ellipsoid(p,{58,112,46})+n;d=sdf::blend(d,sdf::ellipsoid(p-V{-62,0,4},{52,50,34})+n,22);d=sdf::blend(d,sdf::ellipsoid(p-V{64,0,-6},{54,58,34})+n,22);
            return sdf::carve(d,-sdf::capsule(p,{0,26,64},{-8,30,-10},21,13),5);},{-128,-6,-62},{130,126,66},3.6f);
        b.mat=GLOW;b.id=AMBER;b.ball({-4,34,10},2.4f,8);b.ball({15,42,30},1.6f,8);b.mat=IRON;b.id=0;b.tube({{15,42,30},{15,60,30}},.5f,.5f,4);
        b.mat=HULLRED;b.id=0;b.box(-14,-2,6,16,26,38,.6f);b.box(-10,0,16,24,28,38,.6f);b.box(6,15,6,15,22,32,.6f);      // crates
    }
    // ---- the middle and the north ---------------------------------------
    static void market(Builder& b){
        stand(b,R::at(R::FARMERS_MARKET));solid(b,rect(-58,58,-40,44),-20,12,810);
        for(int i=0;i<3;i++){const float x=-38+38.f*i;                           // three vaults of green glass over the stalls
            rooms(b,rect(x-17,x+17,-36,38),12,70,811+i);b.mat=GLASSHOUSE;b.id=814;const float r=18;
            for(int k=0;k<10;k++){const float a=PI*k/10,c=PI*(k+1)/10;b.tri({x+r*cosf(a),74+r*sinf(a),40},{x+r*cosf(c),74+r*sinf(c),40},{x,74,40},{r*a,0},{r*c,0},{r*a,9});
                b.quad({x+r*cosf(a),74+r*sinf(a),40},{x+r*cosf(a),74+r*sinf(a),-36},{x+r*cosf(c),74+r*sinf(c),-36},{x+r*cosf(c),74+r*sinf(c),40});}
            b.mat=IRON;b.id=0;vector<V> p;for(int k=0;k<=12;k++)p.push_back({x+r*cosf(PI*k/12),74+r*sinf(PI*k/12),41});b.tube(p,1.6f,1.6f,6);}
        b.mat=IRON;b.id=0;for(float x:{-50.f,0.f,50.f})b.tube({{x,80,34},{x,206,34}},1.4f,1.4f,6);
        b.mat=GLOW;write(b,"FARMERS",{0,204,36},17,1.45f,MINT,0,false,.20f);write(b,"MARKET",{0,181,36},17,1.45f,MINT,0,false,.20f);
    }
    static void range(Builder& b){
        stand(b,R::RANGE);solid(b,rect(-52,52,-34,34),-20,124,815);rooms(b,rect(-46,46,-28,35.5f),18,74,816);solid(b,rect(-32,32,-24,24),124,214,815);
        const V o={0,250,8};b.mat=IRON;b.id=0;for(float x:{-14.f,14.f})b.tube({{x,184,5},{x,272,5}},1.4f,1.4f,6);
        for(int k=0;k<4;k++){vector<V> p;const float r=6+9.f*k;for(int i=0;i<=32;i++)p.push_back(o+V{r*sinf(TAU*i/32),r*cosf(TAU*i/32),0});b.mat=GLOW;b.id=k%2?PALE:RED;b.tube(p,1.35f,1.35f,6);}
        b.id=RED;b.ball(o,2.6f,8);write(b,"FIRING",{0,206,26},12.5f,1.1f,PALE,0,false,.18f);write(b,"RANGE",{0,190,26},12.5f,1.1f,PALE,0,false,.18f);
    }
    static void resort(Builder& b){                          // terraces, with a shell of light over the baths
        stand(b,R::ADONIS);float y=-50;const float s[][3]={{56,40,150},{47,34,226},{37,28,286},{26,20,326}};
        for(int i=0;i<4;i++){rooms(b,rect(-s[i][0],s[i][0],-s[i][1],s[i][1]),y,s[i][2],820+i);y=s[i][2];}
        b.mat=GLOW;b.id=AMBER;for(int k=-4;k<=4;k++){const float a=k*.30f;b.tube({V{6*sinf(a),334,20},V{30*sinf(a),330+30*cosf(a),20}},1.1f,1.1f,5);}
        write(b,"ADONIS",{0,308,31},25,2.0f,PALE,0,false,.22f);
    }
    // The far north end: a hall in steps, and on it a torch, for the one who stole the fire.
    static void prometheus(Builder& b){
        b.yaw(0);b.k=1;b.O={};float y=-170;const float s[][3]={{100,60,176},{80,48,246},{58,36,300}};
        for(int i=0;i<3;i++){const float w=s[i][0],z=s[i][1],h=s[i][2];rooms(b,rect(-w,w,-z,z),y,h,840+i);
            for(int k=-3;k<=3;k++)solid(b,rect(k*w*.30f-2.6f,k*w*.30f+2.6f,z-1,z+4),y,h+7-2*abs(k),840);
            y=h;}
        b.mat=IRON;b.id=0;for(float x:{-70.f,-24.f,24.f,70.f})b.tube({{x,246,46},{x,420,50}},1.7f,1.7f,6);for(float q:{366.f,402.f})b.tube({{-132,q,50},{132,q,50}},1.5f,1.5f,6);
        b.mat=GLOW;write(b,"POINT",{0,420,54},27,2.4f,PALE,0,false,.22f);write(b,"PROMETHEUS",{0,384,54},27,2.4f,PALE,0,false,.22f);
        b.mat=STATUE;b.id=0;World::turn(b,{{20,300},{15,350},{9,438},{8,452},{13,456},{13,461},{26,472},{37,488},{39,496},{33,496}},20,{0,0,8});
        for(int k=0;k<10;k++){const float a=TAU*k/10;b.tube({V{15*sinf(a),458,8+15*cosf(a)},V{41*sinf(a),494,8+41*cosf(a)},V{45*sinf(a),506,8+45*cosf(a)}},2.2f,1.2f,6);}
        b.mat=GLOW;for(int k=0;k<7;k++){const float a=TAU*k/7,h=k?46+34*rnd(hash32(k*3+1)):104.f,r=k?20.f:0.f,w=k?9.f:16.f;vector<V> p;for(int i=0;i<=7;i++){const float u=i/7.f;p.push_back({r*sinf(a)*(1-.75f*u)+5*sinf(u*5+k),492+h*u,8+r*cosf(a)*(1-.75f*u)});}
            b.id=k?LAVA:AMBER;for(int i=0;i<7;i++){auto fat=[&](float u){return w*(.62f+1.3f*u)*powf(1-u,.9f)+.3f;};b.tube({p[i],p[i+1]},fat(i/7.f),fat((i+1)/7.f),10);}}
    }
    // ---- the east, along the trench --------------------------------------
    static void futuristics(Builder& b){
        stand(b,R::at(R::FONTAINE_FUTURISTICS));solid(b,Builder::octagon(70,26),-60,16,825);
        b.mat=CITY;b.id=826;World::turn(b,{{44,16},{44,300}},30,{});b.mat=CONCRETE;b.id=825;
        for(float y:{84.f,156.f,228.f})World::turn(b,{{44,y},{48,y+2},{48,y+8},{44,y+10}},30,{});
        World::turn(b,{{46,298},{47,304},{40,318},{24,334},{10,344},{0,346}},30,{});
        for(int k=0;k<5;k++){const float a=-1.0f+.5f*k;b.yaw(a);b.slab({{44,-40},{66,-40},{64,150},{58,280},{44,330}},-2.4f,2.4f);b.slab({{-44,-40},{-44,330},{-58,280},{-64,150},{-66,-40}},-2.4f,2.4f);}
        b.yaw(0);b.mat=IRON;b.id=0;b.tube({{0,344,0},{0,384,0}},2,.5f,6);b.mat=GLOW;b.id=MINT;for(int k=0;k<3;k++){vector<V> p;for(int i=0;i<=20;i++)p.push_back({(13-3.5f*k)*sinf(TAU*i/20),354+9.f*k,(13-3.5f*k)*cosf(TAU*i/20)});b.tube(p,1.1f,1.1f,5);}
        write(b,"FONTAINE",{0,276,52},19,1.6f,PALE,0,false,.18f);write(b,"FUTURISTICS",{0,252,52},14.5f,1.3f,PALE,0,false,.16f);
    }
    static void persephone(Builder& b){                       // nobody's name is on it
        stand(b,R::at(R::PERSEPHONE));solid(b,Builder::octagon(50,16),-70,18,830);b.mat=CONCRETE;b.id=831;
        World::turn(b,{{38,18},{42,60},{42,96},{52,104},{52,128},{44,134},{36,156},{20,170},{0,174}},24,{});
        for(int i=0;i<12;i++){const float a=TAU*i/12;b.tube({{53*sinf(a),100,53*cosf(a)},{53*sinf(a),132,53*cosf(a)},{37*sinf(a),158,37*cosf(a)}},2.2f,2.2f,6);}
        b.mat=GLOW;b.id=RED;for(int i=0;i<12;i++){const float a=TAU*(i+.5f)/12;b.ball({52.6f*sinf(a),116,52.6f*cosf(a)},2.2f,8);}
        b.mat=IRON;b.id=0;for(int e:{-1,1})b.tube({{44,60,e*16.f},{96,-90,e*20.f}},3.4f,3.4f,7);        // held over the drop
    }
    static void arcadia(Builder& b){                          // its name stands on the cornice of the hall, round the front
        const V o={World::HEART.x,0,World::HEART.y};b.O={};b.yaw(0);const float r=World::BELL*1.09f;
        const char* name="ARCADIA";const float cap=25,gap=.40f,half=width(name,cap,gap)/2;float x=-half;
        for(const char* c=name;*c;c++){
            const Glyph g=glyph(*c);const float a=(x+g.wide*cap/2)/r;const V side={cosf(a),0,-sinf(a)},at=o+V{sinf(a)*r,158,cosf(a)*r};
            b.mat=GLOW;b.id=MINT;for(const auto& line:g.stroke){vector<V> p;for(P q:line)p.push_back(at+side*((q.x-g.wide/2)*cap)+V{0,q.y*cap,0});for(size_t n=0;n<p.size();n++){if(n)b.tube({p[n-1],p[n]},2.1f,2.1f,6);b.ball(p[n],2.1f,6);}}
            b.mat=IRON;b.id=0;b.tube({at+V{0,-8,-3},at+V{0,cap+2,-3}},1.2f,1.2f,5);
            x+=(g.wide+gap)*cap;
        }
    }
    // The smaller stops of the Metro: a round door in a ring of light, big enough for one
    // bathysphere. Each is dressed like the district it is in.
    enum Dress {WORKS,GARDENS,STALLS,HEIGHTS,WHARF_};
    static void stop(Builder& b,V o,float k_,Dress dress){
        b.yaw(0);b.O=o;b.k=k_;const uint32_t lamp[]={AMBER,MINT,AMBER,AMBER,PALE};
        auto ring=[&](float r,float z,float thick){vector<V> p;for(int i=0;i<=32;i++)p.push_back({r*sinf(TAU*i/32),r*cosf(TAU*i/32),z});b.tube(p,thick,thick,7);};
        b.mat=IRON;b.id=0;ring(18,0,2.4f);b.mat=GLASSHOUSE;b.id=814;for(int i=0;i<24;i++){const float p=TAU*i/24,q=TAU*(i+1)/24;b.tri({15*sinf(q),15*cosf(q),-3},{15*sinf(p),15*cosf(p),-3},{0,0,-3},{15*sinf(q),15*cosf(q)},{15*sinf(p),15*cosf(p)},{});}
        b.mat=GLOW;b.id=lamp[dress];ring(15.4f,1,1.05f);
        if(dress==WORKS){                                       // riveted iron, with pipes and a slot of furnace light
            b.mat=CONCRETE;b.id=783;b.box(-27,27,-34,26,-22,-4,.8f);b.mat=IRON;b.id=0;for(int e:{-1,1}){b.tube({{e*24.f,-34,0},{e*24.f,22,0},{e*17.f,33,-6},{e*17.f,46,-10}},2.6f,2.6f,8);for(int i=0;i<5;i++)b.ball({e*20.f,-28+12.f*i,-3},1.2f,6);}
            b.mat=GLOW;b.id=LAVA;for(int i=-1;i<=1;i++)b.box(i*9.f-3,i*9.f+3,20,22.5f,-4,-3,.2f);
        }else if(dress==GARDENS){                               // bronze stems that branch and close over it
            b.mat=CONCRETE;b.id=783;b.box(-22,22,-36,-17,-16,2,.8f);b.mat=BRASS;b.id=0;
            for(int e:{-1,1})for(int i=0;i<3;i++){vector<V> p;const float out=22+5.f*i;for(int j=0;j<=9;j++){const float u=j/9.f;p.push_back({e*out*cosf(u*1.45f)*(1-.1f*u),-30+(50+7*i)*sinf(u*1.5f),2});}b.tube(p,1.5f,.7f,6);
                for(int j=2;j<9;j++){const V q=p[j];b.slab({{q.x,q.y},{q.x+e*3.2f,q.y+4.6f},{q.x+e*.6f,q.y+7},{q.x-e*1.6f,q.y+3}},1.6f,2.4f);}}
        }else if(dress==STALLS){                                // the awning of a stall, in stripes, on two poles
            for(int i=0;i<8;i++){const float a=-28+7.f*i;b.mat=i%2?HULLRED:CONCRETE;b.id=i%2?40:783;b.quad({a,13,14},{a+7,13,14},{a+7,27,-6},{a,27,-6});b.quad({a+7,12.6f,14},{a,12.6f,14},{a,26.6f,-6},{a+7,26.6f,-6});}
            b.mat=IRON;b.id=0;for(int e:{-1,1})b.tube({{e*27.f,-30,13},{e*27.f,13,13}},1.1f,1.1f,6);b.mat=GLOW;b.id=AMBER;for(int e:{-1,1})b.ball({e*27.f,8,14.5f},2.2f,8);
        }else if(dress==HEIGHTS){                               // steps of gilt stone and a sunburst
            b.mat=PLATE;b.id=0;for(int i=0;i<3;i++)b.box(-30.f+5*i,30.f-5*i,-34.f+4*i,20.f+7*i,-16.f+2*i,-10.f+3*i,.8f);b.mat=BRASS;b.id=0;
            for(int i=-4;i<=4;i++){const float a=i*.30f;b.tube({{20*sinf(a),20*cosf(a),1},{(i%2?30.f:37.f)*sinf(a),(i%2?30.f:37.f)*cosf(a),-1}},1.1f,.5f,6);}
        }else{                                                   // old timber, a net hung out, floats on it
            b.mat=CONCRETE;b.id=781;for(float x:{-26.f,-20.f,20.f,26.f})b.tube({{x*1.06f,-60,2},{x*.94f,30+5*sinf(x),-1}},2.0f,1.6f,6);b.box(-30,30,21,25,-5,4,.6f);b.box(-28,28,-25,-21,-5,6,.6f);
            b.mat=IRON;b.id=0;for(int i=0;i<6;i++){const float x=27+5.5f*i;b.tube({{x,24.f-3*i,0},{x-3,-6.f-3*i,2}},.4f,.4f,4);b.tube({{27,20.f-6*i,0},{54,6.f-6*i,2}},.4f,.4f,4);}
            b.mat=GLOW;b.id=AMBER;for(int e:{-1,1})b.ball({e*23.f,17,5},2.0f,8);
        }
        b.k=1;b.O={};
    }
    static void metro(Builder& b){
        stop(b,{-372,130,-286},.86f,WORKS);stop(b,{477,124,-208},.86f,GARDENS);stop(b,{745,116,-294},.86f,STALLS);
        stop(b,{398,206,-850},1.35f,HEIGHTS);stop(b,{-352,118,-352},.86f,WHARF_);
    }
    static void all(Builder& b){
        metro(b);
        for(size_t i=0;i<std::size(R::TOWER);i++)tower(b,R::TOWER[i].at,R::TOWER[i].half,R::TOWER[i].height,900+uint32_t(i)*7);
        for(size_t i=0;i<std::size(R::WALK);i++){const auto& w=R::WALK[i];const auto &p=R::TOWER[w.from],&q=R::TOWER[w.to];const P d=norm(V{q.at.x-p.at.x,q.at.y-p.at.y,0}).xy(),a=p.at+d*(p.half*.90f),c=q.at-d*(q.half*.90f);gallery(b,{a.x,w.up,a.y+8},{c.x,w.up,c.y+8},40+uint32_t(i)*13,w.grow);}
        hephaestus(b);store(b);den(b);depot(b);wharf(b);hideout(b);market(b);range(b);resort(b);futuristics(b);persephone(b);arcadia(b);
        b.O={};b.yaw(0);b.k=1;
    }
};
