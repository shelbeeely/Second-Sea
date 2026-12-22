#pragma once
#include "plate.h"
// The title is set in Federo (SIL OFL 1.1, see assets/fonts). Outlines come
// straight from the pinned TrueType file: no system fonts, no hinting engine,
// and a missing file or glyph is a hard error, never a substitution.
struct Font {
    vector<unsigned char> d;
    size_t cmap=0,loca=0,glyf=0,hmtx=0,kern=0;
    int metrics=0,glyphs=0;bool wide=false;
    float em=1000,cap=700;
    static constexpr const char* FILE_NAME="assets/fonts/Federo-Regular.ttf";
    int u8(size_t o)const{return o<d.size()?d[o]:0;}
    int u16(size_t o)const{return u8(o)<<8|u8(o+1);}
    int i16(size_t o)const{return int16_t(u16(o));}
    size_t u32(size_t o)const{return size_t(u16(o))<<16|u16(o+2);}
    [[noreturn]] static void fail(const char* why){fprintf(stderr,"%s: %s\n",FILE_NAME,why);std::exit(2);}
    Font(){
        d=readData<unsigned char>(FILE_NAME);
        size_t head=0,hhea=0,maxp=0,table=0;
        for(int i=0,n=u16(4);i<n;i++){
            size_t r=12+16*i,at=u32(r+8);std::string tag(d.begin()+r,d.begin()+r+4);
            if(tag=="head")head=at;else if(tag=="hhea")hhea=at;else if(tag=="maxp")maxp=at;
            else if(tag=="cmap")table=at;else if(tag=="loca")loca=at;else if(tag=="glyf")glyf=at;
            else if(tag=="hmtx")hmtx=at;else if(tag=="kern")kern=at;
        }
        if(!head||!hhea||!maxp||!table||!loca||!glyf||!hmtx)fail("missing table");
        em=u16(head+18);wide=u16(head+50);metrics=u16(hhea+34);glyphs=u16(maxp+4);
        for(int i=0,n=u16(table+2);i<n;i++){
            size_t at=table+u32(table+4+8*i+4);
            if(u16(table+4+8*i)==3&&u16(table+4+8*i+2)==1&&u16(at)==4)cmap=at;
        }
        if(!cmap)fail("no Unicode character map");
        cap=i16(offset(glyph('H'))+8);
    }
    int glyph(int ch)const{
        int n=u16(cmap+6);
        for(int i=0;i<n;i+=2){
            size_t end=cmap+14+i,start=end+n+2,delta=start+n,range=delta+n;
            if(ch>u16(end))continue;
            if(ch<u16(start))return 0;
            int r=u16(range);
            if(!r)return (ch+u16(delta))&0xffff;
            int g=u16(range+r+2*(ch-u16(start)));
            return g?(g+u16(delta))&0xffff:0;
        }
        return 0;
    }
    size_t offset(int g)const{return glyf+(wide?u32(loca+4*g):2*size_t(u16(loca+2*g)));}
    float advance(int g)const{return u16(hmtx+4*min(g,metrics-1));}
    float pair(int a,int b)const{
        if(!kern||u16(kern+2)==0)return 0;
        size_t t=kern+4;int lo=0,hi=u16(t+6)-1;size_t key=size_t(a)<<16|b;
        while(lo<=hi){
            int m=(lo+hi)/2;size_t e=t+14+6*m,k=u32(e);
            if(k==key)return i16(e+4);
            if(k<key)lo=m+1;else hi=m-1;
        }
        return 0;
    }
    // Flattened contours in font units, +y up.
    void outline(int g,vector<vector<P>>& out,P at={},int depth=0)const{
        if(offset(g)==offset(g+1)||depth>4)return;
        size_t o=offset(g);int n=i16(o);o+=10;
        if(n<0){
            for(int flags=32;flags&32;){
                flags=u16(o);int part=u16(o+2);o+=4;P by;
                if(flags&1){by={float(i16(o)),float(i16(o+2))};o+=4;}
                else{by={float(int8_t(u8(o))),float(int8_t(u8(o+1)))};o+=2;}
                if(flags&(8|64|128))fail("scaled composite glyphs are not supported");
                outline(part,out,at+by,depth+1);
            }
            return;
        }
        vector<int> end(n);for(int i=0;i<n;i++)end[i]=u16(o+2*i);
        o+=2*n;o+=2+u16(o);
        int count=n?end[n-1]+1:0;vector<int> flag;
        while(int(flag.size())<count){
            int f=u8(o++),k=f&8?u8(o++):0;
            for(int i=0;i<=k;i++)flag.push_back(f);
        }
        vector<P> pts(count);
        for(int axis=0;axis<2;axis++){
            int v=0,small=axis?4:2,same=axis?32:16;
            for(int i=0;i<count;i++){
                if(flag[i]&small){int s=u8(o++);v+=flag[i]&same?s:-s;}
                else if(!(flag[i]&same)){v+=i16(o);o+=2;}
                (axis?pts[i].y:pts[i].x)=v;
            }
        }
        for(int k=0,a=0;k<n;a=end[k++]+1){
            int m=end[k]-a+1;if(m<3)continue;
            auto on=[&](int i){return flag[a+(i%m)]&1;};
            auto p=[&](int i){return pts[a+(i%m)]+at;};
            vector<P> c;
            P pen=on(0)?p(0):on(m-1)?p(m-1):(p(0)+p(m-1))*.5f;c.push_back(pen);
            for(int i=on(0)?1:0;i<=m;i++){
                if(on(i)){pen=p(i);c.push_back(pen);continue;}
                if(i==m)break;
                P q=p(i),e=on(i+1)?p(i+1):(q+p(i+1))*.5f;
                for(int j=1;j<=12;j++){float t=j/12.f,u=1-t;c.push_back(pen*(u*u)+q*(2*u*t)+e*(t*t));}
                pen=e;
            }
            out.push_back(std::move(c));
        }
    }
};
inline const Font& federo(){static const Font f;return f;}

