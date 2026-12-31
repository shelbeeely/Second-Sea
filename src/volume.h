#pragma once
#include "storm.h"

template<class T> vector<T> readData(std::string path, int count=0){
    FILE *file=fopen(path.c_str(),"rb");
    if(!file){perror(path.c_str());std::exit(2);}
    fseek(file,0,SEEK_END);
    size_t n=ftell(file)/sizeof(T);
    rewind(file);
    vector<T> out(n);
    if(!n||(count&&n!=size_t(count))||fread(out.data(),sizeof(T),n,file)!=n){
        fprintf(stderr,"Bad solver cache %s\n",path.c_str());std::exit(2);
    }
    fclose(file);return out;
}

// The storm over the lighthouse as it is: air with water in it, in metres from the tower, x east, y up from the sea, z south.
// Every camera looks into the same air. A closed, dark deck hangs at some 640 metres, with torn scud under it. North of the tower
// it has an edge, and past that one sees far, to the pale heads of the clouds that feed it: the light behind the tower in the
// owner's painting. Looked at beside two photographs of storms at sea by night (REF-31).
struct Cloud {
    static constexpr int N=128,M=64;                 // two blocks of noise that repeat: billows, and what frays them
    vector<float> data;
    static uint32_t id(int x,int y,int z,int n,uint32_t s){auto w=[n](int a){return uint32_t((a%n+n)%n);};return hash32(w(x)*73856093u^w(y)*19349663u^w(z)*83492791u^s);}
    static float perlin(V p,int n,uint32_t s){
        const int i=floorf(p.x),j=floorf(p.y),k=floorf(p.z);const float x=p.x-i,y=p.y-j,z=p.z-k;
        auto g=[&](int a,int b,int c){const uint32_t h=id(i+a,j+b,k+c,n,s);const float u=2*rnd(h)-1,f=TAU*rnd(h+1),r=sqrtf(1-u*u);return r*cosf(f)*(x-a)+u*(y-b)+r*sinf(f)*(z-c);};
        const float u=x*x*x*(x*(x*6-15)+10),v=y*y*y*(y*(y*6-15)+10),w=z*z*z*(z*(z*6-15)+10);
        return mix(mix(mix(g(0,0,0),g(1,0,0),u),mix(g(0,1,0),g(1,1,0),u),v),mix(mix(g(0,0,1),g(1,0,1),u),mix(g(0,1,1),g(1,1,1),u),v),w)*1.5f;
    }
    static float cells(V p,int n,uint32_t s){                                       // 1 in the middle of a round lump, 0 between them
        const int i=floorf(p.x),j=floorf(p.y),k=floorf(p.z);float best=9;
        for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)for(int c=-1;c<=1;c++){const uint32_t h=id(i+a,j+b,k+c,n,s);const V q=V{i+a+rnd(h),j+b+rnd(h+1),k+c+rnd(h+2)}-p;best=min(best,dot(q,q));}
        return clamp(1-sqrtf(best));
    }
    void bake(const char* path){
        data.assign(N*N*N+M*M*M,0);
        #pragma omp parallel for schedule(dynamic)
        for(int k=0;k<N;k++)for(int j=0;j<N;j++)for(int i=0;i<N;i++){
            const V p=V{float(i),float(j),float(k)}/float(N);
            const float a=.57f*perlin(p*4,4,1)+.29f*perlin(p*8,8,2)+.14f*perlin(p*16,16,3),b=.60f*cells(p*5,5,4)+.27f*cells(p*11,11,5)+.13f*cells(p*23,23,6);
            data[(k*N+j)*N+i]=clamp(.5f+.75f*a+.9f*(b-.52f));
        }
        #pragma omp parallel for schedule(dynamic)
        for(int k=0;k<M;k++)for(int j=0;j<M;j++)for(int i=0;i<M;i++){
            const V p=V{float(i),float(j),float(k)}/float(M);
            data[N*N*N+(k*M+j)*M+i]=.55f*cells(p*5,5,7)+.30f*cells(p*10,10,8)+.15f*cells(p*20,20,9);
        }
        FILE *file=fopen(path,"wb");
        if(!file||fwrite(data.data(),sizeof(float),data.size(),file)!=data.size()){perror(path);exit(2);}
        fclose(file);
    }
    void load(const std::string& cache){if(data.empty())data=readData<float>(cache+"/sky.bin",N*N*N+M*M*M);}
    static float tap(const float* d,int n,V p){                                     // p in blocks
        p=p*float(n);const int i=int(floorf(p.x)),j=int(floorf(p.y)),k=int(floorf(p.z));const float x=p.x-i,y=p.y-j,z=p.z-k;const int m=n-1;
        const int i0=i&m,i1=(i+1)&m,j0=(j&m)*n,j1=((j+1)&m)*n,k0=(k&m)*n*n,k1=((k+1)&m)*n*n;
        return mix(mix(mix(d[k0+j0+i0],d[k0+j0+i1],x),mix(d[k0+j1+i0],d[k0+j1+i1],x),y),mix(mix(d[k1+j0+i0],d[k1+j0+i1],x),mix(d[k1+j1+i0],d[k1+j1+i1],x),y),z);
    }
    float billow(V p)const{return tap(data.data(),N,p);}
    float fray(V p)const{return tap(data.data()+N*N*N,M,p);}
    static constexpr float LOW=230,HIGH=4600,FAR=26000;
    static constexpr P WIND{-13,9};                                                 // metres a second
    static P blown(float t){return {WIND.x*(t+280),WIND.y*(t+280)};}                 // under way so long already that the moon shows now and then
    static float yaw(V d){return atan2f(-d.x,-d.z);}
    static float open(float x,float z){                                             // where the deck has its edge: north of the tower the sky is open, and one sees far
        const float r=sqrtf(x*x+z*z)+1,yaw=atan2f(-x,-z)-.12f;return ss(1700,2700,r)*ss(1.05f,.45f,fabsf(yaw));
    }
    static float over(float v,float lo){return v>lo?min(1.f,(v-lo)/(1-lo)):0;}         // what is left of v over lo
    // How much cloud there is at a place: 1 is as thick as it gets.
    float at(V p,float t,bool fine)const{
        if(p.y<LOW||p.y>HIGH)return 0;
        const P by=blown(t);const V q{p.x-by.x,p.y,p.z-by.y};const float gap=open(p.x,p.z),r=sqrtf(p.x*p.x+p.z*p.z);
        const float map=billow({q.x/14000+.3f,.37f,q.z/14000+.1f}),lump=billow({q.x/5200,.81f,q.z/5200});
        // What frays the edges: lumps on lumps, in three sizes, that well up.
        auto torn=[&](float d,float s,float most){const float k=3.7f/s,g=13.f/s,e=fray({q.x/s,(q.y-3*t)/s,q.z/s}),f=fray({q.x*k,(q.y-5*t)*k,q.z*k}),h=fray({q.x*g,(q.y-6*t)*g,q.z*g});return min(1.f,2.4f*over(d,clamp((1.02f-.62f*e-.52f*f-.36f*h)*most)));};
        float d=0;
        if(gap<.95f){   // The deck.
            const float sag=billow({q.x/2300,.21f,q.z/2300}),base=640+420*(lump-.5f)+260*(sag-.5f),top=1700+900*map,want=.88f+.24f*map-1.15f*gap,up=(p.y-base)/(top-base);
            if(up>0&&up<1&&want>0){
                d=over(billow({q.x/3100,q.y/2600,q.z/3100})*ss(0,.12f,up)*ss(1,.45f,up),1-min(.97f,want));
                if(d>0&&fine)d=torn(d,900,.80f);
            }
        }
        if(const float away=gap*ss(4200,6500,r);away>0){   // Beyond its edge stand the great heads of the clouds that feed it.
            const float base=560+300*(lump-.5f),high=ss(.30f,.75f,billow({q.x/13000+.7f,.52f,q.z/13000})),top=1900+2900*high,up=(p.y-base)/(top-base);
            if(up>0&&up<1){
                float e=over(billow({q.x/7600,q.y/6400,q.z/7600+.4f})*ss(0,.06f,up)*ss(1,.55f,up),1-away*(.50f+.42f*high));
                if(e>0&&fine)e=torn(e,2900,.85f);
                d=max(d,e);
            }
        }
        if(p.y<800){   // Scud under it: torn, and leaning with the wind.
            const float lean=(p.y-LOW)*1.1f;const V s{q.x+.82f*lean,q.y,q.z-.57f*lean};const float up=(p.y-LOW)/(800-LOW);
            const float n=billow({s.x/2700+.5f,s.y/1500,s.z/2700}),want=.56f+.50f*(lump-.5f)-.6f*gap-.5f*ss(3000,8000,r);
            float e=over(n*ss(0,.45f,up)*ss(1,.7f,up),1-want);
            if(e>0){if(fine)e=torn(e,560,1.15f);d=max(d,.5f*e);}
        }
        // Along the way to the moon it is thinner now and then, and the moon shows.
        if(d>0&&r>1200){const float side=(yaw(p)-MOON_YAW)*r/(400+.12f*r),off=(p.y-MOON_UP*r)/(300+.045f*r),here=bell(side)*bell(off);if(here>.05f)d*=1-ss(.34f,.62f,here+1.5f*(billow({q.x/5200+.2f,q.y/2300,q.z/5200})-.5f))*ss(.80f,.58f,veiled(t));}
        return d;
    }
    // Rain hangs under it in curtains that the wind draws out.
    float rain(V p,float t)const{
        const float lean=(700-p.y)*.55f;const P by=blown(t);const V q{p.x-by.x+.82f*lean,0,p.z-by.y-.57f*lean};
        const float wide=billow({q.x/6200,.13f,q.z/6200}),thin=billow({q.x/1300,.66f,q.z/1300});return ss(.45f,.85f,wide)*(.35f+1.3f*ss(.3f,.8f,thin))*ss(1000,600,p.y);
    }
    V heaven(V d)const{const float yaw=atan2f(-d.x,-d.z)-.12f;return mix(V{.040f,.080f,.100f}*(.35f+1.1f*bell(yaw/.7f)),V{.004f,.012f,.020f},ss(0,.42f,d.y));}      // the clear night behind it all
    struct Flash {V a,b,light;};                                                    // a bolt: where it leaves the cloud, and where it strikes
    struct Look {V light;float through;};
    // The moon, and where its light comes from inside the cloud: from higher up, for much of it has been thrown about on the way.
    V moon=moonwards(),from=norm(moon+V{0,.29f,0}),shines=V{.48f,.84f,1.04f}*4.4f,dome=V{.026f,.072f,.086f}*.5f,sea=V{.004f,.010f,.013f};
    static constexpr float THICK=.060f,WET=1/4200.f,AIR=1/11000.f;                  // how much a metre of cloud, of rain and of wet air hides
    static float lobe(float c,float g){return (1-g*g)/powf(1+g*g-2*g*c,1.5f)*.25f/PI;}
    // How much of what stands `far` metres off that way gets through.
    float clear(V eye,V d,float far,float t)const{
        float thick=0;const float first=d.y>0?max(20.f,(LOW-eye.y)/d.y):far,step=max(20.f,(far-first)/24);
        for(float s=first+.5f*step;s<far;s+=step){const V p=eye+d*s;thick+=step*(THICK*at(p,t,true)+AIR+WET*rain(p,t));}
        return expf(-thick);
    }
    Look look(V eye,V d,float t,const vector<Flash>& bolts,float dots)const{
        V sum;float through=1;const float c=dot(d,moon);
        const float ahead[3]={.75f*lobe(c,.58f)+.25f*lobe(c,-.2f),.75f*lobe(c,.34f)+.25f*lobe(c,-.1f),lobe(c,.1f)};
        auto thick=[&](V p,V way,std::initializer_list<float> far){float sum=0,was=0;for(float f:far){sum+=(f-was)*at(p+way*(.5f*(f+was)),t,false);was=f;}return sum*THICK;};
        auto flash=[&](V p,bool deep){V all;for(const auto& b:bolts)for(int k=0;k<2;k++){const V s=mix(b.a,b.b,.12f+.5f*k),w=s-p;const float r=sqrtf(dot(w,w)),tau=deep?thick(p,w/r,{min(150.f,.3f*r),min(700.f,.8f*r)}):0;all+=b.light*((k?.35f:.65f)*(.7f/(1+.25f*tau)+.3f*expf(-.4f*tau))*1e6f/(r*r+160000));}return all;};
        const V fog=V{.050f,.112f,.138f};
        float s=0;const float end=d.y>0?min(FAR,(HIGH-eye.y)/d.y):FAR;const float first=d.y>0?(LOW-eye.y)/d.y:FAR;
        bool in=false;s=20;
        while(s<end&&through>.012f){
            const bool under=s<first;float go=under?min(max(60.f,.12f*s),first-s+1):clamp(.014f*s,16.f,240.f)*(in?1.f:1.7f);
            const V p=eye+d*(s+go*dots);
            const float gap=open(p.x,p.z);
            // Wet air and rain first: they take a little and give back a little.
            const float w=rain(p,t),mist=AIR*expf(-p.y/900)+WET*w,part=1-expf(-mist*go);
            V back=fog*(.03f+2.5f*gap*ss(1800,6000,s))+shines*(.10f*ahead[1]*gap);if(!bolts.empty())back+=flash(p,false)*.7f;
            sum+=back*(through*part);through*=1-part;
            if(!under){
                const float a=at(p,t,true);
                if(a>.002f){
                    if(!in){in=true;continue;}
                    const float tm=thick(p,from,{60,260,900,2200}),up=thick(p,{0,1,0},{90,400,1300}),down=ss(0,500,p.y-500);
                    V light=shines*mix(.22f,1.f,ss(600,1700,p.y))*(.16f*expf(-tm)*ahead[0]+.36f*expf(-.20f*tm)*ahead[1]+.22f*expf(-.08f*tm)*ahead[2])+dome*(1/(1+.25f*up))*.8f+sea*(1.2f-down)+V{.090f,.188f,.238f}*(gap*(.45f*ss(4200,6500,sqrtf(p.x*p.x+p.z*p.z))+.55f*ss(800,2600,p.y))/(1+.05f*up));
                    if(!bolts.empty())light+=flash(p,true);
                    const float hide=1-expf(-THICK*a*go);sum+=light*(through*hide);through*=1-hide;in=true;
                }else in=false;
            }
            s+=go;
        }
        return {sum,through};
    }
};
inline Cloud cloud;
