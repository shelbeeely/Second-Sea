#pragma once
#include "bubble.h"
#include "model.h"
#include <functional>
// Things that sink: bodies with a shape, a weight and an outline of points that touch. They fall as such things do in
// water, broad side on, tumbling, and strike what stands round them and one another. All of it is worked out once, in
// fixed steps, and is the same in every process and for every camera. The tunnel is in breach.h, what goes down round
// Jack in debris.h.
struct Bodies {
    static constexpr float FRAME=1/24.f;static constexpr int STEPS=10;
    static constexpr float SEA=1,ADDED=.6f;                            // the density of the sea, and what a body has to move of it
    static constexpr float HARD=45;                                    // the fastest anything is pushed: the hull comes at 28
    enum Kind {GLASS,RIB,RAIL,SLAB,KINDS};
    struct Body {
        Kind kind;V at,half;Quat turn;                                 // half its size, along its own axes
        float density,free,r;                                          // when the shock frees it; how thick it is round its points
        vector<V> points;                                              // what of it touches things
        vector<V> pins;                                                // where it still hangs, its own place and that in the world
        Mesh skin,whole;                                               // as a piece, and as it is seen while it is in its place
        V move{},spin{};float inverse=0;V inertia{};bool loose=false;float rest=0,size=0;
        bool led=false;                                                // it goes its own way, and nothing moves it
        bool flat()const{return kind!=RIB&&kind!=RAIL;}
        V in(V p)const{return turn.conj().rotate(p-at);}
        V out(V p)const{return at+turn.rotate(p);}
    };
    struct Pose {V at;Quat turn;};
    struct Clank {float at;Kind kind;float force;V where;float size=0;};            // for the sound
    vector<Body> bodies;
    vector<Pose> track;vector<float> freed;                            // [picture][body], and when each came loose
    vector<Clank> clanks;float begins=0;V down{0,-1,0};bool sleeps=true;float loud=9;          // loud: how hard a blow has to be to count, in decimetres a second
    struct Touch {float deep=0;V n,move;int what=0;};                  // how far in, which way out, how fast that goes; 1 ground, 2 deck, 3 glass or rib of the ends, 4 the hull
    // What stands there, and what goes its own way: both are the shot's own.
    virtual Touch around(V,float)const{return {};}
    virtual V stream(V,float)const{return {};}
    virtual void lead(float,float){}
    virtual ~Bodies()=default;

    // ---- the pieces ------------------------------------------------------
    static Quat facing(V x,V y){                                       // the turn that brings the axes there
        x=norm(x);const V z=norm(cross(x,y));y=cross(z,x);
        const float m[3][3]={{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}},sum=m[0][0]+m[1][1]+m[2][2];
        if(sum>0){const float s=.5f/sqrtf(sum+1);return Quat{.25f/s,{(m[2][1]-m[1][2])*s,(m[0][2]-m[2][0])*s,(m[1][0]-m[0][1])*s}}.unit();}
        const int i=m[0][0]>m[1][1]&&m[0][0]>m[2][2]?0:m[1][1]>m[2][2]?1:2,j=(i+1)%3,k=(i+2)%3;
        const float s=2*sqrtf(1+m[i][i]-m[j][j]-m[k][k]);float v[3];v[i]=.25f*s;v[j]=(m[j][i]+m[i][j])/s;v[k]=(m[k][i]+m[i][k])/s;
        return Quat{(m[k][j]-m[j][k])/s,{v[0],v[1],v[2]}}.unit();
    }
    // A flat piece with straight edges, `thick` through along its normal.
    static void slab(Mesh& m,const vector<V>& p,V through,Mat mat,uint32_t id){
        Builder b(m);b.mat=mat;b.id=id;const int n=p.size();const V t=through*.5f;
        for(int i=2;i<n;i++){b.tri(p[0]+t,p[i-1]+t,p[i]+t);b.tri(p[0]-t,p[i]-t,p[i-1]-t);}
        for(int i=0;i<n;i++){const V a=p[i],c=p[(i+1)%n];b.quad(a-t,c-t,c+t,a+t);}
    }
    void add(Body b,vector<V> world){
        // Its own axes: along its longest edge, its normal, and across.
        V mid;for(V p:world)mid+=p/float(world.size());
        V lo{1e9f,1e9f,1e9f},hi=lo*-1;for(V p:world){const V q=b.turn.conj().rotate(p-mid);lo={min(lo.x,q.x),min(lo.y,q.y),min(lo.z,q.z)};hi={max(hi.x,q.x),max(hi.y,q.y),max(hi.z,q.z)};}
        b.at=mid+b.turn.rotate((lo+hi)*.5f);
        const V size=(hi-lo)*.5f;b.half={max(size.x,b.half.x),max(size.y,b.half.y),max(size.z,b.half.z)};
        b.size=sqrtf(dot(b.half,b.half));
        for(V p:world)b.points.push_back(b.in(p));
        for(Mesh* m:{&b.skin,&b.whole})for(size_t i=0;i<m->face.size();i++){auto& f=m->face[i];f.a=b.in(f.a);f.e=b.turn.conj().rotate(f.e);f.f=b.turn.conj().rotate(f.f);for(V& n:m->skin[i].n)n=b.turn.conj().rotate(n);}
        const float fill=b.kind==RIB||b.kind==RAIL?.35f:.9f,mass=8*b.half.x*b.half.y*b.half.z*fill*(b.density+ADDED);
        b.inverse=1/mass;const V h=b.half;b.inertia={3/(mass*(h.y*h.y+h.z*h.z)),3/(mass*(h.x*h.x+h.z*h.z)),3/(mass*(h.x*h.x+h.y*h.y))};
        bodies.push_back(std::move(b));
    }

