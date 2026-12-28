#pragma once
namespace city {
// Local clock starts after the final dark frame. It excludes the loading card.
struct Ascent {
    double start=0, duration=0;
    float begin=0, settle=0, height=0;
    V from{},to{},aim{};
    void configure(const J &a,double last) {
        start=ceil(last*FPS)/FPS;
        duration=a.at("seconds").get<int>();
        begin=a.at("rise"); settle=a.at("settle"); height=a.at("height");
        from=vec(a.at("wideFrom")); to=vec(a.at("wideTo")); aim=vec(a.at("wideAim"));
        require(a.at("seconds").is_number_integer() && duration>0 && duration<=60 &&
                begin>=0 && begin<settle && settle<=duration && height>0 && height<=50,
                "invalid station ascent");
    }
    bool active(double t) const { return duration && t>=start; }
    // The film goes out with its last chord, and the last picture of it is black.
    float fade(double t) const { return ss(duration-1./FPS,duration-1.4f,t-start); }
    float progress(double t) const { return ss(begin,settle,t-start); }

    // Simplified view through the wet glass. Project the landing floor
    // separately from the lamp wall so it recedes towards the rear doorway.
    void draw(double time,int w,int h,vector<unsigned char>& rgb,bool port,float aspect) const {
        float t=time-start, u=progress(time), light=ss(0,1,t);
        float water=1-ss(.57f,.94f,u);
        rgb.resize(w*h*3);
        #pragma omp parallel for
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            float x=(2.f*i-w)/h,y=2.f*j/h-1;
            float wave=.012f*sinf(43*y+4*t+3*sinf(8*x+t))+.006f*cosf(91*y-6*t);
            x+=wave*(.2f+water);
            y+=.006f*sinf(35*x+3*t)*(water+.3f);
            float a=abs(x),v=y+3.45f*(1-u),r=x*x+y*y;
            float patina=.78f+.11f*sinf(19*x+6*sinf(11*v))+.08f*cosf(35*v+8*sinf(17*x));
            V c=V{12,31,33}*patina;
            if(v<1.85f){
                c=V{48,77,70}*patina;
                if(abs(v-1.76f)<.055f || abs(v-.64f)<.065f)c=V{89,72,45}*patina;
                if(a>.86f)c=c*.28f;
                float d=hypotf(a-.33f,v-1.16f);
                c=c+V{170,133,62}*(.032f/(.032f+d*d));
                if(d<.143f)c=d>.112f?V{64,52,29}:V{255,235,168};
                if(abs(v-1.16f)<.018f && d<.16f)c=c*.28f;
            }
            if(v<.58f){
                c=V{23,22,20}*patina;
                if(a<.19f && v>-.94f)c=V{58,129,123}*(.92f+.07f*cosf(35*v));
                if(abs(a-.215f)<.022f)c=V{90,77,44};
                if(v>-.18f){
                    float z=1/(v+.42f), p=x*z;
                    float radius=hypotf(p,(z-1.3f)*.85f);
                    float pool=expf(-.8f*p*p-.21f*(z-1.6f)*(z-1.6f));
                    c=V{177,123,78}*(patina*(.14f+pool));
                    if(abs(radius-.42f)<.035f || abs(radius-.52f)<.016f)c=V{209,170,105};
                    if(radius<.39f)c=c*.47f;
                    if(abs(sinf(8*p))<.025f || abs(sinf(8*z))<.024f)c=c*.48f;
                }
                // Paired swept bronze balustrades.
                float rail=.4f+.47f*ss(-.36f,.56f,v);
                if(a>rail && v>-.48f && a<rail+.37f){
                    c=V{66,56,39}*(.5f+.44f*cosf(53*(a-rail)));
                    if(a-rail<.024f)c=V{182,148,87};
                }
                if(a>1.15f)c=c*.3f;
            }
            if(a>1.32f)c=V{39,33,28}*(.6f+.36f*cosf(42*a));
            c=mix(c,V{11,29,33},water*(.26f+.59f*ss(1.8f,3.1f,v)));
            float mask=port?ss(1.03f,.98f,hypotf(x*h/w*aspect,y*.74f)):1;
            c=c*(fade(time)*light*mask*(.99f+.01f*sinf(17*t))/(1+.36f*r));
            auto byte=[](float f){return (unsigned char)std::clamp(f,0.f,255.f);};
            auto p=&rgb[3*(j*w+i)];
            p[0]=byte(c.x); p[1]=byte(c.y); p[2]=byte(c.z);
        }
    }
};
}
