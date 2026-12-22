#pragma once
#include "plate.h"
// Rotating beam. Integrate a short stretch of scattering medium about the
// optical axis, widening and attenuating it with distance through the rain.
void Plate::shaft(bool front){
    if(c.size<=0||c.shot==1||c.shot==2)return;
    float k=c.size,dir=sinf(c.turn),facing=cosf(c.turn);
    float side=dir>0?1:-1;
    float angle=c.beam;
    if(!front&&facing>0)return;
    if(front&&facing<=0)return;
    box(0,0,WIDTH,min(c.base(),c.horizon+20),[&](V& out,float x,float y){
        float across=(x-c.lamp.x)*side;
        float dist=across/(.15f+abs(dir));
        float width=8*k+max(0.f,dist)*.092f;
        float v=abs(y-c.lamp.y-angle*dist)/width;
        if(v>3.5f||across<0)return;
        float light=ss(-1,32*k,across)*bell(dist/(k*1000));
        float haze=field.f((x+c.t*18)*.75f,y*1.38f);
        float b=(.42f+.62f*ss(1.05f,.3f,v)+.12f*bell(v*8))*ss(1.5f,.65f,v)+.16f*bell(v);
        out+=rgb(0xffd18c)*((.15f+.098f*haze)*b*light*c.power*ss(0,.22f,abs(dir)));
    });
}
void Plate::island(){
    if(c.size<=0||c.shot==1||c.shot==2||c.shot==4)return;
    float k=c.size;
    auto A=[&](float x,float y){return c.lamp+P{x*k,y*k};};
    V basalt=rgb(0x091725);
    float par=c.drift*.005f;
    auto slope=[&](float x){
        x+=par;
        return 252.f+127*powf(clamp((abs(x)-100)/375),1.24f)
            +21*field.f(x*1.65f,129)+11*field.f(x*6,122)+6*field.n(x*.29f,203);
    };
    RNG r{8422};
    for(int i=0;i<134;i++){
        float x=r(-382,413),h=r(12,102)*(.23f+.77f*ss(31,200,abs(x)));
        if(x<-182&&x>-67)continue;
        tree(A(x,slope(x)+11),h*k,basalt*r(.78f,1.52f),142+i*171);
    }
    auto cottage=[&](float x,float y,float a){
        auto Q=[&](float b,float h){return A(x+a*b,y+a*h);};
        poly({Q(-47,0),Q(42,0),Q(42,53),Q(-47,53)},rgb(0x22313b));
        poly({Q(-51,0),Q(-25,-24),Q(27,-24),Q(47,1)},rgb(0x0a1924));
        poly({Q(-47,0),Q(-24,-21),Q(0,0),Q(0,49),Q(-47,49)},rgb(0x384451));
        line(Q(-51,1),Q(-24,-24),k*3.2f,basalt);
        line(Q(-24,-24),Q(48,-1),k*1.8f,dark,.4f);
        line(Q(17,-14),Q(17,-34),k*7,basalt);
        for(float u:{-32.f,-17.f,10.f,26.f}){
            line(Q(u,10),Q(u,22),k*8*a,dark);
            line(Q(u,12),Q(u,20),k*5*a,fire*(1.6f+r()));
            line(Q(u-3,15),Q(u+3,15),k,basalt);
            glow(Q(u,16),24*k,24*k,fire*.17f);
        }
    };
    cottage(-116,221,.98f);
    cottage(83,231,.67f);
    // Rough coastal basalt. Vertical fissures use a sheared rock coordinate.
    for(int i=0;i<w;i++){
        float x=((i+.5f)*px-c.lamp.x)/k;
        if(abs(x)>535)continue;
        float a=slope(x),edge=(a-252)*.024f;
        for(int j=max(0,int((c.lamp.y+k*a)*s));j<h;j++){
            float y=((j+.5f)*px-c.lamp.y)/k;
            if(y>370+6*field.n(x*.17f,c.t*2))break;
            float u=x+.32f*y+2*field.f(x*5,y*5);
            float f=field.f(u*2.31f,y*1.9f),g=field.n(u*.082f,y*.035f);
            float rough=field.f(x*14,y*16);
            float n=field.n(u*.082f+.06f,y*.035f)-g;
            float l=clamp(.25f+3.17f*n+.71f*f+.63f*rough+.045f*edge);
            V tint=mix(rgb(0x060e1a),rgb(0x263b48),l);
            tint+=rgb(0x829ca2)*(ss(.49f,.97f,l)*.052f);
            tint+=fire*(.034f*bell((x+122)/41)*ss(310,245,y)*(.59f+g));
            pix(i,j)=tint;
        }
    }
    // Swash on the foot of the basalt. Break the edge with overlapping
    // outcrops and turbulent foam, with highlights on sunward facets.
    for(int j=0;j<134;j++){
        float x=r(-448,445),y=r(352,371),rx=r(3,22),ry=r(2,13);
        float n=r();
        if(slope(x)>y)continue;
        P o=A(x,y);
        disc(o,rx*k,ry*k,rgb(0x091622)*(.64f+.74f*n));
        bez(A(x-rx,y),A(x-rx*.77f,y-ry),A(x-.31f*rx,y-ry),A(x+.26f*rx,y-ry*.93f),
            k*.97f,rgb(0x658390),n*.67f,false,.06f,6);
    }
    P a=A(-517,335),b=A(517,393);
    box(a.x,a.y,b.x,b.y,[&](V& p,float xx,float yy){
        float x=(xx-c.lamp.x)/k,y=(yy-c.lamp.y)/k;
        float s=field.f(x*.81f+c.t*15,y*5.4f-c.t*23);
        float n=field.f(x*5.6f+c.t*47,y*18.1f+c.t*23);
        float crest=y-368-8*field.f(x*2,c.t*19)-4*sinf(.049f*x+2.5f*c.t);
        float e=bell((crest+3*s)/4.9f)*ss(516,312,abs(x));
        float foam=ss(-.34f,.77f,s+.65f*n);
        p=mix(p,rgb(0xa6cbd6),clamp(e*foam*.69f));
        p+=rgb(0x7095a8)*(bell((crest-7)/2.3f)*ss(.14f,.55f,n)*ss(513,365,abs(x))*.55f);
    });
}
void Plate::beacon(){
    if(c.size<=0||c.shot==2)return;
    P o=c.lamp;float k=c.size;
    auto L=[&](float x,float y){return o+P{x*k,y*k};};
    V iron=rgb(0x06101b),nickel=rgb(0x527380),edge=rgb(0x9fb7bc);
    auto rim=[&](float a,float y,float b,float z,float wd,V col,float opacity=1){
        line(L(a,y),L(b,z),wd*k,col,opacity);
    };
    auto cylinder=[&](float top,float bot,float w0,float w1,V tint,float shine=1){
        float m=max(w0,w1)+px/k;
        box(o.x-m*k,o.y+top*k,o.x+m*k,o.y+bot*k,[&](V& p,float x,float y){
            float Y=(y-o.y)/k,X=(x-o.x)/k;
            float r=mix(w0,w1,clamp((Y-top)/(bot-top))),n=X/r;
            if(abs(n)>1||Y<top||Y>bot)return;
            float spec=bell((n+.77f)*19)+.3f*bell((n-.87f)*26);
            float seams=.84f+.16f*ss(.038f,.11f,fract(Y/7.2f+.02f));
            float weathering=field.f(X*12,Y*5)+.63f*field.n(X*.241f,Y*.55f);
            V albedo=tint*(seams*(.088f+.78f*ss(.37f,-1.05f,n))*(.88f+.26f*weathering));
            albedo+=nickel*(.32f*shine*spec);
            albedo+=fire*(c.power*shine*bell((n-.50f)*5)*.19f*bell(Y*.061f));
            p=albedo;
        });
    };
    if(c.shot!=1){
        cylinder(52,260,22,43,rgb(0xa6b7b9),.38f);
        cylinder(91,138,25.9f,30.8f,rgb(0x662734),.3f);
        cylinder(181,227,35.3f,40,rgb(0x58232f),.3f);
        cylinder(238,266,42,45,rgb(0x30414f),.5f);
        for(int i=0;i<4;i++){
            float u=i%2?6:-7,y=71+45*i;
            rim(u,y-4,u,y+9,10,iron);
            rim(u-1,y-3,u-1,y+8,5.7f,i==2?nickel:fire*1.04f);
            rim(u-4,y+2,u+4,y+2,1.2f,dark);
            rim(u-6,y+10,u+6,y+10,2,iron);
            if(i!=2)glow(L(u,y+3),19*k,16*k,fire*.21f);
        }
        for(int i=-3;i<=3;i++){
            float x=i*11;
            rim(x,45,x*.58f,67,2.4f,iron);
        }
    }
    cylinder(18,41,28,29,rgb(0x293e49));
    cylinder(39,49,42,39,rgb(0x233441));
    cylinder(49,57,32,26,rgb(0x51616a));
    cylinder(-28,23,27,27,rgb(0x263c46),.7f);
    cylinder(-31,-26,34,34,rgb(0x3a4b55));
    cylinder(-53,-31,4,34,rgb(0x353744));
    for(int i=-3;i<=3;i++)rim(i,-53,i*10,-32,1.15f,iron);
    rim(0,-80,0,-50,2.15f,iron);disc(L(0,-55),4.5f*k,5*k,iron);
    rim(-10,-71,13,-71,1.16f,iron);
    rim(-9,-73,-9,-70,3,iron);
    // Bronze frame with inset bull's-eye Fresnel panels. Radius in each
    // rotating panel controls the sawtooth of the prismatic annuli.
    float amp=c.power*(c.shot==1?.74f:1.f),facing=sq(cosf(c.turn)),pulse=amp*(.63f+.63f*facing);
    float spin=c.t*.296f+.287f;
    box(o.x-26*k,o.y-24*k,o.x+26*k,o.y+22*k,[&](V& p,float x,float y){
        float X=(x-o.x)/k,Y=(y-o.y)/k;
        if(abs(X)>26||Y>22||Y< -24)return;
        float angle=asinf(clamp(X/26,-1,1));
        float n=field.f(X*14,Y*14),f=field.n(X*9,Y*8);
        V glass=rgb(0x183041)*(.61f+.37f*n)+fire*(pulse*.24f*bell(X*.07f));
        glass+=rgb(0xb6deed)*(.11f*bell((angle+.85f)*6));
        if(abs(X)<22&&abs(Y)<20.7f){
            float a=asinf(X/22);
            float rotA=(a+spin)*.95492966f;
            float u=(fract(rotA+.5f)-.5f)*25.42f;
            float r=sqrtf(u*u+Y*Y);
            float grooves=(r-3.1f)*.885f;
            float facet=fract(grooves+.025f*f),shine=bell((facet-.18f)*13);
            float axis=bell(u*.19f)*bell(Y*.164f);
            float window=bell((a-.47f*sinf(c.turn))*.98f);
            float glassEdge=ss(.9f,1,abs(X)/22);
            float caustic=.051f+.27f*facet*facet+1.63f*shine+.57f*bell((facet-.91f)*34);
            float stria=ss(.05f,.16f,facet)*ss(1,.91f,facet);
            caustic*=.49f+.61f*stria;
            caustic*=.14f+1.3f*sq(cosf(r*.46f-Y*.13f+a*2.2f))+.25f*n;
            if(r<3.12f)caustic=2.72f*bell(r*.39f)+.16f;
            float spec=bell((u+.34f*Y-5)*2.8f)+.75f*bell((u-.35f*Y+4)*4);
            V warmth=mix(V{1,.192f,.023f},V{1,.71f,.33f},clamp(axis+.35f*window));
            glass=warmth*(pulse*(.033f+caustic*(.18f+1.13f*axis+.33f*spec)+.66f*axis)*window*(1-.78f*glassEdge));
            glass+=rgb(0x81bace)*(.18f*shine+.026f*spec);
            if(abs(u)>11.62f||abs(Y)>19.5f){
                float glint=bell((abs(u)-11.74f)*19);
                glass=iron+fire*(pulse*(.032f+.34f*glint));
            }
        }
        float dirt=.62f*field.f(X*19,Y*4.1f)+.42f*field.f(X*72,Y*48);
        glass*=.91f+.29f*dirt;
        float vertical=bell((X+16.5f)*2)+.4f*bell((X-13.2f)*3);
        p=glass*(.86f+.19f*n+.088f*f)+edge*(.28f*vertical);
    });
    int count=5;
    for(int i=0;i<count;i++){
        float a=-26.4f+13.2f*i;
        if(i==2)a=4.9f+2.3f*sinf(c.t*.63f);
        if(i>0&&i<4)rim(a,-24,a,22,.32f,iron,.73f);
        else rim(a,-28,a,26,3.78f,iron);
    }
    for(int j:{-1,1}){
        rim(j*27,-26,j*27,32,2.1f,iron);
        rim(j*26,-26,j*26,25,.37f,fire*amp);
        rim(j*28,-27,j*28,31,.45f,nickel);
        rim(j*31,-27,j*31,40,1.4f,iron);
        rim(j*21,-25,j*4,22,.41f,iron,.85f);
    }
    for(float y:{-28.f,-25.f,22.f,24.f,39.f,43.f,48.f,52.f}){
        float a=y<31?28:y<49?42:33;
        rim(-a,y,a,y,k>5?1.11f:1.75f,iron);rim(-a,y-.61f,a,y-.61f,.38f,nickel);
    }
    for(int j=-5;j<=5;j++){
        float a=41*sinf((j+.16f)*.286f),y=13+3.1f*cosf(j*.29f);
        rim(a,y,a,41,1.18f,iron);
        rim(a-.51f,y,a-.51f,40,.22f,nickel);
        disc(L(a,y),1.01f*k,1.01f*k,iron);
    }
    for(int i=0;i<3;i++){
        float a=13+8*i;
        bez(L(-41,a),L(-22,a+4),L(22,a+4),L(41,a),k*(i?.77f:1.43f),iron);
        bez(L(-41,a-.66f),L(-22,a+3.34f),L(22,a+3.34f),L(41,a-.66f),k*.29f,edge,.77f);
    }
    if(c.shot==1){
        for(int h:{-1,1}){
            for(int i=0;i<12;i++){
                float y=-25+i*4.62f,x=h*27;
                disc(L(x,y),.528f*k,.53f*k,iron);
                disc(L(x-.077f,y-.12f),.346f*k,.33f*k,nickel,.55f);
                rim(x-.14f,y-.09f,x+.065f,y+.11f,.127f,iron);
            }
        }
    }
    for(int j=0;j<20;j++){
        float x=-39+j*4;
        disc(L(x,45),.54f*k,.54f*k,nickel,.9f);
    }
    float brightness=amp*(.48f+1.98f*facing)*(c.shot==1?.41f:1.f);
    glow(o,k*91,k*78,fire*(brightness*.21f));
    glow(o,k*235,k*151,fire*(.046f*brightness));
    glow(o,k*190,k*3.2f,fire*(brightness*.17f));
    if(k<4){
        glow(o,22*k,21*k,fire*(brightness*4));
        glow(o,490*k,6*k,rgb(0xfdd299)*(.065f*brightness));
    }
}
