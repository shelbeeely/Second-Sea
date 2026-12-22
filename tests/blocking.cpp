#include "cetacean.h"
#include <cassert>
#include <limits>
// Geometric guard for the shot where the calf used to intersect the adult.
// This checks projected points, not a claim about every triangle or occluder.
int main(){
    float nearest=std::numeric_limits<float>::infinity();
    int closest=-1;
    for(int f=0;f<COUNT;f++){
        Cut cut(f);
        assert(cut.u>=0 && cut.u<1 && cut.power>=0);
        assert(cut.whales.size()==size_t(f<360?0:f<684?1:2));
        if(f<684)continue;
        Plate plate(f,320,"build/cache");
        Humpback adult(plate,cut.whales[0]),calf(plate,cut.whales[1]);
        vector<P> edges;
        for(int j=0;j<=40;j++)for(int side:{-1,1})for(float e:{0.f,1.f}){
            edges.push_back(adult.fluke(j/40.f,e,side).xy());
            edges.push_back(adult.fin(j/40.f,2*e-1,side).xy());
        }
        for(int j=0;j<=50;j++)for(int m:{-1,0,1}){
            P point=calf.body(j/54.f,1.57f*m).xy();
            assert(std::isfinite(point.x)&&std::isfinite(point.y));
            for(P edge:edges){
                float dist=len(edge-point);
                if(dist<nearest){nearest=dist;closest=f;}
            }
        }
    }
    printf("Closest sampled fin-to-calf distance is %.2f design pixels at frame %d.\n",nearest,closest);
    return nearest<18.f?1:0;
}