    // ---- what they meet --------------------------------------------------
    static void meets(Touch& best,float deep,V n,V move,int what){if(deep>best.deep)best={deep,n,move,what};}
    // How far a place is inside another piece, with the nearest way out.
    static Touch within(const Body& b,V p,float r){
        Touch t;const V near=p-b.at;if(dot(near,near)>sq(b.size+b.r+r))return t;
        const V q=b.turn.conj().rotate(near);
        if(b.flat()){
            const V d=b.half*.94f+V{r,r,r}-V{fabsf(q.x),fabsf(q.y),fabsf(q.z)};if(min({d.x,d.y,d.z})<=0)return t;
            const V n=d.y<=d.x&&d.y<=d.z?V{0,q.y>0?1.f:-1.f,0}:d.x<d.z?V{q.x>0?1.f:-1.f,0,0}:V{0,0,q.z>0?1.f:-1.f};
            t.deep=min({d.x,d.y,d.z});t.n=b.turn.rotate(n);return t;
        }
        for(size_t i=1;i<b.points.size();i++){
            const V a=b.points[i-1],c=b.points[i]-a,o=q-a;const V off=o-c*clamp(dot(o,c)/dot(c,c));const float far=sqrtf(dot(off,off))+1e-6f;
            if(b.r+r-far>t.deep){t.deep=b.r+r-far;t.n=b.turn.rotate(off/far);}
        }
        return t;
    }

