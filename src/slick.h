#pragma once
#include "fuel.h"
#include "volume.h"
// Where the fuel lies in the world, the same for every camera. Its place is in the lighthouse's own frame, in decimetres,
// and its time is that of the shot in which Jack comes up: 0 is 0:06 of the film. He comes up 73 metres south of the tower
// with the slick between him and it. The current, which runs north-east there, takes all that floats past the tower on its
// east side, 120 metres until the tail goes under, at 26 seconds of the ride.
struct Slick {
    static constexpr float BEGINS=4.5f,SINKS=112;                      // the current is told from the cut to the lighthouse on
    static constexpr P CAME{225.2f,736.2f};static constexpr float YAW=.62f;      // his lens, and which way it looks
    struct Place {P at;float yaw,later;bool turned;float size;};       // seen from where, and what makes one unlike another
    static constexpr Place PLACES[]={{CAME,YAW,0,false,1},{{-802,-414},YAW,2.625f,true,.58f},{{936,-266},YAW+.25f,1.25f,true,.8f},{{360.2f,2616.3f},.2f,6,false,.62f}};
    static constexpr int HIS=3;                                        // the one over the piece of the cabin he was in: src/plunge.h
    static P drift(float t){const float u=max(0.f,t-BEGINS),all=SINKS-BEGINS;return P{682.1f,-984.1f}*(u*u/(u+6)*(all+6)/(all*all));}
    // The tail, from where that lens was: how it leans, how far it has turned, and how much of it is under.
    static constexpr P TAIL{-112,262},WING{150,207};
    struct Lean {float a,turn,under;};
    static Lean tail(float t){const float u=max(0.f,t-BEGINS),v=min(t,BEGINS);return{1.14f+.035f*v+.30f*(1-expf(-u/30))+.022f*sinf(2*t),.38f+.05f*sinf(1.3f*t),16+4.5f*v+102*u/(SINKS-BEGINS)};}
    static V right(float yaw=YAW){return{cosf(yaw),0,-sinf(yaw)};}
    static V ahead(float yaw=YAW){return{-sinf(yaw),0,-cosf(yaw)};}
    static P spot(P from,float t){const V r=right(),f=ahead();const P d=drift(t);return{CAME.x+r.x*from.x+f.x*from.y+d.x,CAME.y+r.z*from.x+f.z*from.y+d.y};}
};
// What burns lights whatever stands round it, for every camera the same: all four places, also behind the lens.
struct Blaze;
struct Fires {
    struct Ember {V at,light;};vector<Ember> all;const vector<Blaze>* blazes=nullptr;
    static constexpr float LIT=11000,WALL=25000;                        // the lens cannot show how bright flames are: what they light tells it
    // A wall of fire is no point: near by it is all round, and only from farther off it falls away. Rain and smoke take the rest.
    static float falls(float far){return LIT*expf(-sqrtf(far)/700)/(far+WALL);}
    // It reaches round an edge.
    V on(V p,V n)const{V sum;for(const auto& e:all){const V q=e.at-p;const float far=dot(q,q);sum+=e.light*(falls(far)*max(0.f,(dot(n,q)/sqrtf(far)+.3f)/1.3f));}return sum;}
    // One of them, the likelier the more of its light gets here, and a place in its flames, which are some 15 metres wide:
    // where to look for a shadow.
    V one(V p,float pick,float a,float b)const{float sum=0;const auto w=[&](const Ember& e){const V q=e.at-p;return e.light.x/(dot(q,q)+WALL);};for(const auto& e:all)sum+=w(e);
        for(const auto& e:all){if((pick-=w(e)/sum)<=0||&e==&all.back())return e.at+V{150*(a-.5f),110*(b-.4f),150*(fract(7*a+b)-.5f)};}
        return p;}
    V gleam(V p,V mirror,float power)const{V sum;for(const auto& e:all){const V q=e.at-p;const float far=dot(q,q);sum+=e.light*(falls(far)*powf(clamp(dot(mirror,q)/sqrtf(far)),power)*(power+8)*.08f);}return sum;}
    V flames(V p,V d)const;                                            // what one sees of them that way
};
// One slick at one moment, on the sea as it runs there.
struct Blaze {
    static constexpr float M=10;                                       // units in a metre
    static constexpr int GX=56,GZ=38;static constexpr float G=1.2f,HALF=.5f*Fuel::WIDE,DEEP=Fuel::DEEP,HIGH=Fuel::FAR.tall();
    static constexpr float LEFT=Fuel::ALOFT.left,FRONT=Fuel::ALOFT.front,BACK=FRONT+Fuel::ALOFT.z*Fuel::ALOFT.size,TOP=Fuel::ALOFT.tall();      // how far its smoke goes
    static constexpr int AX=68,AZ=32;static constexpr float A=2.5f;
    using Ember=Fires::Ember;
    const Fuel& fuel;float t;P at;V right,ahead;bool turned;V sky{.0044f,.0088f,.0104f};float level,size,m;      // m: units in a metre of the simulation, which a smaller pool has fewer of
    vector<float> sea=vector<float>(GX*GZ),tops=vector<float>(GX*GZ);struct Reach {float from=1e3f,to=0;};vector<Reach> aloft=vector<Reach>(AX*AZ);vector<Ember> embers;
    static constexpr int SX=28,SY=9,SZ=19;static constexpr float S=2.4f;vector<V> shine=vector<V>(SX*SY*SZ);      // what the fire throws on its own smoke
    static constexpr int LX=34,LY=14,LZ=16;static constexpr float LS=5;struct Lit {V fire,flash;float open=1;};vector<Lit> lit=vector<Lit>(LX*LY*LZ);    // and on that aloft, and how much of the sky gets there
    float veer=0;                                                      // the wind is one for all of them, however they lie
    // Where it lies. `level` is where the water stands when it is still, `height` below how high it stands somewhere.
    Blaze(const Fuel& fuel_,const Slick::Place& q,float now,float level_):fuel(fuel_),t(now+q.later),at(q.at+Slick::drift(now)),right(Slick::right(q.yaw)),ahead(Slick::ahead(q.yaw)),turned(q.turned),level(level_),size(q.size),m(M*q.size),veer(tanf(q.yaw-Slick::YAW)*(q.turned?-1:1)){}
    template<class Height> Blaze(const Fuel& fuel_,const Slick::Place& q,float now,float level_,Height height):Blaze(fuel_,q,now,level_){
        for(int k=0;k<GZ;k++)for(int i=0;i<GX;i++){const V w=world({(i+.5f)*G-HALF,0,(k+.5f)*G});sea[k*GX+i]=height(P{w.x,w.z})/m;}
        // How high there is anything over each place, so that a ray can pass over the rest.
        vector<float> top(GX*GZ);
        for(bool far:{false,true}){
            const Air& g=Fuel::box(far);if(far?t<Fuel::NEAR.to-1.7f:t>Fuel::NEAR.to)continue;
            const int f=int((t-g.from)*g.kept);
            for(int s=0;s<2;s++){const auto p=fuel.picture(far,f+s);for(int k=0;k<g.z;k++)for(int i=0;i<g.x;i++){const auto& r=p.row(i,k);if(r.to>r.from){float& h=top[min(GZ-1,int((k+.5f)*g.size/G))*GX+min(GX-1,int((i+.5f)*g.size/G))];h=max(h,(r.to+.5f)*g.size);}}}
        }
        {   // The smoke aloft: from where to where there is any.
            const Air& g=Fuel::ALOFT;const int f=int(clamp(t,0.f,g.to-.4f)*g.kept);const auto from=[&](int s){return fuel.picture(Fuel::SMOKE,f+s);};
            for(int s=0;s<2;s++){const auto p=from(s);for(int k=0;k<g.z;k++)for(int i=0;i<g.x;i++){const auto& r=p.row(i,k);if(r.to<=r.from)continue;
                for(int e=-2;e<=2;e++)for(int h=-2;h<=2;h++){Reach& o=aloft[std::clamp(k/2+e,0,AZ-1)*AX+std::clamp(i/2+h,0,AX-1)];o.from=min(o.from,r.from*g.size-3);o.to=max(o.to,r.to*g.size+3);}}}
        }
        {   // What glows, in lumps, and how much of it comes to each place in the smoke.
            const bool far=t>Fuel::NEAR.to-1;const Air& g=Fuel::box(far);const auto p=fuel.picture(far,int((t-g.from)*g.kept+.004f));const int n=int(S/g.size+.5f),X=(g.x+n-1)/n,Z=(g.z+n-1)/n,Y=(g.y+n-1)/n;vector<V> lumps(X*Y*Z);vector<Ember> hot;
            for(int k=0;k<g.z;k++)for(int i=0;i<g.x;i++){const auto& r=p.row(i,k);const uint8_t* c=p.cells(i,k);for(int j=r.from;j<r.to;j++,c+=2)if(c[0]>80)lumps[((j/n)*Z+k/n)*X+i/n]+=glows(c[0]*(Fuel::HOT/255))*(g.size*g.size*g.size*THICK*2.5f*sq(c[1]/255.f));}
            for(int l=0;l<X*Y*Z;l++)if(luma(lumps[l])>.05f)hot.push_back({V{(l%X+.5f)*S-HALF,(l/(X*Z)+.5f)*S,(l/X%Z+.5f)*S},lumps[l]});
            #pragma omp parallel for
            for(int l=0;l<SX*SY*SZ;l++){const V o{(l%SX+.5f)*S-HALF,(l/(SX*SZ)+.5f)*S,(l/SX%SZ+.5f)*S};V sum;for(const auto& e:hot){const V d=e.at-o;const float r=dot(d,d);sum+=e.light*(expf(-.10f*sqrtf(r))/(r+3));}shine[l]=sum/(4*PI);}
            // Aloft the smoke stands in its own light. What comes through is told from a few looks towards the hottest of the fire,
            // and how black it is from below, or how pale from above, by what hangs over it.
            V mid,all;float w=0;for(const auto& e:hot){const float a=luma(e.light);mid+=e.at*a;w+=a;all+=e.light;}if(w>0)mid=mid/w;
            const auto soot=[&](V q){return q.y>0&&q.y<TOP?fuel.gas(q.x,q.y,q.z,t).y:0.f;};
            #pragma omp parallel for schedule(dynamic,8)
            for(int c=0;c<LX*LZ;c++){float over=0;for(int j=LY-1;j>=0;j--){
                const V o{LEFT+(c%LX+.5f)*LS,(j+.5f)*LS,FRONT+(c/LX+.5f)*LS};over+=soot(o+V{0,2,0})*LS;Lit& l=lit[j*LX*LZ+c];l.open=expf(-.55f*over);
                const V d=mid-o;const float r=sqrtf(dot(d,d));if(r>95||w<=0)continue;float way=0;const float n=clamp(r/3,2.f,14.f),ds=max(0.f,r-5)/n;for(float s=.5f;s<n;s++)way+=soot(o+d*(s*ds/r))*ds;l.fire=all*(expf(-.45f*way)/(4*PI*(r*r+60)));}}
        }
        for(int k=0;k<GZ;k++)for(int i=0;i<GX;i++){float h=0;for(int e=-1;e<=1;e++)for(int f=-1;f<=1;f++)h=max(h,top[std::clamp(k+e,0,GZ-1)*GX+std::clamp(i+f,0,GX-1)]);tops[k*GX+i]=h;}
        embers=lights();
    }
    // Its light. What goes into the water comes from where the fuel burns on it: a lamp over each pool.
    static constexpr int BX=5,BZ=2,LOTS=BX*BZ;
    static int lot(float x,float z){return min(BZ-1,int(z/DEEP*BZ))*BX+min(BX-1,int((x+HALF)/Fuel::WIDE*BX));}
    vector<Ember> pools()const{
        float area[LOTS]{};V sum[LOTS];vector<Ember> embers;
        for(float z=.4f;z<DEEP;z+=.8f)for(float x=.4f-HALF;x<HALF;x+=.8f){const float lit=fuel.at(x,z,t).lit*.64f;const int l=lot(x,z);area[l]+=lit;sum[l]+=V{x,0,z}*lit;}
        for(int l=0;l<LOTS;l++)if(area[l]>3){V p=sum[l]/area[l];p.y=wave(p.x,p.z)+2.4f;
            embers.push_back({world(p),V{1.f,.37f,.07f}*(9*min(2.2f,area[l]*size*size/32)*ss(3,5,area[l])*(1+.2f*field.n(6*t,9.f*((l+4)%LOTS))))});}      // the largest is the seventh, and flickers as it always has
        std::sort(embers.begin(),embers.end(),[](const Ember& a,const Ember& b){return a.light.x>b.light.x;});        // the largest first: the water has the light of three or four
        return embers;
    }
    // What goes through the air is as much, and comes from the flames, which the wind blows off the fuel they rise from.
    vector<Ember> lights()const{
        struct Lot {float hot=0;V sum;};Lot lots[LOTS];float burns=0;for(const auto& e:pools())burns+=e.light.x;
        if(burns<.9f)return {};
        constexpr float D=1.5f;
        for(float z=.5f*D;z<DEEP;z+=D)for(float x=.5f*D-HALF;x<HALF;x+=D)for(float y=.5f*D;y<14;y+=D){
            const P g=fuel.gas(x,y,z,t);if(g.x<.4f||g.y<.01f)continue;const float w=min(8.f,luma(glows(g.x)))*min(1.f,D*THICK*g.y);Lot& l=lots[lot(x,z)];l.hot+=w;l.sum+=V{x,y,z}*w;}
        vector<Ember> embers;float part[LOTS];for(int i=0;i<LOTS;i++)part[i]=lots[i].hot;std::sort(part,part+LOTS);const float rest=part[LOTS-6];      // five are enough, and none comes or goes at once
        float kept=0;for(const Lot& l:lots)kept+=max(0.f,l.hot-rest);
        for(const Lot& l:lots)if(const float own=l.hot-rest;own>0){V p=l.sum/l.hot;V w=world(p);w.y+=m*wave(p.x,p.z);embers.push_back({w,V{1.f,.37f,.07f}*(burns*own/kept)});}
        return embers;
    }
    static V middle(const Slick::Place& q,float now){const P d=Slick::drift(now);const V f=Slick::ahead(q.yaw)*(.5f*DEEP*M*q.size);return{q.at.x+d.x+f.x,SEA,q.at.y+d.y+f.z};}
    V world(V p)const{const float z=turned?DEEP-p.z:p.z;const V w=right*(p.x*m)+ahead*(z*m);return{at.x+w.x,level+p.y*m,at.y+w.z};}
    V local(V w)const{const V e{w.x-at.x,0,w.z-at.y};const float z=dot(e,ahead)/m;return{dot(e,right)/m,(w.y-level)/m,turned?DEEP-z:z};}
    V along(V d)const{const float z=dot(d,ahead);return{dot(d,right),d.y,turned?-z:z};}
    float wave(float x,float z)const{const float i=clamp((x+HALF)/G-.5f,0.f,GX-1.01f),k=clamp(z/G-.5f,0.f,GZ-1.01f);const int n=int(k)*GX+int(i);const float p=i-int(i),q=k-int(k);return mix(mix(sea[n],sea[n+1],p),mix(sea[n+GX],sea[n+GX+1],p),q);}
    bool holds(float x,float z)const{return x>-HALF&&x<HALF&&z>0&&z<DEEP;}
    Fuel::Film film(P w)const{const V p=local({w.x,level,w.y});return holds(p.x,p.z)?fuel.at(p.x,p.z,t):Fuel::Film{};}
    // Soot glows as anything does that is so hot: at 1200 degrees fifty times brighter than at 900, and less red.
    static constexpr float THICK=2.2f,LENS=110;                         // how much a metre of it hides, and how the lens is set
    static V glows(float heat){
        static const auto table=[]{std::array<V,256> a;for(int i=0;i<256;i++){const float T=300+1000*(i/255.f*1.8f);const auto at=[&](float um){return expf(-14388/um*(1/T-1/1500.f));};a[i]=V{at(.610f),.21f*at(.550f),.022f*at(.465f)}*LENS;}return a;}();
        const float x=clamp(heat*(255/1.8f),0,254.99f);const int i=int(x);return mix(table[i],table[i+1],x-i);
    }
    V shines(V p)const{
        const float x=clamp((p.x+HALF)/S-.5f,0,SX-1.01f),y=clamp(p.y/S-.5f,0,SY-1.01f),z=clamp(p.z/S-.5f,0,SZ-1.01f);const int i=int(x),j=int(y),k=int(z);const V* s=&shine[(j*SZ+k)*SX+i];constexpr int U=SX*SZ;
        return mix(mix(mix(s[0],s[1],x-i),mix(s[SX],s[SX+1],x-i),z-k),mix(mix(s[U],s[U+1],x-i),mix(s[U+SX],s[U+SX+1],x-i),z-k),y-j);
    }
    // Lightning comes from one side: how much of it gets to each place in the smoke.
    void lightens(const vector<Cloud::Flash>& bolts){
        if(bolts.empty())return;
        const auto soot=[&](V q){return q.y>0&&q.y<TOP?fuel.gas(q.x,q.y,q.z,t).y:0.f;};
        #pragma omp parallel for schedule(dynamic,16)
        for(int l=0;l<LX*LY*LZ;l++){
            V o{LEFT+(l%LX+.5f)*LS,(l/(LX*LZ)+.5f)*LS,FRONT+(l/LX%LZ+.5f)*LS};const V from=world({o.x,o.y,o.z+veer*max(0.f,-o.x-25)});
            for(const auto& b:bolts){
                const V w=mix(b.a,b.b,.3f)*M+V{0,SEA,0}-from;const float r=sqrtf(dot(w,w))/M;const V d=along(w/(r*M));float way=0;
                for(float s:{3.f,7.f,12.f,19.f,28.f})way+=soot(o+d*s)*(s*.42f);
                lit[l].flash+=b.light*(expf(-.55f*way)*1e6f/(r*r+160000));}}
    }
    Lit aloftAt(V p)const{
        const float x=clamp((p.x-LEFT)/LS-.5f,0,LX-1.01f),y=clamp(p.y/LS-.5f,0,LY-1.01f),z=clamp((p.z-FRONT)/LS-.5f,0,LZ-1.01f);const int i=int(x),j=int(y),k=int(z);const Lit* s=&lit[(j*LZ+k)*LX+i];constexpr int U=LX*LZ;
        const auto two=[](const Lit& a,const Lit& b,float f){return Lit{mix(a.fire,b.fire,f),mix(a.flash,b.flash,f),mix(a.open,b.open,f)};};
        return two(two(two(s[0],s[1],x-i),two(s[LX],s[LX+1],x-i),z-k),two(two(s[U],s[U+1],x-i),two(s[U+LX],s[U+LX+1],x-i),z-k),y-j);
    }
    // What burns and smokes on the way from the eye, over what stands behind it. `ray` is a unit long, `far` in decimetres,
    // `wide` how much of the picture a pixel takes in, by its distance.
    void over(V& behind,V eye,V ray,float far,float step,float wide,float clear=1)const{
        const V o=local(eye),d=along(ray);float a=0,b=far/m;
        for(int k=0;k<3;k++){const float p=(&o.x)[k],v=(&d.x)[k],swing=100*veer,lo=k==0?LEFT:k==1?-6.f:FRONT+min(0.f,swing),hi=k==0?HALF:k==1?TOP:BACK+max(0.f,swing);if(fabsf(v)<1e-6f){if(p<lo||p>hi)return;continue;}const float r=(lo-p)/v,s=(hi-p)/v;a=max(a,min(r,s));b=min(b,max(r,s));}
        if(a>=b)return;
        const float cell=mix(Fuel::NEAR.size,Fuel::FAR.size,ss(Fuel::NEAR.to-1.6f,Fuel::NEAR.to-.2f,t));
        // Each point of the picture starts at a depth of its own, or the steps show as stripes.
        uint32_t at[3];memcpy(at,&ray,12);const float dots=rnd(at[0]*73856093u^at[1]*19349663u^at[2]*83492791u^uint32_t(t*24+99));float through=1;V sum;
        // Aloft the smoke stands in heads like a cauliflower: round where they swell, sharp in the creases, and with an edge.
        // They go with the wind. `fine` is how much of the smallest a pixel can show, `at` the height over the sea.
        const auto heads=[&](V p,float fine,float finer,float& bulge){
            const float u=.62f*(p.x+8.2f*t),v=.62f*(p.y-1.6f*t),w=.62f*p.z,n0=field.n(.42f*u+.3f*w,.42f*v+.2f*w),n1=field.n(1.15f*u+.5f*w+n0,1.05f*v),n2=field.n(1.15f*w-.4f*u+17,1.05f*v+5-n0);
            const float n3=fine>0?fine*field.n(2.7f*u+1.3f*w+n1,2.4f*v+1.2f*n2):0,n4=finer>0?finer*field.n(6.3f*u+2.9f*w+n3,5.6f*v+1.4f*n2):0;
            bulge=fabsf(n0)+.6f*fabsf(n1)+.40f*fabsf(n3)+.24f*fabsf(n4);
            // Its flanks sway in eddies of some metres, which the cells of the simulation are too large for. Without them a flank seen from end to end is as straight as a board.
            const float n5=field.n(.33f*v+.10f*u+41,.21f*w-.06f*u),n6=field.n(.29f*v-.08f*u-23,.23f*w+.07f*u+11),calm=ss(6,20,p.y);
            const P g=fuel.gas(p.x+1.9f*n1+.9f*n0+3.f*calm*n6,max(0.f,p.y+1.7f*n0+.8f*n2),p.z+1.9f*n2+3.f*calm*n5,t);const float eat=.30f*max(0.f,.52f-bulge);
            return P{g.x,(.9f*g.y*ss(.01f,.06f,g.y)+.22f*ss(.06f,.16f,g.y))*ss(eat,eat+.022f,g.y)*(.6f+.8f*bulge)};
        };
        const auto look=[&](float s,V& shine,float& soot){
            V p=o+d*s;p.z-=veer*max(0.f,-p.x-25);if(p.z<FRONT||p.z>BACK)return;
            const float in=Fuel::within(p.x,p.y-3,p.z);      // in the flames, or aloft
            if(in<1){const Reach& r=aloft[min(AZ-1,int((p.z-FRONT)/A))*AX+min(AX-1,max(0,int((p.x-LEFT)/A)))];if(in<=0&&(p.y>r.to||p.y<r.from))return;}
            const float top=in<1?TOP:tops[min(GZ-1,max(0,int(p.z/G)))*GX+min(GX-1,max(0,int((p.x+HALF)/G)))];if(top<=0||p.y>top+6||p.y<-6)return;
            const float y=p.y-(p.y<30?wave(p.x,p.z)*ss(30,12,p.y):0);if(y>top||y<-.5f)return;
            // What is finer than a cell are billows and torn edges that go up with the flame, as fine as a pixel shows them.
            const float fine=ss(.30f,.10f,s*wide),finer=ss(.12f,.035f,s*wide);
            if(in<1){
                float bulge,none;const V q{p.x,y,p.z};const P g=heads(q,fine,finer,bulge);
                if(g.y>.004f){
                    // The tops of the heads have the light of the sky, their undersides that of the fire, and the creases neither. Soot is black: it gives back a quarter of what it gets.
                    const Lit l=aloftAt(p);const V to=norm(V{0,3,.5f*DEEP}-q);
                    const auto left=[&](V way){return expf(-THICK*(1.0f*heads(q+way*.8f,fine,0,none).y+1.9f*heads(q+way*2.4f,0,0,none).y));};
                    const float crease=clamp(.15f+2.1f*bulge,.2f,1.7f),over=left({0,1,0});
                    soot=g.y;shine=glows(g.x)+(l.fire*(.010f+.060f*left(to))+sky*(4.2f*l.open*over+.08f)+l.flash*(.10f*(.25f+.75f*over)))*crease;
                }
                if(in<=0)return;
            }
            const V smoke=shine;const float smokes=soot;soot=0;shine=V{};
            const auto both=[&]{shine=mix(smoke*smokes,shine*soot,in);soot=mix(smokes,soot,in);shine=soot>1e-6f?shine/soot:V{};};
            const float u=p.x+.35f*y,v=.8f*y-3.6f*t,w=p.z+.5f*t;
            const float n0=field.n(.42f*u+.3f*w,.42f*v+.2f*w),n1=field.n(1.15f*u+.5f*w+n0,1.05f*v),n2=field.n(1.15f*w-.4f*u+17,1.05f*v+5-n0);
            float n3=0,n4=0,n5=0;if(fine>0){n3=fine*field.n(2.7f*u+1.3f*w+n1,2.4f*v+1.2f*n2);n5=fine*field.n(2.7f*w-1.1f*u+31,2.4f*v+n1);}if(finer>0)n4=finer*field.n(6.3f*u+2.9f*w+n3,5.6f*v+1.4f*n5);
            const float bend=ss(0,1.5f,y)*(.55f*cell+.35f);
            const V q{p.x+bend*(n1+.45f*n3+.2f*n4),max(0.f,y+.9f*bend*(n0+.5f*n5)),p.z+bend*(n2+.45f*n5+.2f*n4)};const P g=fuel.gas(q.x,q.y,q.z,t);if(g.x<.05f&&g.y<.004f){both();return;}
            // Where there is little of it the billows eat into the edge, so that it is torn and not faded out.
            const float curl=.55f*n0+.45f*n1+.38f*n3+.26f*n4,ends=ss(HIGH,HIGH-8,y),most=mix(.35f,1.f,clamp(2.2f*g.y)),torn=ss(-.02f,.26f,(g.y/most-.20f*(.36f-curl)));
            const float heat=g.x*(.25f+.75f*ends)*(1+.07f*n1+.075f*n3+.05f*n4+.04f*n5),thick=g.y*ends*torn*max(.15f,1+.8f*curl);
            // The heads of the billows have the light, the folds between them have not.
            const float head=clamp(1+1.6f*curl,.10f,2.5f);const Lit l=aloftAt(p);V fire=in>0?shines(p)*in+l.fire*(1-in):l.fire;
            // Soot is black: it gives back a quarter of what light it gets. The sky comes from above, and what hangs over a place takes it.
            const float under=thick>.02f&&g.x<.5f?expf(-1.6f*fuel.gas(q.x,q.y+1.1f,q.z,t).y-2.8f*fuel.gas(q.x,q.y+3,q.z,t).y):1;
            soot=thick;shine=glows(heat)+fire*(.036f*head)+(sky*(.12f+.88f*l.open*under)+l.flash*(.10f*(.3f+.7f*under)))*(.45f+.55f*head);both();
        };
        // From one look to the next all of it changes evenly. Through empty air it goes in longer strides, and back when it meets something.
        const float stride=max(step,.36f);V was;float had=0,go=step;
        for(float s=a+dots*step;s<b+step&&through>.015f;s+=go){
            V shine;float soot=0;look(min(s,b),shine,soot);const float both=soot+had;
            if(both<1e-4f){go=min(stride,go*1.5f);continue;}
            if(go>step){s-=go;go=step;continue;}
            const float part=1-expf(-.5f*THICK*both*step*size);sum+=(shine*soot+was*had)*(through*part/both);through*=1-part;was=shine;had=soot;
        }
        if(through<1)behind=mix(behind,behind*through+sum,clear);
    }
};
inline V Fires::flames(V p,V d)const{V sum;if(blazes)for(const auto& b:*blazes)b.over(sum,p,d,3000,.9f,.004f);return sum;}
