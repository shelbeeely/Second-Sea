#pragma once
#include "plate.h"
// What lies under the water, seen through it. A look that meets a wave is bent there, as its slope is, and goes on until it meets
// something: Jack, the steps, ice, the tail. Its light has to come down through the water and up again, so it is darker and
// greener the deeper it is, and air and dust in the water hide it. water() leaves behind what that needs, and is itself the picture where there is nothing.

// Where the look `d` from `eye` goes into the water, if it does. `fine` is as wide as a pixel is one unit off.
inline bool Plate::dip(V eye,V d,float fine,Dip& o)const{
    if(below.clear.empty())return false;
    const int i=below.at(d);float t=0;o.clear=-1;o.body={};
    if(i>=0){
        if(deep[i]>1e8f||below.clear[i]<.01f)return false;
        t=deep[i]/max(.05f,dot(d,below.cam.fwd));o.clear=below.clear[i];o.body=below.body[i];
    }else{                                                             // steeper than the level picture goes: step by step
        if(d.y>-.2f)return false;
        const Ocean::Foot foot(3.f);bool in=false;
        for(float z=1;z<90&&!in;z*=1.25f){const V p=eye+d*z;t=z;in=p.y<SEA+ocean.height({p.x,p.z},foot);}
        if(!in)return false;
    }
    // Home in on it: there may be more than one wave to a pixel.
    const float side=max(.05f,t*fine);const Ocean::Foot foot(max(.8f,1.5f*side));
    auto over=[&](float z){const V p=eye+d*z;return p.y-SEA-ocean.height({p.x,p.z},foot);};
    float in=t,near=t,g=over(t),gin=g,gnear=g;                         // the last place found in it and the last over it
    for(float step=max(.5f,.04f*t);g>0?gin>0:gnear<0;step*=1.5f){
        if(step>.3f*t+2)break;
        if(g>0){near=in;gnear=gin;gin=over(in+=step);}else{in=near;gin=gnear;gnear=over(near=max(0.f,near-step));}
    }
    for(int k=0;k<8&&fabsf(g)>.02f&&gin<=0&&gnear>=0;k++){
        t=mix(near,in,k%3==2?.5f:clamp(gnear/(gnear-gin+1e-6f),.04f,.96f));g=over(t);if(g>0){near=t;gnear=g;}else{in=t;gin=g;}
    }
    o.t=t;o.at=eye+d*t;const P at={o.at.x,o.at.z};
    const auto w=ocean.at(at,max(.35f,1.2f*side));const auto r=Patter::on(at,c.now,c.rain*Patter::gust(at,Chop::WIND,c.now),side);
    V n=norm(V{-w.x-r.x,1,-w.z-r.z});const float k=-dot(d,n);if(k<.05f)n=norm(n-d*(.06f-k));
    if(o.clear<0)o.clear=.98f*(1-powf(1-clamp(-dot(d,n)),5));
    o.way=norm(Scatter::bend(d,n));return true;
}
// What is left of the light of something at `p` for one who looks through the water at `from`.
inline V Plate::sunken(V from,V p)const{
    constexpr float M=10;const float far=apart(p,from)/M,down=max(0.f,SEA+ocean.height({p.x,p.z},3)-p.y)/M;
    const auto left=[&](float taken){return expf(-(taken+.32f)*far-(1.15f*taken+.12f)*down);};
    // The waves gather the light into a net, once it has gone some way.
    const float knot=ss(.1f,.8f,down)*expf(-.25f*down),lace=net({(p.x+.4f*p.y)*.14f,(p.z-.3f*p.y)*.14f});
    return V{left(Scatter::TAKEN.x),left(Scatter::TAKEN.y),left(Scatter::TAKEN.z)}*(.66f*(1+knot*(2.6f*lace-.4f)));
}
// Where a solid comes out of the water there is a thin white line round it, a hand wide and never closed, that runs up and down with the ripples.
inline V Plate::seam(const Dip& w,V p,float pixel)const{
    const float gap=apart(p,w.at);if(gap>4+2*pixel)return {};
    const float a=field.f(w.at.x*.9f+c.now*.8f,w.at.z*.9f-c.now*.6f),b=field.f(w.at.x*3.1f-c.now*1.3f,w.at.z*3.1f),wide=max(1.1f*pixel,1.7f+2.6f*a+1.1f*b);
    return froth*(.7f*ss(wide,.2f*wide,gap)*min(1.f,2.2f/max(.5f,pixel)));
}
// All of that for a part of the picture. `see` follows a look from the surface on: true if it meets something, with its light and place.
template<class See> void Plate::sunk(const View& view,float x0,float y0,float x1,float y1,int spp,See see){
    if(!Scatter::on||below.clear.empty())return;
    box(max(0.f,x0),max(0.f,y0),min(float(WIDTH),x1),min(float(HEIGHT),y1),[&](V& out,float x,float y){
        V sum;const float turn=rnd(hash32(uint32_t(x*8)*73856093u^uint32_t(y*8)*19349663u));
        for(int k=0;k<spp;k++){
            const V d=view.ray(x+(fract(turn+.7548777f*(k+1))-.5f)*px,y+(fract(turn+.5698403f*(k+1))-.5f)*px);
            Dip w;V col,p;if(!dip(view.eye,d,px/view.F,w)||!see(w,col,p))continue;
            sum+=lift(w,col,p)+seam(w,p,w.t*px/view.F);
        }
        out+=sum/spp;out={max(0.f,out.x),max(0.f,out.y),max(0.f,out.z)};
    });
}
