#pragma once
#include "plate.h"

void Plate::water(){
    if(sea.empty()||c.horizon>=HEIGHT)return;
    Canvas reflection(w);
    img.swap(reflection.img);
    img=reflection.img;
    // The normal atlas comes from the displaced surface in Blender. Two
    // rotated, differently scaled patches keep the 58 m tile out of view.
    auto wave=[&](float x,float z){
        int i=floorf(x),j=floorf(z);
        x-=i;z-=j;
        int a=i&255,b=(i+1)&255,p=(j&255)*256,q=((j+1)&255)*256;
        return mix(mix(sea[p+a],sea[p+b],x),mix(sea[q+a],sea[q+b],x),z);
    };
    float F=1210*c.seaZoom,H=4.85f/c.seaZoom,level=c.horizon;
    float anchor=c.base(),oceanTime=c.t;
    float d=ss(15,21,c.t)*ss(22.5f,21,c.t);
    box(0,level,WIDTH,HEIGHT,[&](V& out,float x,float y){
        float v=max(.1f,y-level),dir=(x-960)/F;
        float Z=H*F/(v+8.f),X=Z*dir+c.drift*.025f;
        float near=ss(0,105,v);
        V q=wave(X*4.414f+146,Z*4.414f+14);
        float scale=1+q.z*near*.028f;
        V b=wave((X*9.4f+Z*18.9f)*scale,(-X*18.9f+Z*9.4f)*scale);
        V j=wave((X*84+Z*7.1f)*scale,(Z*91-X*5.4f)*scale);
        float ripple=field.f(X*109+oceanTime*24,Z*160+oceanTime*48);
        float nx=(q.x+.48f*b.x+.19f*j.x+.018f*ripple);
        float nz=(q.y+.52f*b.y+.22f*j.y+.038f*ripple);
        float height=q.z+b.z*.14f+j.z*.037f;
        float mask=ss(0,150,v);
        float detail=ss(40,275,v);
        nx*=.45f+.55f*detail;nz*=.42f+.58f*detail;
        float nv=clamp(v/F-(nx*dir+nz)*mask,0,1);
        float rx=x+F*2*nv*(nx-dir*nz);
        float ry=y-2*F*nv;
        float foot=ss(488*c.size,136*c.size,abs(rx-c.lamp.x))*ss(0,85,v);
        float reflectedY=ry+2*(anchor-level)*foot;
        V sky=reflection.sample(rx,reflectedY);
        float gapY=5.8f+7.3f*(1-detail);
        sky=(sky*2+reflection.sample(rx-3,reflectedY+gapY)+reflection.sample(rx+3,reflectedY-gapY))*.25f;
        // Hits on a facing wave see water beyond the crest.
        if(ry>level)sky=mix(sky,rgb(0x25445b),ss(0,35,ry-level));
        float f=1-nv;
        float fresnel=.024f+.965f*f*f*f*f*f;
        V depth=mix(rgb(0x051523),rgb(0x113043),clamp(.47f+.69f*height-.82f*nz));
        out=mix(depth,sky,.13f+fresnel*.55f);
        float glitter=clamp(.35f+3.1f*nz+height*.65f+1.85f*ripple);
        float gap=abs(rx-c.lamp.x);
        float incident=abs(reflectedY-c.lamp.y);
        float spark=bell(gap/(10+.16f*v))*bell(incident/82);
        float facing=.25f+.75f*sq(cosf(c.turn));
        out+=fire*(ss(0,90,v)*spark*glitter*glitter*3.6f*facing*c.power);
        out+=fire*(bell((x-c.lamp.x)/(31+.16f*v))*glitter*facing*c.power*.078f);
        if(c.radius>0)
            out+=rgb(0xffedd2)*(.44f*glitter*bell((rx-c.moon.x)/104)*bell((ry-c.moon.y)/201));
        if(c.shot==2){
            // The source is outside this macro shot. Its mirror image still
            // intersects the rippling water, behind the rising blue light.
            float vfield=field.f(1.18f*X*41,54*Z+c.t*28);
            V high=rgb(0x4f718c)*(.63f+.34f*vfield+.87f*q.z+.31f*ripple);
            out=mix(out,high,.4f*ss(0,1,nv*2.44f));
            float angle=.98f*gap/(58+.116f*v);
            float reflection=bell(angle)*bell(incident/234);
            out+=fire*(reflection*(.33f+2*sq(glitter))*(1+.43f*vfield)*c.power);
            out+=rgb(0x577689)*(.041f*clamp(vfield+.45f));
        }
        float curl=ss(.097f,.214f,-nz+height*.061f+ripple*.095f);
        out+=rgb(0x78aab9)*(curl*curl*(.20f+glitter*.32f)*mask);
        float mist=ss(134,0,v)*(.88f+.06f*ripple);
        out=mix(out,rgb(0x5f8194)*(.39f-.151f*c.clear),mist);
        if(c.foam>0){
            float center=c.shot==2?692+37*c.local:525+220*c.u;
            float edge=abs((X-c.drift*.025f)-(center-960)*Z/F);
            float dist=abs((v-(c.shot==2?330+117*c.u:72))*(.0075f/c.seaZoom));
            float light=bell(edge*.41f)*bell(dist)*(1.1f+1.28f*ripple+height*.95f);
            out+=ice*(max(0.f,light)*(.094f+glitter*.47f)*c.foam*(1-.44f*d));
            if(c.shot==3){
                // Long gravity wave and a trailing, broken whitecap.
                float e=ss(.01f,.22f,c.u)*ss(1.18f,.62f,c.u);
                float dx=x-(540-132*c.u),dy=(v-37)*5.35f;
                float radius=sqrtf(dx*dx+dy*dy)+height*27+19*ripple;
                float gap=radius-(88+788*c.u);
                float ridge=bell(gap/18)+.48f*bell((gap+100)/10);
                float foam=ss(-.33f,.64f,ripple+.26f*glitter+.38f*height);
                out*=1-.69f*e*bell((gap+48)/49);
                out+=rgb(0x8ecee3)*(e*ridge*foam*.87f);
            }
        }
    });
}

