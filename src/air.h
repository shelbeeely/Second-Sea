#pragma once
#include "lighthouse.h"
// What the rain and the wet air of the storm do with light on its way. Every drop throws a little of it aside, most of it
// nearly straight on. So the air round a fire glows, more the nearer to it one looks, and most of all before it; a beam has a
// body; and the rain between us and a flame burns with it. All of that is worked out from where the lights are in the world.
constexpr float BEAM=3200;                                              // how the lens is set for it
struct Wet {
    static constexpr float HAZE=1/7500.f;                              // how much of it a decimetre of this air throws aside
    static float phase(float c){return .72f*Cloud::lobe(c,.78f)+.28f*Cloud::lobe(c,.1f);}
    // The sum of that from straight ahead to an angle. Along a line of sight the light of a lamp falls off with the square
    // of its distance, and in this measure that leaves the sum alone, divided by how near the line passes it.
    static float upto(float a){
        constexpr int N=512;static const auto table=[]{std::array<float,N+2> t{};for(int i=0;i<=N;i++)t[i+1]=t[i]+phase(cosf((i+.5f)*PI/N))*PI/N;return t;}();
        const float x=clamp(a/PI*N,0,N-.01f);const int i=int(x);return mix(table[i],table[i+1],x-i);
    }
};
// How far one sees that way, along the look, once sea and stone are drawn.
float Plate::reach(float x,float y,V d)const{
    const size_t n=spot(x,y);float z=1e9f;if(!deep.empty())z=deep[n];if(stands.size()==img.size())z=min(z,stands[n]);return z>=1e8f?1e9f:z/max(.05f,dot(d,cam.fwd));
}
// The light of the fires in the air. `front`: this side of them, once all that stands there is drawn; else what is behind them.
void Plate::aglow(bool front){
    if(embers.empty()||c.size<=0)return;
    box(0,0,WIDTH,c.shot==6&&c.line<HEIGHT?c.line+4:HEIGHT,[&](V& out,float x,float y){
        const V d=cam.ray(x,y);const float far=front?reach(x,y,d):1e9f;V sum;
        for(const auto& e:embers){
            const V q=e.at-cam.eye;const float r2=dot(q,q),b=dot(q,d),by=sqrtf(max(0.f,r2-b*b)+2500);
            const float from=atan2f(by,b),to=far>1e8f?PI:atan2f(by,b-far),lo=front?from:max(from,PI/2),hi=front?min(to,PI/2):to;
            if(hi>lo)sum+=e.light*((Wet::upto(hi)-Wet::upto(lo))/by*expf(-Wet::HAZE*sqrtf(r2)));
        }
        out+=sum*(1500*PI*Wet::HAZE);
    });
}
// The light of the fires that a drop at `p` throws to an eye that looks along `d`.
V Plate::sparkles(V p,V d)const{V sum;for(const auto& e:fires.all){const V q=e.at-p;const float r2=dot(q,q);sum+=e.light*(1900*4*PI/(r2+Fires::WALL)*Wet::phase(dot(q,d)/sqrtf(r2)));}return sum;}
// Two beams, one to each side of the lens, that open into broad fans. They stand in the world and are followed along each
// look: how much of the look lies in the beam, how near the lamp, and what the rain makes of it.
void Plate::shaft(bool front){
    if(c.size<=0)return;
    // Its notes are for the lens: they light the glass, and the beam beside it stays as it is.
    const float power=(c.power-(c.opens?1.6f*c.flash:0))*mix(1.f,.5f,c.gale*ss(5.f,1.8f,c.size))*(1.9f+1.1f*c.day);            // by day it takes more to be seen
    constexpr float OPEN=.19f,LENS=150,SOFT=1.35f*OPEN;const float way=c.turn+c.yaw,least=cosf(SOFT);constexpr int N=7;
    const V one=norm(V{sinf(way),-c.beam,cosf(way)}),two=norm(V{-sinf(way),-c.beam,-cosf(way)});
    box(0,0,WIDTH,c.shot==6&&c.line<HEIGHT?c.line+4:HEIGHT,[&](V& out,float x,float y){
        const V d=cam.ray(x,y);const float b=-dot(cam.eye,d);const V by=cam.eye+d*b;const float near=max(6.f,sqrtf(dot(by,by)));const V n=by/near;
        const float start=-atanf(b/near),end=front?min(0.f,atanf((reach(x,y,d)-b)/near)):PI/2;float light=0;
        for(const V& a:{one,two}){
            const float u=dot(n,a),v=dot(d,a),R=sqrtf(u*u+v*v);if(R<=least)continue;
            const float mid=atan2f(v,u),half=acosf(least/R);
            const float lo=max(mid-half,front?start:max(0.f,start)),hi=min(mid+half,end);if(hi<=lo)continue;
            const float turn=rnd(hash32(uint32_t(x*8)*73856093u^uint32_t(y*8)*19349663u));
            for(int k=0;k<N;k++){
                const float f=mix(lo,hi,(k+turn)/N),q=acosf(min(1.f,R*cosf(f-mid)))/OPEN,r=near/max(.02f,cosf(f));const V p=(n*cosf(f)+d*sinf(f))*r;
                const float rain=1+.45f*field.f(p.x*.035f+c.now*1.1f,p.y*.05f+c.now*2)+.30f*field.f(p.z*.09f-c.now*2.3f,p.y*.13f+c.now*4);
                light+=(.55f*ss(1.30f,.62f,q)+.75f*expf(-5*q*q))*max(.1f,rain)*sq(r/(r+LENS))*expf(-r*Wet::HAZE)*(.5f*Cloud::lobe(-sinf(f),.35f)+.5f*Cloud::lobe(0,0))*(hi-lo)/(N*near);
            }
        }
        out+=V{1,.70f,.36f}*(BEAM*power*light);
    });
}
