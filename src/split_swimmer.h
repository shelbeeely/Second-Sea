#pragma once
#include "jack.h"

// Exterior recovery. Compose the near mesh in the same 1920 x 816 lens
// coordinates as the split, before snow and the refracting waterline.
inline void recovery(Plate& p,float t){
    float rise=ss(.65f,5.92f,t),turn=ss(2.25f,5.86f,t);
    float x=1450-107*t-55*turn;
    float depth=88+7*t+137*turn;
    float scale=p.c.lens/depth;
    float y=mix(549+70*ss(0,1.1f,t),p.lap(x)+5.1f*scale,rise);
    Mesh body;
    Builder b(body);
    V up=norm(V{-.88f+.47f*turn,.16f+.82f*ss(.58f,3.9f,t),-.13f-.59f*turn});
    V side=norm(cross(up,{0,0,-1}));
    float roll=.62f*sinf(1.82f*t)-.27f;
    b.Y=up;b.X=side*cosf(roll)+cross(up,side)*sinf(roll);b.Z=cross(b.X,b.Y);
    b.O={(x-960)/scale,(408-y)/scale,-depth};
    Jack::rig().draw(b,Jack::Motion::Recovery,t,Jack::View::Body,Crash::BELOW);
    body.build();
    float r=17*scale;
    p.box(x-r,y-r,x+r,y+r,[&](V& water,float u,float v){
        V d=norm(V{u-960,408-v,-p.c.lens});Hit hit;
        if(!body.cast<false>({0,0,0},d,hit))return;
        const auto& a=body.skin[hit.tri];
        V n=norm(a.n[0]*(1-hit.u-hit.v)+a.n[1]*hit.u+a.n[2]*hit.v);
        float rim=sq(1-fabsf(dot(n,d))),top=max(0.f,n.y);
        V lit=V{.002f,.006f,.009f}+V{.012f,.041f,.04f}*(top*(a.mat==STONE?1.f:.4f));
        lit+=V{.09f,.35f,.32f}*(rim*(.15f+.65f*top+.12f*p.squall));
        lit+=V{.48f,.23f,.07f}*(rim*max(0.f,-n.x)*rise*.45f);
        water=mix(water,lit,.985f-.12f*turn);
    });
}
