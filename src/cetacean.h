#pragma once
#include "plate.h"
// A swept body with a moving spine, two pectorals, dorsal fin and two
// independently flexing flukes. World Z points toward the lens. The (u,v)
// coordinates survive rasterization and drive the same material at every scale.
struct Humpback {
    Plate& p;
    Whale a;
    const Cut& c;
    float t,phase,L;
    vector<float> depth;
    enum Part { BODY, FLIPPER, FLUKE, DORSAL };
    struct Vertex { V pos,n; P uv; };
    Humpback(Plate& plate,Whale model):p(plate),a(model),c(plate.c),t(c.t),phase(a.phase),L(a.length),depth(p.w*p.h,-1e6f){}
    // Length station, dorsal height, belly height, half width (in body lengths).
    static constexpr float stations[][4]={
        {0,-.004f,.002f,.003f},{.009f,-.013f,.021f,.026f},{.032f,-.021f,.042f,.057f},
        {.08f,-.031f,.059f,.076f},{.154f,-.054f,.075f,.091f},{.227f,-.081f,.089f,.099f},
        {.32f,-.093f,.101f,.099f},{.438f,-.091f,.097f,.089f},{.56f,-.078f,.072f,.066f},
        {.65f,-.065f,.049f,.049f},{.73f,-.045f,.034f,.034f},{.812f,-.027f,.022f,.017f},
        {.875f,-.018f,.017f,.013f},{.905f,-.012f,.011f,.029f},{.944f,-.004f,.004f,.019f},
        {.96f,0,0,.002f}
    };
    float profile(float u,int n)const{
        int i=0;while(i<14&&u>stations[i+1][0])++i;
        auto val=[&](int k,int j){return stations[std::clamp(k,0,15)][j];};
        float delta=val(i+1,0)-val(i,0),s=clamp((u-val(i,0))/delta);
        float A=val(i,n),B=val(i+1,n);
        float m=(B-val(i-1,n))/(val(i+1,0)-val(i-1,0));
        float l=(val(i+2,n)-A)/(val(i+2,0)-val(i,0));
        return cubic(A,A+delta*m/3,B-delta*l/3,B,s);
    }
    float spine(float u)const{
        return .103f*sq(ss(.29f,1.17f,u))*sinf(phase-6.8f*u)+.014f*sq(u)*cosf(phase-3*u);
    }
    float lip(float u)const{
        return -.245f-.135f*sinf(14.1f*u)+.41f*ss(.068f,.225f,u);
    }
    V place(float u,float y,float z)const{
        float flex=atanf((spine(u+.001f)-spine(u-.001f))*500);
        P offset=rot(P{-u+y*sinf(flex),spine(u)+y*cosf(flex)},a.pitch);
        P location=a.nose+offset*(L*(1+.052f*z));
        return {location.x,location.y,z*L};
    }
    V body(float u,float angle)const{
        float hi=profile(u,1),lo=profile(u,2),r=profile(u,3);
        float ca=cosf(angle),sa=sinf(angle);
        float papilla=ss(.246f,.112f,u)*ss(.001f,.016f,u);
        float bumps=papilla*(.002f*sq(ss(.34f,1,sinf(u*324+sin(angle*17)*2.2f)))+.0008f*field.n(u*158,angle*11));
        float lipDelta=angle-lip(u);
        float margin=ss(.244f,.18f,u);
        float extra=bumps+.002f*margin*bell((lipDelta-.09f)*11);
        float y=mix(hi,lo,.5f+.5f*sa)+extra*sa;
        float z=r*ca+extra*ca;
        return place(u,y,z);
    }
    V fin(float r,float v,int side)const{
        float move=.23f*sinf(phase*.82f+side*.42f-.91f*r);
        float u=.304f+.137f*r+.121f*r*r;
        float width=(.024f+.0085f*sinf(PI*powf(r,.82f)))*(1-powf(r,3.3f));
        float bumps=(.0021f*sinf(r*72)+.00145f*sinf(133*r))*ss(.1f,.26f,r);
        float y=.022f+(.218f+move*.51f)*r-.060f*r*r;
        float z=(.083f+.014f*ss(0,.21f,r)+(.133f-.32f*move)*r-.018f*r*r)*side;
        if(side<0){u-=.125f*r;y-=.057f*r;}
        return place(u+v*width+bumps*ss(.5f,-1,v),y-.72f*v*width+.029f*sinf(4*r),
                     z+.014f*(1-v*v)*(1-r)+v*width*.31f);
    }
    V fluke(float r,float v,int side)const{
        float theta=.79f+.24f*sinf(phase-5.1f);
        float u=.874f+.033f*r+.103f*r*r;
        float spread=.105f*(1-powf(r,1.53f))*(.8f+.42f*sinf(r*PI*1.34f));
        float dent=.029f*bell(r*25);
        float edge=spread-dent+.0026f*(.44f*sinf(131*r)+sinf(50*r))*ss(.16f,.34f,r);
        float reach=side*.161f*r;
        return place(u+edge*v,reach*sinf(theta)+.018f*r*r+.008f*sinf(PI*v),
                     reach*cosf(theta)+.009f*sinf(PI*v));
    }
    V dorsal(float r,float v)const{
        float u=.565f+.133f*r+.025f*v;
        float height=.032f*powf(ss(0,.73f,r),1.5f)*ss(.94f,.71f,r);
        return place(u,profile(u,1)+.012f-(.012f+height)*v,.009f*sinf(PI*r)*(1-v));
    }
    V material(Part part,V n,P uv,float x,float y)const{
        float u=uv.x,v=uv.y;
        float X=u*(part==BODY?3630:part==FLIPPER?934:491),Y=v*(part==BODY?320:154);
        float texture=field.f(X,Y);
        float rough=field.f(X*4,Y*3.1f);
        float grain=field.n(X*1.18f,Y*.92f);
        float coarse=field.f(X*.41f,Y*.46f);
        float var=clamp(.41f+.62f*texture+.39f*coarse+.23f*rough);
        V pigment=mix(rgb(0x07141f),rgb(0x305064),var);
        float plates=0,line=0,edge=0;
        if(part==BODY){
            float seam=v-lip(u);
            float mouth=ss(.235f,.195f,u);
            float margin=mix(1.19f,lip(u)+.21f,ss(.31f,.095f,u));
            float boundary=margin+.045f*sinf(31*u)+coarse*.27f+rough*.065f;
            plates=ss(boundary-.03f,boundary+.08f,v)*ss(.69f,.46f,u);
            float wave=(v-margin*.54f+u*1.37f+.032f*sinf(21*u)+.004f*texture)*14.0f;
            float groove=fract(wave);
            float crease=ss(.29f,.016f,abs(groove-.5f));
            V belly=mix(rgb(0x446574),rgb(0xa5b8b9),var);
            belly*=1-.66f*crease;
            pigment=mix(pigment,belly,plates);
            n.y+=plates*(.36f*sinf(TAU*groove)+.15f);
            line=mouth*bell((seam+.0035f)*42);
            pigment*=1-.96f*line;
            pigment+=rgb(0x758991)*(mouth*bell((seam-.074f)*28)*.4f);
            edge=ss(-.48f,-1.33f,v)*ss(.18f,.39f,u);
        }else{
            float whitePatch=ss(.19f,.42f,coarse+v*.31f+rough*.34f+.24f*u);
            if(part==DORSAL)whitePatch=0;
            if(part==FLUKE)whitePatch*=.26f;
            if(part==FLIPPER)whitePatch*=.83f*ss(.21f,.46f,u);
            pigment=mix(pigment,rgb(0x9ebabc)*(.58f+var*.54f),whitePatch);
            if(part==FLIPPER)edge=.76f*ss(-.72f,-.96f,v);
            if(part==FLUKE)edge=.53f*ss(.76f,.98f,v);
            if(n.z<0)n=n*(-1);
            if(part==FLIPPER)n=norm(mix(V{0,.39f,.92f},n,ss(.05f,.4f,u)));
        }
        float spots=ss(.35f,.59f,rough+.29f*grain+.18f*coarse);
        float scar=ss(.87f,.965f,field.n(X*.027f+texture*.06f,Y*.58f+X*.09f));
        pigment+=rgb(0x7ea1ae)*((spots*.47f+scar*.36f)*ss(.42f,.71f,var));
        n=norm(n+V{.067f*rough+.031f*grain,.079f*texture+.053f*grain,0});
        if(n.z<0)n=n*(-1);
        V key=norm(V{.34f,-.89f,.24f});
        float sun=clamp(dot(key,n));
        float rim=1-clamp(n.z);
        float sheen=powf(clamp(dot(n,norm(V{.23f,-.71f,.66f}))),42);
        float glint=powf(clamp(dot(n,norm(V{-.44f,-.84f,.32f}))),32);
        float sky=ss(.36f,.95f,-2*n.y*n.z);
        float gold=c.shot==4?(.14f+.83f*c.iris+.33f*c.answer):.14f*ss(770,100,len(P{x,y}-c.lamp));
        float rake=ss(.2f,.84f,n.x-.25f*n.y+.27f);
        V color=pigment*(.19f+.91f*sun+.17f*clamp(n.y));
        color+=rgb(0x75c6df)*(.16f*sky+.32f*sheen+.76f*glint)*(.8f+.42f*rough);
        color+=ice*(sq(rim)*(.054f+.26f*sun+.06f*edge));
        color+=fire*(gold*(rake*(.024f+.18f*var)+.55f*sheen));
        color+=ice*(a.light*(edge*.046f+spots*(.022f+edge*.48f)));
        color*=1-.86f*line;
        if(part==FLIPPER)color*=.42f+.44f*ss(.02f,.71f,u);
        if(part==FLUKE)color*=.14f+.27f*ss(0,.86f,u);
        float veil=c.shot==6?.12f:c.shot==5?.04f:.005f;
        return mix(color,rgb(0x42718f),veil);
    }
    void triangle(const Vertex& a,const Vertex& b,const Vertex& d,Part part){
        P o=a.pos.xy(),ab=b.pos.xy()-o,ad=d.pos.xy()-o;
        float det=ab.x*ad.y-ab.y*ad.x;
        if(abs(det)<1e-6f)return;
        float inv=1.f/det;
        int left=max(0,int(o.x+min({0.f,ab.x,ad.x}))),right=min(p.w-1,int(o.x+max({0.f,ab.x,ad.x})));
        int top=max(0,int(o.y+min({0.f,ab.y,ad.y}))),bottom=min(p.h-1,int(o.y+max({0.f,ab.y,ad.y})));
        for(int j=top;j<=bottom;j++)for(int i=left;i<=right;i++){
            P v={i+.5f-o.x,j+.5f-o.y};
            float l=(v.x*ad.y-v.y*ad.x)*inv,r=(v.y*ab.x-v.x*ab.y)*inv,q=1-l-r;
            if(l<-.0001f||r<-.0001f||q<-.0001f)continue;
            int id=j*p.w+i;
            float z=a.pos.z*q+b.pos.z*l+d.pos.z*r;
            if(z<depth[id])continue;
            depth[id]=z;
            p.img[id]=material(part,norm(a.n*q+b.n*l+d.n*r),a.uv*q+b.uv*l+d.uv*r,i*p.px,j*p.px);
        }
    }
    template<class F>void mesh(Part part,int nu,int nv,float first,float last,float bottom,float top,F fn){
        vector<Vertex> vertices((nu+1)*(nv+1));
        auto at=[&](int i,int j)->Vertex&{return vertices[std::clamp(i,0,nu)*(nv+1)+std::clamp(j,0,nv)];};
        for(int i=0;i<=nu;i++)for(int j=0;j<=nv;j++){
            float u=mix(first,last,float(i)/nu),v=mix(bottom,top,float(j)/nv);
            auto& e=at(i,j);
            e.uv={u,v};e.pos=fn(u,v)*p.s;
        }
        for(int i=0;i<=nu;i++)for(int j=0;j<=nv;j++){
            auto &vertex=at(i,j);
            V du=at(i+1,j).pos-at(i-1,j).pos,dv=at(i,j+1).pos-at(i,j-1).pos;
            vertex.n=norm(cross(dv,du));
            if(i&&j){
                triangle(at(i-1,j-1),at(i-1,j),vertex,part);
                triangle(at(i-1,j-1),vertex,at(i,j-1),part);
            }
        }
    }
    void eye(){
        P center=body(.231f,.158f).xy();
        float a=L*.0094f;
        if(center.x<-4*a||center.x>WIDTH+4*a||center.y>HEIGHT+4*a)return;
        float blink=ss(23.18f,23.34f,t)*ss(23.69f,23.4f,t);
        float close=1-blink*.98f;
        p.box(center.x-4*a,center.y-3*a,center.x+4*a,center.y+3*a,[&](V& col,float x,float y){
            P v=rot(P{x-center.x,y-center.y},-this->a.pitch)/a;
            float r=sqrtf(sq(v.x*.81f)+sq(v.y*1.23f)),g=field.n(x*.21f,y*.21f);
            float angle=atan2f(v.y,v.x);
            float skin=ss(3.04f,1.1f,r),wrinkle=sinf(18*r+cosf(angle*4)+.39f*g);
            col*=1-.46f*skin+skin*.16f*wrinkle;
            col+=rgb(0x84a9b8)*(bell((r-1.06f)*7)*(.28f-.17f*wrinkle)*clamp(v.y+.28f));
            float rt=sqrtf(sq(v.x*.875f)+sq((v.y-.049f)/(.64f*close)));
            if(rt<1){
                float ir=len(v-P{.066f,-.04f})*1.37f;
                float striation=field.n(angle*41,ir*5);
                V iris=fire*(clamp(.63f+.31f*striation+.11f*g)*(.41f+c.answer*2.22f)*ss(1.1f,.73f,ir));
                V ball=mix(rgb(0x030712),iris,ss(.38f,.6f,ir));
                ball+=rgb(0x9dd4e7)*(.36f*bell((v.y+.24f+v.x*.16f)*9)*ss(.92f,.54f,rt));
                ball+=V{1,.92f,.79f}*(2.97f*bell(len(v-P{.30f,-.26f})*27));
                col=mix(col,ball,ss(1,.88f,rt));
            }
        });
        p.glow(center,a*3,a*2,fire*(.018f+c.answer*.21f));
    }
    void run(){
        mesh(FLIPPER,96,15,0,1,-1,1,[&](float u,float v){return fin(u,v,-1);});
        mesh(DORSAL,56,8,0,1,0,1,[&](float u,float v){return dorsal(u,v);});
        for(int side:{-1,1})mesh(FLUKE,96,18,0,1,0,1,[&](float u,float v){return fluke(u,v,side);});
        mesh(BODY,280,68,0,.923f,-PI*.5f,PI*.5f,[&](float u,float v){return body(u,v);});
        mesh(FLIPPER,120,18,0,1,-1,1,[&](float u,float v){return fin(u,v,1);});
        eye();
        RNG r{11221};
        for(int j=0;j<1300;j++){
            float u=r(.031f,.90f),v=r(-1.48f,.95f);
            P o=body(u,v).xy();
            float size=r(.00021f,.00161f)*L;
            float z=sq(r())*ss(.31f,-1.18f,v);
            float band=ss(.38f,-.72f,v)*bell((v+.74f+.23f*sinf(24*u))*5);
            float wake=bell((u-.13f-.21f*(t-24))/.085f)*ss(23.8f,24.5f,t)*ss(29,27.5f,t);
            V col=mix(ice,fire,wake)*((z*.41f+band*.94f)*a.light*(.45f+wake*1.32f));
            p.disc(o,size,size*.74f,col,1,true);
            if(j%6==0&&size>.61f)p.glow(o,size*6,size*6,col*.41f);
        }
    }
};
void Plate::whale(Whale w,int){Humpback(*this,w).run();}
