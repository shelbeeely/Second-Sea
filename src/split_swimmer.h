#pragma once
#include "crash.h"

// Exterior recovery. Compose the near mesh in the same 1920 x 816 lens
// coordinates as the split, before snow and the refracting waterline.
inline void recovery(Plate& p,float t){
    const float rise=ss(.65f,5.92f,t),turn=ss(2.25f,5.86f,t);
    Mesh body;
    Builder b(body);Crash::surfacing(b,t,p.c.lens,[&](float x){return p.lap(x);});
    b.id=1;Jack::rig().draw(b,Jack::Motion::Recovery,t,Jack::View::Body,Crash::BELOW);
    // What goes down with him is what the other two films have round him. It comes in through the surface.
    const size_t him=body.face.size();{Builder cabin(body);Crash::fuselage(cabin,t);}Crash::sinking().draw(body,t);
    const Crash::Level l(p.c.lens);
    for(size_t i=him;i<body.face.size();i++){auto& f=body.face[i];f.a=l.at+l.turn(f.a);f.e=l.turn(f.e);f.f=l.turn(f.f);for(V& n:body.skin[i].n)n=l.turn(n);}
    body.build();
    p.box(0,p.c.line-40,WIDTH,HEIGHT,[&](V& water,float u,float v){
        if(v<p.lap(u))return;
        V d=norm(V{u-960,408-v,-p.c.lens});Hit hit;
        if(!body.cast<false>({0,0,0},d,hit))return;
        const auto& a=body.skin[hit.tri];const bool his=a.id==1;
        V n=norm(a.n[0]*(1-hit.u-hit.v)+a.n[1]*hit.u+a.n[2]*hit.v);if(!his&&dot(n,d)>0)n=n*-1;
        float rim=sq(1-fabsf(dot(n,d))),top=max(0.f,n.y);
        V lit=V{.002f,.006f,.009f}+V{.012f,.041f,.04f}*(top*(a.mat==STONE?1.f:.4f));
        lit+=V{.09f,.35f,.32f}*(rim*(.15f+.65f*top+.12f*p.squall)*(his?1.f:.35f));
        if(his)lit+=V{.48f,.23f,.07f}*(rim*max(0.f,-n.x)*rise*.45f);
        water=mix(water,lit,his?.985f-.12f*turn:.97f*expf(-max(0.f,hit.t-60)/420));
    });
}
