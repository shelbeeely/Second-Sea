#pragma once
#include "plate.h"

// The supplied FBX separates the tower, base and statue. This pass keeps
// those visual layers distinct in the existing deterministic plate renderer:
// a stepped masonry shaft, a bronze crown/guardian silhouette and repeated
// recessed window bays. Coordinates are local to Cut::lamp.
void Plate::architecture(){
    if(c.size<=0||c.shot==2)return;
    const float k=c.size;
    auto L=[&](float x,float y){return c.lamp+P{x*k,y*k};};
    auto face=[&](float x0,float y0,float x1,float y1,V col,float alpha=1.f){
        poly({L(x0,y0),L(x1,y0),L(x1,y1),L(x0,y1)},col,alpha);
    };
    const V basalt=rgb(0x101d28),shadow=rgb(0x07111a);
    const V limestone=rgb(0x71828a),litStone=rgb(0x9aabb0);
    const V bronze=rgb(0x76563b),gold=rgb(0xb08a5a),patina=rgb(0x426b68);
    const V glass=rgb(0x172c39),windowLight=rgb(0xe8a66b);

    // A broad, battered plinth anchors the tower to the island. The tier
    // widths and setbacks are intentionally explicit so they can be compared
    // against the separately named FBX Lighthouse and Lighthouse Base meshes.
    poly({L(-51,258),L(-46,247),L(-42,247),L(-39,237),L(39,237),
          L(42,247),L(46,247),L(51,258),L(49,270),L(-49,270)},shadow);
    poly({L(-48,257),L(-42,246),L(-38,246),L(-35,238),L(35,238),
          L(38,246),L(42,246),L(48,257),L(47,265),L(-47,265)},limestone);
    line(L(-48,258),L(48,258),2.1f*k,gold,.66f);
    line(L(-47,265),L(47,265),1.15f*k,shadow);

    // Five receding storeys. Each storey has a front plane and two darker
    // returns, giving the small silhouette real stepped Art Deco massing.
    struct Tier{float top,bottom,half;};
    const Tier tiers[]={{55,96,27},{96,139,31},{139,182,35},{182,225,40},{225,258,45}};
    for(int i=0;i<5;i++){
        const auto t=tiers[i];
        float w=t.half, y0=t.top, y1=t.bottom;
        float inset=i?2.2f:0.f;
        // Left and right angled returns.
        poly({L(-w,y0),L(-w+7,y0+3),L(-w+7,y1-3),L(-w,y1),
              L(-w-1.6f,y1-2),L(-w-1.6f,y0+2)},shadow);
        poly({L(w-7,y0+3),L(w,y0),L(w+1.6f,y0+2),L(w+1.6f,y1-2),
              L(w,y1),L(w-7,y1-3)},rgb(0x263944));
        // Broad limestone face with a slight central light rake.
        poly({L(-w+7,y0+3),L(-w+7+inset,y0+3),L(w-7-inset,y0+3),
              L(w-7,y0+3),L(w-7,y1-3),L(-w+7,y1-3)},limestone);
        face(-w+7,y0+3, -w+5,y1-3, shadow,.35f);
        face(w-5,y0+3, w-7,y1-3, litStone,.28f);
        // Projecting cornice: dark underside, pale arris and bronze hairline.
        poly({L(-w-2,y0),L(-w+2,y0-3),L(w-2,y0-3),L(w+2,y0),
              L(w,y0+3),L(-w,y0+3)},litStone);
        line(L(-w+1,y0-2.2f),L(w-1,y0-2.2f),.9f*k,gold,.7f);
        line(L(-w+2,y1-2),L(w-2,y1-2),.7f*k,shadow,.65f);
    }

    // Vertical engaged ribs and fluting continue across the setbacks.
    for(int side:{-1,1})for(int j=0;j<3;j++){
        float x=side*(13.f+j*10.4f);
        float y0=57.f+j*1.8f,y1=253.f-j*1.8f;
        line(L(x,y0),L(x,y1),2.15f*k,shadow,.72f);
        line(L(x-side*1.35f,y0+1),L(x-side*1.35f,y1-1),.72f*k,litStone,.7f);
        line(L(x+side*1.5f,y0+2),L(x+side*1.5f,y1-2),.42f*k,gold,.46f);
    }

    // Recessed windows: deep reveals, bronze mullions, warm but restrained
    // interior light and a small upper lintel. The pattern repeats by storey.
    for(int row=0;row<5;row++){
        float y=73.f+row*42.2f;
        float half=27.f+row*4.35f;
        for(int side:{-1,1}){
            float x=side*(half*.48f);
            float ww=4.0f+row*.26f,hh=10.1f+row*.25f;
            poly({L(x-ww-1.6f,y-hh-1.8f),L(x+ww+1.6f,y-hh-1.8f),
                  L(x+ww+1.6f,y+hh+1.8f),L(x-ww-1.6f,y+hh+1.8f)},shadow);
            poly({L(x-ww,y-hh),L(x+ww,y-hh),L(x+ww,y+hh),L(x-ww,y+hh)},bronze);
            poly({L(x-ww+1.1f,y-hh+1.2f),L(x+ww-1.1f,y-hh+1.2f),
                  L(x+ww-1.1f,y+hh-1.2f),L(x-ww+1.1f,y+hh-1.2f)},glass);
            line(L(x,y-hh+1),L(x,y+hh-1),.8f*k,gold,.85f);
            line(L(x-ww+1,y),L(x+ww-1,y),.65f*k,gold,.72f);
            line(L(x-ww-1,y-hh-1),L(x+ww+1,y-hh-1),.8f*k,litStone,.6f);
            box(c.lamp.x+(x-ww+1)*k,c.lamp.y+(y-hh+1)*k,
                c.lamp.x+(x+ww-1)*k,c.lamp.y+(y+hh-1)*k,
                [&](V& p,float sx,float sy){
                    float u=(sx-c.lamp.x)/k-x,v=(sy-c.lamp.y)/k-y;
                    float pane=ss(-ww,ww,u)*ss(hh,-hh,v);
                    float flicker=.88f+.12f*field.n(x*7+row,y*3+c.t*.07f);
                    p+=windowLight*(.075f*pane*flicker*c.power);
                });
            glow(L(x,y),ww*k*2.1f,hh*k*1.5f,windowLight*(.022f*c.power));
        }
    }

    // Shallow stepped relief panels between the window bays. Chevrons are
    // engraved into the masonry, not pasted-on bright graphic stripes.
    for(int row=0;row<4;row++){
        float y=91.f+row*42.1f,half=28.f+row*4.2f;
        for(int side:{-1,1}){
            float x=side*(half*.16f);
            line(L(x-side*5,y-5),L(x,y),.95f*k,shadow,.8f);
            line(L(x,y),L(x+side*5,y-5),.95f*k,shadow,.8f);
            line(L(x-side*4.2f,y-5.5f),L(x,y-.7f),.42f*k,gold,.66f);
            line(L(x,y-.7f),L(x+side*4.2f,y-5.5f),.42f*k,gold,.66f);
        }
    }

    // Corner bosses, rivets and rain-cut seams add close-up scale cues.
    for(int row=0;row<5;row++){
        float y=84.f+row*42.f,w=28.f+row*4.2f;
        for(int side:{-1,1}){
            P p=L(side*(w-5),y);
            disc(p,1.05f*k,1.05f*k,shadow);
            disc(p+P{-.22f*k,-.25f*k},.48f*k,.48f,gold,.7f);
            line(L(side*(w-2),y+8),L(side*(w-3.4f),y+17),.46f*k,shadow,.42f);
        }
    }

    // Guardian crown: an original, symmetrical bronze winged figure derived
    // from the supplied Statue object's role and silhouette. The existing
    // Fresnel optic remains in front of the figure, so the red lens is still
    // the brightest focal point.
    const V bronzeDark=rgb(0x342b25),bronzeMid=rgb(0x8d6945);
    for(int side:{-1,1}){
        poly({L(side*8,-43),L(side*19,-54),L(side*42,-72),L(side*69,-83),
              L(side*62,-65),L(side*50,-53),L(side*39,-42),L(side*25,-34),
              L(side*12,-33)},bronzeDark);
        poly({L(side*12,-45),L(side*23,-55),L(side*42,-68),L(side*62,-76),
              L(side*55,-64),L(side*43,-54),L(side*31,-44),L(side*18,-37)},bronze);
        // Layered feather plates, individually separated by dark incisions.
        for(int feather=0;feather<5;feather++){
            float x=side*(24+feather*7.1f);
            float y=-48-feather*4.8f;
            line(L(side*(15+feather*2.2f),-42-feather*2.2f),
                 L(x,y),1.65f*k,bronzeMid,.86f);
            line(L(side*(17+feather*2.2f),-43-feather*2.2f),
                 L(x-side*2.1f,y+4.2f),.62f*k,gold,.7f);
        }
        line(L(side*17,-39),L(side*60,-70),1.05f*k,gold,.7f);
        line(L(side*21,-35),L(side*48,-48),.72f*k,patina,.62f);
    }
    // Upright torso, shoulders and small helmeted head above the optic.
    poly({L(-12,-37),L(-9,-56),L(-5,-67),L(0,-70),L(5,-67),
          L(9,-56),L(12,-37),L(7,-29),L(-7,-29)},bronzeDark);
    poly({L(-8,-43),L(-6,-59),L(-2,-65),L(2,-65),L(6,-59),
          L(8,-43),L(5,-34),L(-5,-34)},bronzeMid);
    disc(L(0,-73),5.2f*k,6.1f*k,bronzeDark);
    poly({L(-4.5f,-74),L(-3,-80),L(0,-83),L(3,-80),L(4.5f,-74)},gold);
    line(L(-7,-55),L(7,-55),1.3f*k,gold,.8f);
    line(L(-4,-47),L(4,-47),.9f*k,patina,.8f);

    // The crown's stepped collar visually joins the guardian to the lantern.
    poly({L(-37,-29),L(-31,-35),L(31,-35),L(37,-29),L(34,-24),L(-34,-24)},bronzeDark);
    line(L(-33,-29),L(33,-29),1.35f*k,gold,.78f);
    for(int side:{-1,1}){
        line(L(side*31,-27),L(side*39,-18),1.6f*k,bronzeMid,.75f);
        disc(L(side*33,-29),1.05f*k,1.05f*k,gold,.85f);
    }
}
