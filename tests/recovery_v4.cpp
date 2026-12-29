#include "swimmer.h"
#include <cassert>
#include <limits>

// Deterministic native cache, including actual skinned triangles and subframes.
int main(int argc,char** argv){
    const char* path=argc>1?argv[1]:"local-assets/underwater_v4.bin";
    RecoveryV4::Clip c;
    assert(c.load(path)&&c.valid);
    const auto a=c.positions(c.transforms(0)),b=c.positions(c.transforms(3)),z=c.positions(c.transforms(6));
    const auto clamped=c.positions(c.transforms(20));
    float change=0,subframe=0;
    const auto mid=c.positions(c.transforms(3+1.f/120.f));
    for(unsigned i=0;i<c.count;i++){
        for(V p:{a[i],b[i],z[i],mid[i]})assert(std::isfinite(dot(p,p))&&dot(p,p)<256);
        assert(dot(z[i]-clamped[i],z[i]-clamped[i])==0);
        change+=dot(a[i]-b[i],a[i]-b[i]);subframe+=dot(b[i]-mid[i],b[i]-mid[i]);
    }
    assert(change/c.count>.1f&&subframe>0);
    V last;
    for(float t:{0.f,1.2f,2.8f,4.5f,5.99f}){
        Mesh body,arms;Builder wb(body),ab(arms);
        assert(c.draw(wb,t)&&c.draw(ab,t,true));
        assert(body.face.size()==c.triangles&&arms.face.size()>500&&arms.face.size()<body.face.size());
        for(auto& f:body.face)assert(std::isfinite(dot(f.a,f.a)));
        for(auto& f:arms.face)assert(std::isfinite(dot(f.a,f.a)));
        arms.build();
        // He watches his hands: an arm on either side of the picture, all through the shot.
        int seen=0,left=0;
        for(int y=0;y<80;y++)for(int x=0;x<160;x++){
            const V d=norm(V{(x-80.f)/93.f,(40.f-y)/93.f,-1});Hit h;
            if(arms.cast<false>({0,0,0},d,h))seen++,left+=x<80;
        }
        assert(left>150&&seen-left>150);
        printf("t=%.2f, body triangles %zu, arm triangles %zu, visible arm pixels %d, %d of them left\n",t,body.face.size(),arms.face.size(),seen,left);
    }
    // And his gaze goes over from one hand to the other without a jump.
    for(int k=0;k<=144;k++){
        Mesh arms;Builder b(arms);assert(c.draw(b,k/24.f,true));
        const V now=arms.face[0].a;if(k)assert(dot(now-last,now-last)<1);last=now;
    }
    // Malformed/missing files cannot be treated as valid clips.
    assert(!c.load("local-assets/no-such-recovery.bin")&&!c.valid);
    printf("Native 69-joint recovery: %.3f mean squared displacement, fractional movement %.3f\n",change/c.count,subframe);
}
