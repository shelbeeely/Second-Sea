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
    const V shadow=rgb(0x07111a);
    const V limestone=rgb(0x59666d),litStone=rgb(0x849399);
    const V bronze=rgb(0x654a35),gold=rgb(0x9a7650);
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

    // Limestone is not a flat fill: deterministic mineral mottling, damp
    // lower courses and fine rain runnels break up the large planes at 100%.
    for(const auto t:tiers){
        float half=t.half-7.f;
        box(c.lamp.x-half*k,c.lamp.y+(t.top+3)*k,
            c.lamp.x+half*k,c.lamp.y+(t.bottom-3)*k,
            [&](V& p,float sx,float sy){
                float X=(sx-c.lamp.x)/k,Y=(sy-c.lamp.y)/k;
                float broad=field.f(X*.71f+13,Y*.38f-7);
                float grain=field.f(X*8.7f,Y*5.2f);
                float mineral=field.n(X*.19f+4,Y*.11f);
                float seam=bell((fract(X*.19f+field.n(X*.37f,Y*.08f)*.13f)-.5f)*31);
                float runoff=ss(.18f,.92f,field.f(X*3.8f+c.t*.018f,Y*.16f+4));
                float damp=ss(188,258,Y);
                float value=.91f+.11f*broad+.055f*grain+.035f*mineral-.12f*seam-.10f*damp*runoff;
                p=p*value;
                p+=rgb(0x263a42)*(.045f*seam+.028f*damp*runoff);
                p+=rgb(0xb1aaa0)*(.018f*ss(.54f,.93f,broad)*ss(0,1,grain));
            });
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
            float ww=3.15f+row*.18f,hh=6.4f+row*.16f;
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
                    p+=windowLight*(.031f*pane*flicker*c.power);
                });
            glow(L(x,y),ww*k*1.6f,hh*k*1.2f,windowLight*(.009f*c.power));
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


    // The final shot uncovers the lighthouse's real purpose: a concealed
    // bathysphere lock cut into the rock directly beneath the tower. It is
    // deliberately only legible late in the shot, as the waterline crosses it.
    if(c.shot==6){
        float reveal=ss(2.05f,6.15f,c.local);
        float open=ss(3.15f,7.1f,c.local);
        auto arch=[&](float x,float y){return L(x,y);};
        V iron=rgb(0x101b23),black=rgb(0x02080e);
        V bronze=rgb(0x62432f),brass=rgb(0xb18a52);
        // Deep arched recess and concentric masonry/metal reveals.
        poly({arch(-35,326),arch(-35,276),arch(-31,259),arch(-22,247),
              arch(-12,241),arch(0,238),arch(12,241),arch(22,247),
              arch(31,259),arch(35,276),arch(35,326)},black,.96f*reveal);
        poly({arch(-42,327),arch(-42,276),arch(-37,255),arch(-26,240),
              arch(-14,233),arch(0,230),arch(14,233),arch(26,240),
              arch(37,255),arch(42,276),arch(42,327)},bronze,.92f*reveal);
        poly({arch(-35,326),arch(-35,276),arch(-30,258),arch(-21,246),
              arch(-11,240),arch(0,237),arch(11,240),arch(21,246),
              arch(30,258),arch(35,276),arch(35,326)},black,.99f*reveal);
        // Bathysphere: a pressure-rated brass capsule on a vertical lift,
        // with a thick porthole and small reflected highlights.
        float sphereY=285.f;
        disc(arch(0,sphereY),22*k,27*k,rgb(0x152630),.98f*reveal);
        disc(arch(-2,sphereY-2),18*k,22*k,rgb(0x8a6944),.95f*reveal);
        disc(arch(-3,sphereY-3),14.5f*k,18.5f*k,rgb(0x263e49),.98f*reveal);
        disc(arch(-4,sphereY-4),10.7f*k,14.1f*k,rgb(0x071723),.98f*reveal);
        disc(arch(-8,sphereY-11),3.2f*k,4.8f*k,rgb(0xa9c5c8),.38f*reveal);
        line(arch(-17,269),arch(17,269),2.4f*k,brass,.95f*reveal);
        line(arch(-20,305),arch(20,305),2.2f*k,bronze,.9f*reveal);
        for(int side:{-1,1}){
            line(arch(side*29,254),arch(side*29,325),2.2f*k,brass,.88f*reveal);
            for(int j=0;j<5;j++)disc(arch(side*29,263+j*13),1.25f*k,1.25f*k,brass,.9f*reveal);
        }
        // Split pressure doors retract into the masonry as the lock awakens.
        float slide=19.f*open;
        poly({arch(-34-slide,274),arch(-3-slide*.12f,274),
              arch(-3-slide*.12f,322),arch(-34-slide,322)},rgb(0x24343b),.96f*reveal);
        poly({arch(3+slide*.12f,274),arch(34+slide,274),
              arch(34+slide,322),arch(3+slide*.12f,322)},rgb(0x1a2a32),.96f*reveal);
        for(int side:{-1,1}){
            line(arch(side*(8+slide*.1f),279),arch(side*(8+slide*.1f),316),1.25f*k,brass,.72f*reveal);
            line(arch(side*(14+slide*.1f),280),arch(side*(14+slide*.1f),315),.65f*k,brass,.55f*reveal);
        }
        // Three amber lock lamps and a tiny red pressure warning.
        for(int j=0;j<3;j++){
            P p=arch(-48,268+j*16);
            disc(p,2.2f*k,2.2f*k,rgb(0xd18a45),.9f*reveal);
            glow(p,9*k,7*k,rgb(0xe69a4d)*(.12f*reveal));
        }
        P warning=arch(48,286);
        disc(warning,2.3f*k,2.3f*k,rgb(0xa72f30),.85f*reveal);
        glow(warning,8*k,6*k,rgb(0xd53d32)*(.11f*reveal));
        // A thin cable disappears below the waterline: the city is beneath us.
        line(arch(0,313),arch(0,366),1.05f*k,brass,.72f*reveal);
        disc(arch(0,366),2*k,2*k,brass,.72f*reveal);
    }

}


