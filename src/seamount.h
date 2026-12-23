#pragma once
#include "model.h"
// What the city stands on, as far as the bottle shows it: the south face of the
// seamount. The volcano rises from the floor of the glass; near its top it has a shelf,
// with Rapture on it, and from the brink of that it falls away in buttresses and
// columns of black basalt to the trenches. In units of the city, from its ground.
struct Seamount {
    static constexpr float BED=(FLOOR-Kept::GROUND)/Kept::CITY,WEST=-1340,EAST=1300;       // the floor of the glass; past both walls
    // How far south the face stands, at a height given by its share of the way down.
    static float face(float x,float v){
        const float broad=field.n(x*.0042f+3,v*1.1f),rib=fbm3(V{x*.013f,v*1.3f,2},4),fine=field.n(x*.05f,v*9);
        // Ledges, broken and never quite level.
        const float u=v*6.2f+.8f*broad+.012f*x*.12f,step=(floorf(u)+ss(.50f,.97f,fract(u)))/6.2f;
        float z=44+max(0.f,470*mix(v,step,.55f)+(190*broad+150*rib)*ss(0,.14f,v)*ss(1.35f,.75f,v)+12*fine);
        // Two trenches cut in: a wide one in the east, below Fontaine Futuristics and
        // Persephone, and a cleft in the west, that the department store went down into.
        z-=(330*ss(860,1230,x+90*broad)+230*expf(-sq((x+655+70*broad)/105)))*ss(.02f,.40f,v);
        return clamp(z,26+3*fine,(Flask::DEEP-WALL)/Kept::CITY+Kept::MIDDLE.y-40);
    }
    Mesh mesh;
    Seamount(){
        constexpr int NX=440,NY=150;vector<V> at((NX+1)*(NY+1)),lie(at.size());auto of=[](int i,int j){return size_t(j)*(NX+1)+i;};
        for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++){const float v=float(j)/NY,x=mix(WEST,EAST,float(i)/NX);at[of(i,j)]={x,-13+BED*1.01f*powf(v,1.15f),j?face(x,v):8.f};}
        for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++)lie[of(i,j)]=norm(cross(at[of(i,min(j+1,NY))]-at[of(i,max(j-1,0))],at[of(min(i+1,NX),j)]-at[of(max(i-1,0),j)]));
        auto tri=[&](size_t a,size_t b,size_t c){mesh.tri(at[a],at[b],at[c],lie[a],lie[b],lie[c],SEABED,2);};
        for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){const size_t p=of(i,j+1),q=of(i+1,j+1),u=of(i+1,j),v=of(i,j);tri(p,q,u);tri(p,u,v);}
        mesh.build();
    }
};
inline const Mesh& seamount(){static const Seamount s;return s.mesh;}
