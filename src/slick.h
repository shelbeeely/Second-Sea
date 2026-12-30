#pragma once
#include "fuel.h"
// Where the fuel lies in the world, the same for every camera. Its place is in the lighthouse's own frame, in decimetres,
// and its time is that of the shot in which Jack comes up: 0 is 0:06 of the film. He comes up 73 metres south of the tower
// with the slick between him and it. The current, which runs north-east there, takes all that floats past the tower on its
// east side, 120 metres until the tail goes under, at 26 seconds of the ride.
struct Slick {
    static constexpr float BEGINS=4.5f,SINKS=112;                      // the current is told from the cut to the lighthouse on
    static constexpr P CAME{225.2f,736.2f};static constexpr float YAW=.62f;      // his lens, and which way it looks
    struct Place {P at;float yaw,later;bool turned;float size;};       // seen from where, and what makes one unlike another
    static constexpr Place PLACES[]={{CAME,YAW,0,false,1},{{-802,-414},YAW,2.6f,true,.58f},{{936,-266},YAW+.25f,1.3f,true,.8f},{{360.2f,2616.3f},.2f,6,false,.62f}};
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
// One slick at one moment, on the sea as it runs there.
struct Blaze {
    static constexpr float M=10;                                       // units in a metre
    static constexpr int GX=56,GZ=38;static constexpr float G=1.2f,HALF=.5f*Fuel::WIDE,DEEP=Fuel::DEEP,HIGH=Fuel::NEAR.tall();
    struct Ember {V at,light;};
    const Fuel& fuel;float t;P at;V right,ahead;bool turned;float level,size,m;      // m: units in a metre of the simulation, which a smaller pool has fewer of
    vector<float> sea=vector<float>(GX*GZ),tops=vector<float>(GX*GZ);vector<Ember> embers;
    // `height` is how high the water stands somewhere, `level` where it stands when it is still.
    template<class Height> Blaze(const Fuel& fuel_,const Slick::Place& q,float now,float level_,Height height):fuel(fuel_),t(now+q.later),at(q.at+Slick::drift(now)),right(Slick::right(q.yaw)),ahead(Slick::ahead(q.yaw)),turned(q.turned),level(level_),size(q.size),m(M*q.size){
        for(int k=0;k<GZ;k++)for(int i=0;i<GX;i++){const V w=world({(i+.5f)*G-HALF,0,(k+.5f)*G});sea[k*GX+i]=height(P{w.x,w.z})/m;}
        // How high there is anything over each place, so that a ray can pass over the rest.
        vector<float> top(GX*GZ);
        for(bool far:{false,true}){
            const Air& g=far?Fuel::FAR:Fuel::NEAR;if(far?t<Fuel::NEAR.to-1.7f:t>Fuel::NEAR.to)continue;
            const int f=std::clamp(int((t-g.from)*g.kept),0,g.pictures()-2);
            for(int s=0;s<2;s++){const uint8_t* a=fuel.fire(far)+size_t(f+s)*g.n()*2;for(int k=0;k<g.z;k++)for(int i=0;i<g.x;i++){float& h=top[min(GZ-1,int((k+.5f)*g.size/G))*GX+min(GX-1,int((i+.5f)*g.size/G))];
                int j=g.y-1;while(j>=0){const uint8_t* e=a+((j*g.z+k)*g.x+i)*2;if(e[0]>14||e[1]>5)break;j--;}h=max(h,(j+1.5f)*g.size*(j>=0));}}
        }
        for(int k=0;k<GZ;k++)for(int i=0;i<GX;i++){float h=0;for(int e=-1;e<=1;e++)for(int f=-1;f<=1;f++)h=max(h,top[std::clamp(k+e,0,GZ-1)*GX+std::clamp(i+f,0,GX-1)]);tops[k*GX+i]=h;}
        // Its light, from the places where most of it burns.
        constexpr int BX=5,BZ=2;struct Lot {float area=0;V sum;};Lot lots[BX*BZ];
        for(float z=.4f;z<DEEP;z+=.8f)for(float x=.4f-HALF;x<HALF;x+=.8f){const float lit=fuel.at(x,z,t).lit*.64f;if(lit>.05f){Lot& l=lots[int(z/DEEP*BZ)*BX+min(BX-1,int((x+HALF)/Fuel::WIDE*BX))];l.area+=lit;l.sum+=V{x,0,z}*lit;}}
        std::sort(lots,lots+BX*BZ,[](const Lot& a,const Lot& b){return a.area>b.area;});
        for(int i=0;i<5;i++)if(lots[i].area>4){V p=lots[i].sum/lots[i].area;p.y=wave(p.x,p.z)+2.4f;V w=world(p);w.y=level+m*p.y;
            embers.push_back({w,V{1.f,.42f,.10f}*(9*min(2.2f,lots[i].area*size*size/32)*(1+.2f*field.n(6*t,9.f*i)))});}
    }
    static V middle(const Slick::Place& q,float now){const P d=Slick::drift(now);const V f=Slick::ahead(q.yaw)*(.5f*DEEP*M*q.size);return{q.at.x+d.x+f.x,SEA,q.at.y+d.y+f.z};}
    V world(V p)const{const float z=turned?DEEP-p.z:p.z;const V w=right*(p.x*m)+ahead*(z*m);return{at.x+w.x,level+p.y*m,at.y+w.z};}
    V local(V w)const{const V e{w.x-at.x,0,w.z-at.y};const float z=dot(e,ahead)/m;return{dot(e,right)/m,(w.y-level)/m,turned?DEEP-z:z};}
    V along(V d)const{const float z=dot(d,ahead);return{dot(d,right),d.y,turned?-z:z};}
    float wave(float x,float z)const{const float i=clamp((x+HALF)/G-.5f,0.f,GX-1.01f),k=clamp(z/G-.5f,0.f,GZ-1.01f);const int n=int(k)*GX+int(i);const float p=i-int(i),q=k-int(k);return mix(mix(sea[n],sea[n+1],p),mix(sea[n+GX],sea[n+GX+1],p),q);}
    bool holds(float x,float z)const{return x>-HALF&&x<HALF&&z>0&&z<DEEP;}
    Fuel::Film film(P w)const{const V p=local({w.x,level,w.y});return holds(p.x,p.z)?fuel.at(p.x,p.z,t):Fuel::Film{};}
    // What burns and smokes on the way from the eye, over what stands behind it. `ray` is a unit long, `far` in decimetres,
    // `wide` how much of the picture a pixel takes in, by its distance.
    void over(V& behind,V eye,V ray,float far,float step,float wide,float clear=1)const{
        const V o=local(eye),d=along(ray);float a=0,b=far/m;
        for(int k=0;k<3;k++){const float p=(&o.x)[k],v=(&d.x)[k],lo=k==0?-HALF:k==1?-6.f:0.f,hi=k==0?HALF:k==1?HIGH+6:DEEP;if(fabsf(v)<1e-6f){if(p<lo||p>hi)return;continue;}const float r=(lo-p)/v,s=(hi-p)/v;a=max(a,min(r,s));b=min(b,max(r,s));}
        if(a>=b)return;
        const float coarse=.55f*ss(Fuel::NEAR.to-1.6f,Fuel::NEAR.to-.2f,t);                            // what the large cells leave out
        float through=1;V sum;const float close=ss(.32f,.09f,max(a,.5f*(a+b)-20)*wide);
        for(float s=a+.5f*step;s<b&&through>.02f;s+=step){
            const V p=o+d*s;const float top=tops[min(GZ-1,max(0,int(p.z/G)))*GX+min(GX-1,max(0,int((p.x+HALF)/G)))];if(top<=0||p.y>top+6||p.y<-6)continue;
            const float y=p.y-wave(p.x,p.z);if(y>top||y<-.5f)continue;
            // What is finer than a cell goes up with the flame and leans with the wind.
            const float u=1.9f*(p.x+.35f*y),v=1.5f*y-7.2f*t,w=1.9f*p.z;float e=0,f=0,c=0;if(close>0){e=close*field.n(u+w*.31f,v);f=close*field.n(w-u*.27f+40,1.13f*v+9);c=close*field.n(2.3f*u+w,2.1f*v+77);}if(coarse>0){const float big=field.n(.75f*(p.x+.4f*y)+.5f*w,.62f*y-3.4f*t);e+=coarse*big;c+=.6f*coarse*field.n(1.3f*p.x-w,1.1f*y-5*t+31);}const float bend=.6f*ss(0,1.6f,y);
            const P g=fuel.gas(p.x+bend*(e+.4f*c),max(0.f,y+.5f*bend*f),p.z+bend*f,t);
            const float heat=g.x*max(0.f,1+.55f*e+.45f*c),soot=g.y*max(0.f,1+.6f*f+.4f*c);if(heat<.12f&&soot<.02f)continue;
            const float burn=ss(.17f,.42f,heat),core=ss(.44f,.92f,heat),part=1-expf(-(.50f*soot+.62f*burn)*step*size);
            sum+=(V{.0085f,.0075f,.0090f}+V{.43f,.084f,.019f}*(heat*(.55f+.3f*e))+V{1.85f,.25f,.013f}*burn+V{3.3f,2.0f,.30f}*core)*(through*part);through*=1-part;
        }
        if(through<1)behind=mix(behind,behind*through+sum,clear);
    }
};
