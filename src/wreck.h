#pragma once
#include "slick.h"
#include "flight.h"
#include "lighthouse.h"
// What is left of DF-0301, as seen from the lighthouse: the same burning slick as in the opening shot and the same tail,
// at their true size, on the water behind the tower. It is one night and one place. The tail goes down slowly and
// is under at `Flight::SINKS` of the ride, where flight.h takes over and lets it fall past the city.
namespace Wreck {
// Two fields of fire: their middle to the right of the tower and behind it, half their width, and where in the round they are.
struct Field {float right,behind,wide,phase;};
static constexpr Field FIELDS[]={{-560,1500,300,.37f},{700,600,385,0}};
static constexpr float YAW=-.20f;                              // they face the lens of the second sea
inline V at(float right,float behind){const float c=cosf(YAW),s=sinf(YAW);return V{c,0,-s}*right+V{-s,0,-c}*behind+V{0,SEA,0};}
// The simulation is 4.5 seconds long. Two rounds of it, half a round apart, turn into one another.
inline P gas(float u,float v,float now,float phase){
    const float a=fract(now/4+phase),b=fract(a+.5f);
    return mix(Crash::slick().sample(u,v,.4f+4*b),Crash::slick().sample(u,v,.4f+4*a),1-abs(2*a-1));
}
inline Mesh tail(){Mesh m;Builder b(m);Flight::tail(b,Flight::FALLING);m.build();return m;}
}
void Plate::wreck(){
    if(c.shot!=6)return;
    const float burning=mix(1.f,.55f,ss(-70,60,c.ride));           // the fuel burns away
    for(const auto& f:Wreck::FIELDS){
        V mid=Wreck::at(f.right,f.behind);mid.y+=ocean.height({mid.x,mid.z},120);const V o=mid-cam.eye;const float far=dot(o,cam.fwd);if(far<100)continue;
        const float k=cam.F/far,x0=960+k*dot(o,cam.right),y0=c.horizon-k*o.y,air=expf(-far/mix(15000.f,8200.f,c.gale));
        const float w=f.wide*k;
        box(x0-w*1.1f,y0-w*.55f,x0+w*1.1f,y0+w*.62f,[&](V& out,float x,float y){
            const float u=(x-x0)/w,v=(y0-y)/w,edge=ss(1.05f,.80f,abs(u))*ss(.54f,.22f,v);
            if((y<=y0&&edge<=0)||(y<=y0&&drowned(far,x,y)))return;
            if(y>y0){
                // Under them their light on the swell, broken up by it, and longer the nearer it comes.
                if(y>c.line)return;
                const float down=(y-y0)/w,wave=.75f*field.f(x*.9f+c.now*30,y*7-c.now*60)+.45f*field.f(x*2.7f,y*17+c.now*90),q=u+.05f*wave;
                const P g=Wreck::gas(q,.30f*down+.012f,c.now,f.phase);
                out+=(V{1.9f,.42f,.05f}*(.55f*ss(.10f,.70f,g.x)))*(ss(-.12f,.62f,wave)*ss(.60f,.03f,down)*ss(1.05f,.8f,abs(u))*burning*air);
                return;
            }
            const float fine=field.f(u*590-c.now*42,v*510-c.now*178),eddy=field.f(u*285+37+f.right,v*300-c.now*122),warp=.049f*ss(0,.065f,v);
            const P g=Wreck::gas(u+warp*eddy,max(0.f,v+warp*fine),c.now,f.phase);
            const float heat=g.x*max(0.f,1+.51f*fine+.34f*eddy)*burning,smoke=(1-expf(-3.2f*g.y*max(0.f,1+.95f*eddy+.55f*fine)))*edge*air;
            const V flame=V{2.05f,.27f,.014f}*ss(.18f,.44f,heat)+V{4,2.6f,.42f}*ss(.44f,.92f,heat);
            const V soot=V{.012f,.014f,.018f}+V{.43f,.084f,.019f}*(heat*(.85f+.45f*fine));
            out=mix(out,soot,smoke*.85f)+flame*(edge*air);
        });
        // What they throw on the smoke and the low cloud over them.
        glow({x0,y0-.10f*w},1.1f*w,.42f*w,V{1,.30f,.06f}*(.075f*burning*air*(1+.12f*field.n(c.now*3,f.phase*9))));
        if(f.behind<1000){
            // In a gap between the fires, a little nearer to us.
            static const Mesh mesh=Wreck::tail();
            const float under=mix(34.f,138.f,ss(-88,Flight::SINKS+2,c.ride)*.5f+.5f*clamp((c.ride+88)/(Flight::SINKS+90)));
            if(c.ride<Flight::SINKS+2){
                const V right=Wreck::at(1,0)-Wreck::at(0,0),deep=Wreck::at(0,1)-Wreck::at(0,0),up={0,1,0};
                const float a=1.95f+.022f*sinf(1.1f*c.now),turn=.38f+.05f*sinf(.7f*c.now);
                const V along=right*cosf(a)+up*sinf(a),fin=right*sinf(a)-up*cosf(a);
                Instance i;i.mesh=&mesh;i.x=along;i.y=norm(fin*cosf(turn)-deep*sinf(turn));i.z=cross(i.x,i.y);
                i.at=Wreck::at(f.right-128,f.behind-80)-along*under;i.at.y+=ocean.height({i.at.x,i.at.z},60);
                Scene one;one.all.push_back(i);Rig g=rig;g.haze=haze;
                g.dir=norm(right*-.5f+up*.3f+deep*.6f);g.key=V{1.5f,.46f,.10f}*burning;g.ground=V{.20f,.065f,.012f};
                const P p=cam.project(Wreck::at(f.right-128,f.behind-80));
                trace(one,cam,g,p.x-150*k,p.y-150*k,p.x+150*k,p.y+20*k,4,[&](V q,float x,float y){return !drowned(dot(q-cam.eye,cam.fwd),x,y)&&q.y>SEA+ocean.height({q.x,q.z},4)-1;});
                // The lamps still burn: red on the hull, white on the cone.
                auto lamp=[&](V q,V light){const V w=i.at+i.x*q.x+i.y*q.y+i.z*q.z;if(w.y>SEA+2){const P e=cam.project(w);glow(e,2.2f,2.2f,light*1.6f);glow(e,9,9,light*.12f);}};
                lamp({60,20,0},V{3,.05f,.02f}*(.2f+.8f*sq(cosf(1.75f*c.now))));lamp({126,17,0},{1.2f,1.1f,.9f});
            }
        }
    }
}
// Their light in the waves, before the sea is drawn.
void Plate::kindled(){
    if(c.shot!=6)return;
    for(const auto& f:Wreck::FIELDS){
        V at=Wreck::at(f.right,f.behind);at.y+=30+ocean.height({at.x,at.z},120);
        embers.push_back({at,V{1.f,.42f,.10f}*(1.6f*mix(1.f,.55f,ss(-70,60,c.ride)))});
    }
}