// Coverage mask for a line of text: exact in x, eight sub-scanlines in y,
// nonzero winding so overlapping contours stay solid.
struct Line {
    vector<vector<P>> shape;       // design pixels
    float width=0;
    Line(const std::string& text,P at,float cap,float track,bool centred=true){
        const Font& f=federo();float k=cap/f.cap,x=0;int last=0;
        for(char ch:text){
            int g=f.glyph((unsigned char)ch);
            if(!g)Font::fail("glyph missing from the title face");
            if(last)x+=f.pair(last,g)*k+track;
            vector<vector<P>> raw;f.outline(g,raw);
            for(auto& c:raw){for(P& p:c)p={x+p.x*k,-p.y*k};shape.push_back(c);}
            x+=f.advance(g)*k;last=g;
        }
        width=x;
        for(auto& c:shape)for(P& p:c)p=p+at-P{centred?width*.5f:0,0};
    }
    void fill(vector<float>& mask,int w,int h,float s,float gain=1)const{
        const int sub=8;struct Cross {float x;int dir;};
        vector<Cross> xs;float lo=1e9f,hi=-1e9f;
        for(auto& c:shape)for(P p:c){lo=min(lo,p.y*s);hi=max(hi,p.y*s);}
        for(int row=max(0,int(lo)*sub);row<min(h*sub,(int(hi)+1)*sub);row++){
            float y=(row+.5f)/sub/s;xs.clear();
            for(auto& c:shape){
                P a=c.back();
                for(P b:c){
                    if((a.y>y)!=(b.y>y))xs.push_back({(a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y))*s,b.y>a.y?1:-1});
                    a=b;
                }
            }
            std::sort(xs.begin(),xs.end(),[](Cross a,Cross b){return a.x<b.x;});
            int wind=0;
            for(size_t i=0;i+1<xs.size();i++){
                wind+=xs[i].dir;if(!wind)continue;
                float l=max(0.f,xs[i].x),r=min(float(w),xs[i+1].x);
                for(int q=int(l);q<r;q++)mask[(row/sub)*w+q]+=gain/sub*(min(r,q+1.f)-max(l,float(q)));
            }
        }
    }
};