    // ---- the steps -------------------------------------------------------
    static V heavy(const Body& b,V n){const V l=b.turn.conj().rotate(n);return b.turn.rotate({l.x*b.inertia.x,l.y*b.inertia.y,l.z*b.inertia.z});}
    static void push(Body& b,V r,V p){b.at+=p*b.inverse;const V w=heavy(b,cross(r,p));b.turn=(b.turn+Quat{0,w}*b.turn*.5f).unit();}
    static float ease(const Body& b,V r,V n){const V c=cross(r,n);return b.loose?b.inverse+dot(c,heavy(b,c)):0;}
    void fall(Body& b,float t,float dt)const{
        // Weight less what it displaces, and the water against each of its sides.
        V v=b.move+down*(Bubble::G*(b.density-SEA)/(b.density+ADDED)*dt);
        const V flow=stream(b.at,t);V u=b.turn.conj().rotate(v-flow);const V h=b.half;
        const float fill=b.flat()?.9f:.35f,k=.5f*SEA/((b.density+ADDED)*2*fill);
        const float cd=b.flat()?1.2f:.9f;
        const V was=u,drag{k*cd/h.x,k*cd/h.y,k*cd/h.z};
        const float skin=k*.012f/max(.1f,min({h.x,h.y,h.z}));
        u={u.x/(1+(drag.x*fabsf(u.x)+skin*fabsf(was.x))*dt),u.y/(1+drag.y*fabsf(u.y)*dt),u.z/(1+(drag.z*fabsf(u.z)+skin*fabsf(was.z))*dt)};
        b.move=b.turn.rotate(u)+flow;
        V w=b.turn.conj().rotate(b.spin);
        // A plate that slides through the water is pressed ahead of its middle. That is what makes it flutter and turn over.
        if(b.flat()){
            const float fast=sqrtf(dot(was,was))+1e-4f,press=(u.y-was.y)/dt;const V ahead{was.x/fast*h.x*.40f,0,was.z/fast*h.z*.40f};
            const V turn=cross(ahead,V{0,press,0})/b.inverse;w+=V{turn.x*b.inertia.x,0,turn.z*b.inertia.z}*dt;
        }
        const float wide=max(h.x,h.z);
        w={w.x/(1+(.5f+.35f*drag.y*wide*fabsf(w.x))*dt),w.y/(1+(.4f+.03f*fabsf(w.y))*dt),w.z/(1+(.5f+.35f*drag.y*wide*fabsf(w.z))*dt)};
        const float most=9;const float s=sqrtf(dot(w,w));if(s>most)w=w*(most/s);
        b.spin=b.turn.rotate(w);
    }
    void run(float from,float to){
        begins=from;const int n=bodies.size(),pictures=int((to-from)/FRAME+.5f)+1;const float dt=FRAME/STEPS;
        track.resize(size_t(pictures)*n);freed.assign(n,1e9f);
        vector<Pose> was(n);vector<std::pair<int,int>> pairs;
        vector<float> lately(n,-9);
        struct Knock {int a,b;V r,q,n,move;float speed;};vector<Knock> hits;
        const vector<Body> placed=bodies;
        for(int k=0;k<pictures;k++){
            for(int i=0;i<n;i++)track[size_t(k)*n+i]={bodies[i].at,bodies[i].turn};
            // Which of them can meet before the next picture.
            pairs.clear();
            for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){const V d=bodies[i].at-bodies[j].at;const float far=bodies[i].size+bodies[j].size+5;if(dot(d,d)<far*far)pairs.push_back({i,j});}
            for(int s=0;s<STEPS;s++){
                const float t=begins+(k+float(s)/STEPS)*FRAME;
                for(int i=0;i<n;i++)if(bodies[i].led)was[i]={bodies[i].at,bodies[i].turn};
                lead(t,dt);
                for(int i=0;i<n;i++){
                    Body& b=bodies[i];if(b.led)continue;
                    if(!b.loose){
                        bool go=t>=b.free;V kick;
                        for(V p:b.points){if(go)break;const Touch c=around(b.out(p),b.r);if(c.what==4&&c.deep>.25f){go=true;kick=c.move*.5f;}}
                        if(!go)continue;
                        b.loose=true;freed[i]=t;b.move+=kick;
                        const uint32_t id=hash32(i*7+61);if(dot(b.spin,b.spin)==0)b.spin=V{rnd(id)-.5f,rnd(id+1)-.5f,rnd(id+2)-.5f}*(b.kind==GLASS?3.f:.6f);
                        clanks.push_back({t,b.kind,b.kind==GLASS?.6f:1.f,b.at});
                    }
                    was[i]={b.at,b.turn};
                    if(b.rest>.6f)continue;
                    fall(b,t,dt);b.at+=b.move*dt;b.turn=(b.turn+Quat{0,b.spin}*b.turn*(.5f*dt)).unit();
                }
                // Two sweeps over all that touches.
                hits.clear();
                auto solve=[&](Body& a,Body* o,V r,V q,V n,float deep,V slip){
                    const float ea=ease(a,r,n),eo=o?ease(*o,q,n):0;if(ea+eo<=0)return;
                    const float c=min(deep,HARD*dt);const V p=n*(c/(ea+eo));if(a.loose)push(a,r,p);if(o&&o->loose)push(*o,q,p*-1);
                    // What rubs holds, up to a part of what presses.
                    V side=slip-n*dot(slip,n);const float far=sqrtf(dot(side,side));if(far<1e-6f)return;
                    const V e=side/far;const float fa=ease(a,r,e),fo=o?ease(*o,q,e):0;if(fa+fo<=0)return;
                    const V f=e*(-min(far,.45f*c)/(fa+fo));if(a.loose)push(a,r,f);if(o&&o->loose)push(*o,q,f*-1);
                };
                for(int sweep=0;sweep<3;sweep++){
                    for(int i=0;i<n;i++){
                        Body& b=bodies[i];if(!b.loose||b.rest>.6f)continue;
                        if(!b.pins.empty())for(V p:b.pins){const V r=b.turn.rotate(p),off=placed[i].out(p)-(b.at+r);const float far=sqrtf(dot(off,off));if(far>1e-4f){const V m=off/far;push(b,r,m*(far/ease(b,r,m)));}}
                        for(V p:b.points){
                            const V r=b.turn.rotate(p),x=b.at+r;const Touch c=around(x,b.r);if(c.deep<=(c.what==2&&!b.pins.empty()?.5f:0))continue;    // a hinge has some play
                            const V before=was[i].at+was[i].turn.rotate(p);
                            if(!sweep){const V v=b.move+cross(b.spin,r)-c.move;hits.push_back({i,-1,r,{},c.n,c.move,-dot(v,c.n)});}
                            solve(b,nullptr,r,{},c.n,c.deep,x-before-c.move*dt);
                        }
                    }
                    if(sweep==2)break;                                 // what cannot give way has the last word
                    for(auto [i,j]:pairs){
                        Body &a=bodies[i],&b=bodies[j];if((!a.loose&&!b.loose)||(a.rest>.6f&&b.rest>.6f))continue;
                        // What has only just come out of its place has its neighbours round it.
                        if(t-min(freed[i],t)<.12f&&t-min(freed[j],t)<.12f)continue;
                        const V d=a.at-b.at;if(dot(d,d)>sq(a.size+b.size+2))continue;
                        for(int turn=0;turn<2;turn++){
                            Body &p=turn?b:a,&q=turn?a:b;const int pi=turn?j:i,qi=turn?i:j;
                            for(V at:p.points){
                                const V r=p.turn.rotate(at),x=p.at+r;const Touch c=within(q,x,p.r);if(c.deep<=0)continue;
                                const V s=x-q.at,own=q.in(x);
                                const V slip=x-(p.loose?was[pi].at+was[pi].turn.rotate(at):x)-(q.loose||q.led?x-(was[qi].at+was[qi].turn.rotate(own)):V{});
                                if(!sweep)hits.push_back({pi,qi,r,s,c.n,{},-dot(p.move+cross(p.spin,r)-q.move-cross(q.spin,s),c.n)});
                                if(c.deep>.08f)for(Body* d:{&p,&q})if(d->rest>.6f)d->rest=0;
                                solve(p,&q,r,s,c.n,min(c.deep,.6f),slip);
                            }
                        }
                    }
                }
                for(int i=0;i<n;i++){
                    Body& b=bodies[i];if(!b.loose||b.rest>.6f)continue;
                    const float swam=sqrtf(dot(b.move,b.move));b.move=(b.at-was[i].at)/dt;Quat q=b.turn*was[i].turn.conj();if(q.w<0)q=q*-1;b.spin=q.v*(2/dt);
                    // However many things press on it, it leaves them no faster than the hull came.
                    const float far=sqrtf(dot(b.move,b.move)),most=max(swam,HARD);if(far>most){b.move=b.move*(most/far);b.at=was[i].at+b.move*dt;}
                    const float fast=dot(b.move,b.move)+sq(b.size)*dot(b.spin,b.spin);b.rest=sleeps&&fast<1.2f?b.rest+dt:0;
                }
                // Being pushed out of something is not a throw: of a blow only a little comes back.
                for(const Knock& c:hits){
                    Body& p=bodies[c.a];Body* q=c.b<0?nullptr:&bodies[c.b];
                    V v=p.move+cross(p.spin,c.r)-c.move;if(q)v=v-q->move-cross(q->spin,c.q);
                    const float much=dot(v,c.n)-.15f*max(0.f,c.speed),all=ease(p,c.r,c.n)+(q?ease(*q,c.q,c.n):0);if(much<=0||all<=0)continue;
                    const V hit=c.n*(-much/all);
                    if(p.loose){p.move+=hit*p.inverse;p.spin+=heavy(p,cross(c.r,hit));}
                    if(q&&q->loose){q->move+=hit*-q->inverse;q->spin+=heavy(*q,cross(c.q,hit*-1));}
                }
                for(const Knock& c:hits){                               // what is heard of it
                    const float hard=c.speed*(bodies[c.a].kind==GLASS?.35f:1.f);if(hard<loud)continue;
                    if(t-lately[c.a]<.25f)continue;
                    lately[c.a]=t;clanks.push_back({t,bodies[c.a].kind,hard/20,bodies[c.a].at,max(bodies[c.a].size,c.b<0||bodies[c.b].led?0:bodies[c.b].size)});
                }
                // The hull moves on: what lies asleep in its way wakes.
                if(s==0)for(Body& b:bodies)if(b.rest>.6f)for(V p:b.points){const Touch c=around(b.out(p),b.r);if(c.what==4&&dot(c.move,c.move)>1){b.rest=0;break;}}
            }
        }
    }
    // By then they are far apart and fall evenly. After the last picture each goes on as it went before it, turning and at its
    // own pace, to the ground under it, and lies there. `low`: how high the ground is.
    std::function<float(V)> low;
    Pose beyond(int i,float over)const{
        const int n=bodies.size(),last=int(track.size()/n)-1,back=min(last,int(4/FRAME));const Pose &z=track[size_t(last)*n+i],&y=track[size_t(last-back)*n+i],&x=track[size_t(last-1)*n+i];
        const V pace=(z.at-y.at)/(back*FRAME);const auto lies=[&](V p){return min(z.at.y,low(p)+.25f*bodies[i].size);};
        float s=over;if(pace.y<-1e-3f)for(int k=0;k<4;k++)s=clamp((lies(z.at+pace*s)-z.at.y)/pace.y,0,over);else s=0;
        V at=z.at+pace*s;at.y=max(at.y,lies(at));
        Quat d=z.turn*x.turn.conj();if(d.w<0)d=d*-1;const float a=2*acosf(clamp(d.w,-1,1)),far=sqrtf(dot(d.v,d.v));if(far<1e-6f)return {at,z.turn};
        const float turned=.5f*a/FRAME*s;return {at,(Quat{cosf(turned),d.v*(sinf(turned)/far)}*z.turn).unit()};
    }
    // The pieces as they are then.
    void draw(Mesh& m,float after)const{
        const float over=low?after-begins-(track.size()/bodies.size()-1)*FRAME:0;
        const int n=bodies.size(),last=int(track.size()/n)-1;const float f=clamp((after-begins)/FRAME,0.f,float(last));const int k=min(last-1,int(f));const float u=f-k;
        for(int i=0;i<n;i++){
            if(bodies[i].led)continue;
            const Pose &a=track[size_t(k)*n+i],&b=track[size_t(k+1)*n+i];V at=mix(a.at,b.at,u);
            Quat q=b.turn;if(q.inner(a.turn)<0)q=q*-1;q=(a.turn*(1-u)+q*u).unit();
            if(over>0){const Pose p=beyond(i,over);at=p.at;q=p.turn;}
            const Mesh& s=after<freed[i]?bodies[i].whole:bodies[i].skin;
            for(size_t j=0;j<s.face.size();j++){
                auto f=s.face[j];f.a=at+q.rotate(f.a);f.e=q.rotate(f.e);f.f=q.rotate(f.f);m.face.push_back(f);
                auto t=s.skin[j];for(V& v:t.n)v=q.rotate(v);m.skin.push_back(t);
            }
        }
    }
};
