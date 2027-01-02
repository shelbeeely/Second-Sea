#pragma once
#include "core.h"
// Real lenses, surface by surface, as their designers published them, and what light does on its way through one to the film.
// Nothing here is made up to look like a lens: softness, the shape of a highlight, darker corners, curved lines and colour at the
// edges all come out of the radii, the glass and the brass. Sources: docs/ASSET_REGISTER.md.
struct Glass {
    struct Face {float r,gap,n,abbe,wide,bend[7]={};bool meets(V& p,V d,float at,V& n)const;};       // radius of the surface (0: flat), way to the next, the glass behind it and its Abbe number, its width; n 0 is the stop. mm. bend: if it is no ball, its cone and what is added with the 4th, 6th... power of the height
    const char* name;vector<Face> faces;float half;               // half: how far off its axis it was made to see, in degrees
    // Tronnier's double Gauss of six elements, f/2, 100 mm. US patent 2,673,491; Smith, Modern Lens Design, p. 312, as Kolb, Mitchell and
    // Hanrahan print it (SIGGRAPH 1995, figure 1).
    static const Glass& normal(){static const Glass g{"Tronnier f/2",{{58.950f,7.520f,1.670f,47.1f,50.4f},{169.660f,.240f,1,0,50.4f},{38.550f,8.050f,1.670f,47.1f,46.f},{81.540f,6.550f,1.699f,30.1f,46.f},
        {25.500f,11.410f,1,0,36.f},{0,9.f,0,0,34.2f},{-28.990f,2.360f,1.603f,38.f,34.f},{81.540f,12.130f,1.658f,57.3f,40.f},{-40.770f,.380f,1,0,40.f},{874.130f,6.440f,1.717f,48.f,40.f},{-79.460f,72.228f,1,0,40.f}},22};return g;}
    // Nakamura's wide angle, f/2.8, sees 38 degrees off its axis; 22 mm. Smith, Modern Lens Design, p. 360, from the course files of the
    // University of Texas, which leave out the dispersion: of the
    // glasses with these indices these are the ones with which it corrects colour, seven times better than with any first guess.
    static const Glass& wide(){static const Glass g{"Nakamura f/2.8",{{35.98738f,1.21638f,1.540f,47.2f,23.716f},{11.69718f,9.9957f,1,0,17.996f},{13.08714f,5.12622f,1.772f,49.6f,12.364f},{-22.63294f,1.76924f,1.617f,36.6f,9.812f},
        {71.05802f,.8184f,1,0,9.152f},{0,2.27766f,0,0,8.756f},{-9.58584f,2.43254f,1.617f,62.8f,8.184f},{-11.28864f,.11506f,1,0,9.152f},{-166.7765f,3.09606f,1.713f,53.8f,10.648f},
        {-7.5911f,1.32682f,1.805f,25.4f,11.44f},{-16.7662f,3.98068f,1,0,12.276f},{-7.70286f,1.21638f,1.617f,62.8f,13.42f},{-11.97328f,0,1,0,17.996f}},38};return g;}
    // Mueller's fisheye, f/4, sees 78 degrees off its axis; 10 mm. The same book, p. 164, by the same files, and the glasses found the same way.
    static const Glass& fish(){static const Glass g{"Mueller fisheye f/4",{{30.2249f,.8335f,1.62f,60.3f,30.34f},{11.3931f,7.4136f,1,0,20.68f},{75.2019f,1.0654f,1.639f,55.4f,17.8f},{8.3349f,11.1549f,1,0,13.42f},
        {9.5882f,2.0054f,1.654f,33.7f,9.02f},{43.8677f,5.3895f,1,0,8.14f},{0,1.4163f,0,0,6.08f},{29.4541f,2.1934f,1.517f,64.2f,5.96f},{-5.2265f,.9714f,1.805f,25.4f,5.84f},{-14.2884f,.0627f,1,0,5.96f},
        {-22.3726f,.94f,1.673f,47.2f,5.96f},{-15.0404f,0,1,0,6.52f}},78};return g;}
    // Brendel's triplet for Agfa, f/2.8, sees 22.5 degrees off its axis; 100 mm. US patent 2,731,884, table 2, filed in Germany in April 1953. It
    // gives neither the stop nor the brass: those are ours, the stop close behind the middle lens and the brass so that it is f/2.8 and no more.
    static const Glass& triplet(){static const Glass g{"Brendel f/2.8",{{44.435f,6.221f,1.71300f,53.9f,37.f},{1549.477f,11.902f,1,0,36.f},{-56.553f,1.691f,1.69895f,30.1f,29.f},{45.444f,2.f,1,0,28.f},
        {0,8.52f,0,0,26.9f},{323.175f,6.213f,1.74400f,44.7f,32.f},{-45.346f,0,1,0,32.f}},22.5f};return g;}
    // Schneider's Cine-Xenon f/1.4 for 16 mm cameras, 25 mm. US patent 3,005,379, example 1, as the Optical Bench of photonstophotos.net has it.
    static const Glass& cine(){static const Glass g{"Cine-Xenon f/1.4",{{18.498f,4.56f,1.6779f,55.5f,19.f},{-114.225f,.753f,1.6889f,31.2f,19.f},{74.188f,.08f,1,0,16.5f},{9.595f,2.735f,1.6770f,47.2f,15.82f},{15.13f,1.123f,1.6166f,36.6f,15.82f},
        {6.333f,3.453f,1,0,10.74f},{0,2.35f,0,0,10.462f},{-8.673f,.903f,1.6727f,32.2f,10.38f},{31.553f,3.858f,1.6583f,57.3f,13.06f},{-12.385f,.08f,1,0,13.06f},{53.605f,2.375f,1.7440f,44.9f,13.09f},{-21.303f,0,1,0,13.09f}},14};return g;}
    // The one that is made for so wide a picture. Both of the first two see five degrees more than they were made for, darker.
    static const Glass& seeing(float tangent){for(const Glass* g:{&normal(),&wide()})if(tangent<=tanf((g->half+5.2f)*PI/180))return *g;return fish();}
    // The index for a colour: 0 red, 1 green, 2 blue, by Cauchy's two terms from the index at the d line and the Abbe number.
    static float index(const Face& f,int colour){
        if(f.abbe<=0)return 1;
        constexpr float WAVE[]={.6105f,.5461f,.4500f},D=.5876f,F=.4861f,C=.6563f;const float b=(f.n-1)/f.abbe/(1/(F*F)-1/(C*C));return f.n+b*(1/sq(WAVE[colour])-1/(D*D));}
    // From a point before the lens (z < 0 is before its first surface) along `d`. The stop is `open` of its full width. 0: the brass or a
    // blade took it, and `p` and `d` are where it would have gone; -1: it finds no way through at all. `mid`: where it crossed the stop.
    int through(V& p,V& d,int colour,float open,V* mid=nullptr,int blades=0)const{
        float at=0,from=1;int free=1;
        for(const Face& f:faces){
            if(f.n==0){p+=d*((at-p.z)/d.z);if(mid)*mid=p;const float r=.5f*f.wide*open;float reach=r;
                // The blades of the iris are curved: less than a polygon, more than a ring.
                if(blades&&open<.98f){const float s=TAU/blades,a=atan2f(p.y,p.x)+.3f,k=a-s*floorf(a/s)-.5f*s;reach=mix(r*cosf(.5f*s)/cosf(k),r,.35f);}
                if(sq(p.x)+sq(p.y)>reach*reach)free=0;
                at+=f.gap;continue;}
            if(f.r==0||f.bend[0]!=0||f.bend[1]!=0){V n;if(!f.meets(p,d,at,n))return -1;if(sq(p.x)+sq(p.y)>sq(.5f*f.wide))free=0;if(dot(n,d)>0)n=n*-1;
                const float to=index(f,colour),k=from/to,c=-dot(n,d),s=1-k*k*(1-c*c);if(s<0)return -1;d=norm(d*k+n*(k*c-sqrtf(s)));from=to;at+=f.gap;continue;}
            const V o=p-V{0,0,at+f.r};const float b=dot(o,d),e=b*b-dot(o,o)+f.r*f.r;if(e<0)return -1;
            p+=d*(f.r>0?-b-sqrtf(e):-b+sqrtf(e));if(sq(p.x)+sq(p.y)>sq(.5f*f.wide))free=0;
            V n=(p-V{0,0,at+f.r})/f.r;if(dot(n,d)>0)n=n*-1;const float to=index(f,colour),k=from/to,c=-dot(n,d),s=1-k*k*(1-c*c);if(s<0)return -1;
            d=norm(d*k+n*(k*c-sqrtf(s)));from=to;at+=f.gap;
        }
        return free;}
    float stopWide()const{for(const Face& f:faces)if(f.n==0)return f.wide;return 0;}
    // How fast it is, wide open.
    float fastest()const{V p{0,.1f,-10},d{0,0,1},m;through(p,d,1,1,&m);return focus().length/(.1f*stopWide()/m.y);}
    float length()const{float l=0;for(size_t i=0;i+1<faces.size();i++)l+=faces[i].gap;return l;}
    // Where a ray from infinity near the axis comes together, and how long the focal length is.
    struct Focus {float back,length;};
    Focus focus(int colour=1)const{V p{.5f,0,-10},d{0,0,1};through(p,d,colour,1);const float t=-p.x/d.x;return{p.z+d.z*t,-.5f/(d.x/d.z)};}
};
// Where a ray meets a face that is flat or no ball, and how the face stands there: from the plane at its top, by Newton.
inline bool Glass::Face::meets(V& p,V d,float at,V& n)const{
    p+=d*((at-p.z)/d.z);const float c=r?1/r:0;
    for(int again=0;;again++){
        const float q=sq(p.x)+sq(p.y),in=1-(1+bend[0])*c*c*q;if(in<=0)return false;const float root=sqrtf(in);
        float more=0,slope=0;for(int k=6;k>0;k--){more=more*q+bend[k];slope=slope*q+(k+1)*bend[k];}                // the added powers, and how they grow with the square of the height
        const float high=c*q/(1+root)+more*q*q,grows=c/(2*root)+slope*q;n=norm(V{-2*p.x*grows,-2*p.y*grows,1});
        if(again==8)return true;
        p+=d*((at+high-p.z)/(d.z-2*grows*(p.x*d.x+p.y*d.y)));}}

