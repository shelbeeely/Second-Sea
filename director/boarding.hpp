#pragma once
// A passenger-only insert, evaluated at presentation time. No city traversal
// while the pressure door, shaft and projector obscure the exterior.
namespace city {
struct Boarding {
    J cues;
    vector<unsigned char> plate;
    int current=-1;
    void draw(double seconds, int w, int h, vector<unsigned char>& rgb) {
        const float t=seconds, gate=cues.at("gate"), shaft=cues.at("shaft"),
                    screen=cues.at("screen"), finish=cues.at("duration");
        int slide=0;
        float change=screen;
        for(auto &cue:cues.at("slides")){
            if(t<cue.get<float>())break;
            change=cue.get<float>();
            ++slide;
        }
        if(slide!=current){
            current=slide;
            plate.clear();
            std::ifstream file("local-assets/projector/"+std::to_string(slide)+".rgb",std::ios::binary);
            if(slide && file){
                plate.resize(960*540*3);
                file.read(reinterpret_cast<char*>(plate.data()),plate.size());
                require(file && file.peek()==EOF,"invalid 960x540 projector RGB24");
            }
        }
        const float flicker=.98f+.015f*sinf(t*43)+.005f*cosf(t*87);
        rgb.resize(w*h*3);
        #pragma omp parallel for
        for(int j=0;j<h;++j)for(int i=0;i<w;++i){
            float x=(2.f*i-w)/h,y=2.f*j/h-1.f;
            float a=fabsf(x),r=hypotf(x,y);
            V c{};
            if(t<gate){
                // Move through the brass door, past the lever, then turn around.
                float z=1.f-.61f*ss(0,2,t), u=x+.95f*sinf(PI*ss(2,gate,t));
                float arch=std::max(a,-y+.27f*x*x)*z;
                float beam=expf(-4*u*u-9*(y+.88f)*(y+.88f));
                float brass=powf(.5f+.5f*cosf(u*14),14);
                c=V{93,48,24}*(.7f+.36f*y+brass*.46f)+V{255,190,75}*beam;
                if(y>.54f-.22f*fabsf(u))c=V{91,22,14}*(1+.14f*cosf(38*u));
                if(fabsf(y+.37f)<.045f)c=V{192,124,51};
                if((fabsf(u)<.09f && y>0)||hypotf(u,y)<.16f)c=V{170,107,58}*(.8f+.35f*cosf(25*u));
                if(arch>.61f)c=V{151,89,40}*(.34f+.27f*cosf(69*arch));
                c=c*(1-.86f*ss(gate-.6f,gate,t));
            }else if(t<screen){
                float d=t-shaft,v=y+d*.55f;
                float seam=powf(.5f+.5f*cosf(v*21),12)+powf(.5f+.5f*cosf(x*23),12);
                float light=expf(-1.6f*r*r)*ss(-.6f,3,d);
                c=V{38,48,40}*(light*(.47f+.45f*seam));
                float mark=fabsf(a-.12f*std::max(0.f,5.6f-v));
                c=c+V{105,196,220}*(light*expf(-38*mark-1.4f*(v-5.4f)*(v-5.4f)));
                if(r>1.04f)c=V{24,17,10}*(.5f+.32f*cosf(r*58));
                if(y<1-2.2f*ss(gate,shaft,t))c=V{62,47,31}*(.55f+.38f*cosf(x*36));
                if(d>=0){
                    float noise=sinf(floorf(x*137)*37+floorf((y+d*1.3f)*131)*13);
                    c=c+V{140,165,175}*(expf(-7*x*x)*ss(.87f,1,noise)*(1-ss(1,7,d)));
                }
                c=c*(1-ss(screen-.36f,screen,t));
            }else{
                c=V{38,29,18};
                if(slide && !plate.empty()){
                    int px=int(480+270*x),py=int(270+270*y);
                    if(px>=0 && px<960 && py>=0 && py<540){
                        auto p=&plate[3*(py*960+px)];
                        c=V{float(p[0]),float(p[1]),float(p[2])};
                    }
                }else if(slide && a<1.05f && fabsf(y)<.74f){
                    // Original graphic leader for clean builds without private stills.
                    float tower=floorf(a*9);
                    float roof=-.53f+.105f*tower+.13f*cosf(tower*4+slide);
                    float ink=y>roof && y<.54f && a<.87f ? .18f : .92f;
                    if(r>.58f && r<.6f)ink=.27f;
                    if(y>roof+.06f && y<.51f && cosf(56*x)>.6f && cosf(55*y)>.2f)ink=.67f;
                    c=V{239,220,182}*(ink*(.9f+.1f*cosf(3*r)));
                }
                if(slide)c=c+V{190,174,148}*((1-ss(0,.15f,t-change))*expf(-r*r));
                c=c*(1-ss(finish-.25f,finish,t));
            }
            unsigned seed=unsigned(j*w+i)*2654435761u+unsigned(seconds*120)*2246822519u;
            seed=(seed^(seed>>16))*2246822519u;
            float grain=(int(seed>>24)-128)*.021f;
            c=c*(flicker/(1+.24f*r*r));
            auto byte=[&](float value){return (unsigned char)std::clamp(value+grain,0.f,255.f);};
            auto p=&rgb[3*(j*w+i)];
            p[0]=byte(c.x);p[1]=byte(c.y);p[2]=byte(c.z);
        }
    }
};
}