// Drawn before the Fresnel housing so the optic remains in front of the
// reference-led winged statue, as in the supplied FBX assembly.
void Plate::crown(){
    if(c.size<=0||c.shot==2)return;
    const float k=c.size;
    auto L=[&](float x,float y){return c.lamp+P{x*k,y*k};};
    auto G=[&](float x,float y){return L(x*.62f,y*.32f);};
    // Picky-review correction: the supplied FBX statue is not a broad
    // bird with horizontal wings. Its front silhouette is a narrow vertical
    // figure with two tall, pointed wing/fins framing the central optic and
    // a long tapered support returning to the tower crown. Preserve that
    // distinctive proportion rather than the generic spread-wing pose.
    const V bronzeDark=rgb(0x30271f),bronzeMid=rgb(0x82613f);
    const V bronze=rgb(0x654a35),gold=rgb(0x9a7650);
    for(int side:{-1,1}){
        // Tall blade-like wing: the tip rises almost vertically, then sweeps
        // out to a faceted shoulder beside the lens.
        poly({G(side*3.8f,-15),G(side*7.2f,-38),G(side*12.2f,-79),
              G(side*16.2f,-91),G(side*16.7f,-70),G(side*14.2f,-47),
              G(side*10.4f,-25),G(side*7.1f,-12)},bronzeDark);
        poly({G(side*5.1f,-20),G(side*8.1f,-42),G(side*12.5f,-75),
              G(side*14.4f,-83),G(side*14.2f,-64),G(side*11.7f,-43),
              G(side*8.5f,-24)},bronze);
        // Long raised feather ribs track the FBX's narrow vertical facets.
        for(int j=0;j<4;j++){
            float x=side*(7.0f+j*1.8f);
            float y=-22.f-j*7.2f;
            line(G(side*(4.4f+j*.65f),-17.f-j*1.4f),
                 G(x,-78.f+j*3.6f),1.25f*k,bronzeMid,.88f);
            line(G(x-side*.55f,y),G(x-side*.9f,y-8.2f),.43f*k,gold,.66f);
        }
        line(G(side*5.4f,-20),G(side*13.2f,-76),.9f*k,gold,.74f);
        // Lower wing root and the slender support tail.
        poly({G(side*5.4f,10),G(side*10.8f,18),G(side*7.3f,36),
              G(side*3.1f,51),G(side*2.2f,32)},bronzeDark);
        line(G(side*5.2f,13),G(side*3.1f,45),.82f*k,bronzeMid,.78f);
    }
    // The central body is deliberately slender; the existing Fresnel lens
    // sits in front of it and remains the luminous centre of the composition.
    poly({G(-4.4f,-28),G(-2.2f,-49),G(0,-57),G(2.2f,-49),G(4.4f,-28),
          G(3.4f,8),G(2.2f,45),G(0,53),G(-2.2f,45),G(-3.4f,8)},bronzeDark);
    poly({G(-2.5f,-29),G(-1.1f,-46),G(0,-51),G(1.1f,-46),G(2.5f,-29),
          G(1.8f,8),G(0,43),G(-1.8f,8)},bronzeMid);
    line(G(0,-47),G(0,42),.75f*k,gold,.72f);
    // A small crown cap sits above the orb without becoming a second focal
    // point. The lens housing itself remains owned by beacon().
    poly({G(-5.8f,-53),G(-4.2f,-60),G(0,-64),G(4.2f,-60),G(5.8f,-53),
          G(3.1f,-49),G(-3.1f,-49)},bronzeDark);
    line(G(-4.4f,-55),G(4.4f,-55),.82f*k,gold,.72f);
    // Compact collar ties the figure back into the lantern's bronze frame.
    poly({G(-27,-27),G(-22,-33),G(22,-33),G(27,-27),G(24,-23),G(-24,-23)},bronzeDark);
    line(G(-23,-28),G(23,-28),1.05f*k,gold,.78f);
    for(int side:{-1,1}){
        disc(G(side*24,-27),.9f*k,.9f*k,gold,.82f);
        line(G(side*22,-25),G(side*29,-17),1.25f*k,bronzeMid,.7f);
    }
}