// A wet steel bell buoy. The four channels are waterline X/Z and the two
// independent rigid-body angles from the Bullet bake (radians).
void Plate::buoy(){
    if(c.shot!=0)return;
    auto motion=readData<float>(cache+"/buoy.bin",144*4);
    const float* q=motion.data()+c.frame*4;
    float k=69+8*c.u;
    P o={652-365*c.u+q[0]*k,694+41*c.u-q[1]*k};
    auto B=[&](float x,float y){return o+rot({x*k,y*k},q[2]);};
    V rust=rgb(0x562629),steel=rgb(0x152637),shine=rgb(0x7c96a0);
    for(int side:{-1,1}){
        P a=B(.52f*side,-.18f),b=B(.23f*side,-1.79f);
        line(a,b,.061f*k,steel);line(a+P{1.1f,0},b+P{1.1f,0},.84f,shine);
        line(B(.50f*side,-.33f),B(-.33f*side,-.93f),.029f*k,steel);
        line(B(.34f*side,-.90f),B(-.23f*side,-1.67f),.018f*k,steel);
    }
    auto beam=[&](float y,float a,float b,float h,V col){
        poly({B(-a,y),B(a,y),B(b,y+h),B(-b,y+h)},col);
        line(B(-a,y),B(a,y),1.25f,shine,.71f);
        line(B(-a*.53f,y),B(-b*.53f,y+h),a*k*.39f,shine,.17f);
        line(B(.81f*a,y),B(.81f*b,y+h),a*k*.32f,dark,.67f);
    };
    beam(-.38f,.61f,.77f,.12f,rust);beam(-.26f,.77f,.78f,.28f,rgb(0x220f16));
    beam(-.10f,.8f,.78f,.09f,dark);beam(-.46f,.36f,.42f,.12f,steel);
    beam(-.03f,.78f,.65f,.16f,rgb(0x121a24));
    beam(-.91f,.42f,.40f,.065f,steel);beam(-1.83f,.32f,.32f,.12f,rust);
    beam(-2.04f,.127f,.13f,.22f,steel);
    P tip=B(0,-1.36f),tongue=tip+rot({0,.47f*k},q[3]);
    line(tip,tongue,.035f*k,steel);disc(tongue,.056f*k,.056f*k,dark);
    line(B(0,-1.68f),tip,.042f*k,dark);beam(-1.45f,.116f,.182f,.35f,steel);
    beam(-1.1f,.205f,.213f,.05f,rust);
    line(B(.19f,-1.78f),B(.195f,-2.39f),1.08f,steel);
    P red=B(0,-1.98f);
    float lamp=.086f+3.5f*ss(.32f,.015f,abs(sinf(c.t*1.81f-.1f)));
    V col={1,.043f,.019f};
    disc(red,.092f*k,.074f*k,col*lamp,1,true);
    glow(red,45,41,col*(.21f*lamp));glow(red,92,3,col*(.136f*lamp));
    for(int i=0;i<76;i++){
        float a=(i*.27f+field.n(i,c.t*4))*2.98f;
        P p=o+P{65*cosf(a),sinf(a)*4+field.n(i,c.t*5)*3};
        line(p,p+P{3+rnd(i)*11,0},.5f+rnd(108+i),rgb(0x8aabb8),.31f);
    }
    box(o.x-168,o.y, o.x+168,HEIGHT,[&](V& out,float x,float y){
        float dy=y-o.y;
        float u=x-o.x+field.f(x*1.26f,y*12+c.t*55)*(32+dy*.32f);
        out*=1-.73f*bell(u/44)*ss(123,0,dy);
        out+=col*(lamp*.06f*bell((u-93*sinf(q[2]))/8)*ss(0,95,dy));
    });
}