// Moonlight comes down through the swell and, on the last note of the
// farewell, settles into the words. They lie beyond the whales, so she swims
// in front of them.
void Plate::lettering(){
    if(c.shot!=6||c.t<39.3f)return;
    const float cx=1262,base=520;
    vector<float> mask(size_t(w)*h);
    Line title("SECOND SEA",{cx,base},66,19),the("THE",{cx+7,base-92},21,17),note("AN UNOFFICIAL FAN FILM",{cx+4,base+55},20,8.4f);
    title.fill(mask,w,h,s);the.fill(mask,w,h,s);note.fill(mask,w,h,s,.86f);
    float half=title.width*.5f,gap=the.width*.5f+26;
    for(int side:{-1,1}){
        Line rule("-",{cx,0},1,0);rule.shape.clear();
        float a=cx+side*gap,b=cx+side*half,y=base-99.5f;
        rule.shape.push_back({{a,y-.8f},{b,y-.35f},{b,y+.35f},{a,y+.8f}});rule.fill(mask,w,h,s,.75f);
    }
    vector<V> soft(img.size());
    for(size_t i=0;i<soft.size();i++)soft[i]={mask[i],mask[i],mask[i]};
    Pyramid blur;blur.build(soft,w,h,s,7);
    const float moon=c.moon.x-20,settle=(c.t-39.62f)/1.35f;
    const float fall=ss(39.2f,39.9f,c.t)*ss(42.3f,40.6f,c.t);
    box(moon-420,c.line-10,moon+420,HEIGHT,[&](V& p,float x,float y){
        float r=shafts(x,y,{moon,c.line-520},c.t,1.4f);
        p+=V{.12f,.24f,.28f}*(fall*r*bell((x-moon)/230)*ss(c.line+430,c.line,y)*ss(c.line,c.line+14,y));
    });
    box(cx-half-190,base-190,cx+half+190,base+130,[&](V& p,float x,float y){
        float n=.5f+.5f*field.n(x*.016f-c.t*.5f,y*.026f+c.t*.3f)+.3f*field.n(x*.06f,y*.06f-c.t);
        float lace=net({x*.0105f+c.t*.06f,y*.0165f-c.t*.05f});
        float d=settle*1.75f-.75f*abs(x-moon)/760-.42f*n+.35f*lace*ss(1.2f,.1f,settle),on=ss(0,.42f,d);if(on<=0)return;
        // The letters stop swaying as the light calms.
        float stir=ss(1.0f,.25f,d);
        P q={x+stir*5*field.n(x*.031f+c.t*1.3f,y*.05f),y+stir*6*field.n(x*.027f+9,y*.045f-c.t*1.1f)};
        float m=blur.tap(0,q.x,q.y).x,halo=blur.at(q.x,q.y,24).x,wide=blur.at(q.x,q.y,70).x;
        p*=1-.62f*on*clamp(halo*1.9f+wide*1.2f);
        float up=blur.at(q.x,q.y-1.5f,2).x-blur.at(q.x,q.y+1.5f,2).x;
        float v=clamp((base-y)/70);
        V gold=mix(V{.60f,.40f,.19f},V{1.04f,.83f,.54f},.25f+.75f*v)*(1+.55f*clamp(-up*2.2f,-.8f,1));
        gold=gold*(.90f+.24f*net({x*.0085f+c.t*.05f,y*.013f}));
        float cold=ss(1.05f,.20f,d),edge=cold*on;gold=mix(gold,V{.62f,.92f,1.0f}*(.7f+1.1f*lace),cold);
        p=mix(p,gold*(1+.9f*edge),clamp(m)*on);
        p+=mix(V{.60f,.36f,.13f},V{.20f,.42f,.48f},cold)*(on*(.085f*halo+.075f*wide)*(1+1.1f*edge));
    });
}
