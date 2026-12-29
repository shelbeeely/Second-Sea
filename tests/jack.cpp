#include "jack.h"
#include <cassert>
#include <limits>

// Deterministic native cache, including actual skinned triangles and subframes.
int main(int argc,char** argv){
    const char* path=argc>1?argv[1]:"local-assets/jack.bin";
    Jack::Rig c;
    assert(c.load(path)&&c.valid);
    const auto a=c.positions(c.transforms(Jack::Motion::Recovery,0)),b=c.positions(c.transforms(Jack::Motion::Recovery,3)),z=c.positions(c.transforms(Jack::Motion::Recovery,6));
    const auto clamped=c.positions(c.transforms(Jack::Motion::Recovery,20));
    float change=0,subframe=0;
    const auto mid=c.positions(c.transforms(Jack::Motion::Recovery,3+1.f/120.f));
    for(unsigned i=0;i<c.count;i++){
        for(V p:{a[i],b[i],z[i],mid[i]})assert(std::isfinite(dot(p,p))&&dot(p,p)<256);
        assert(dot(z[i]-clamped[i],z[i]-clamped[i])==0);
        change+=dot(a[i]-b[i],a[i]-b[i]);subframe+=dot(b[i]-mid[i],b[i]-mid[i]);
    }
    assert(change/c.count>.1f&&subframe>0);
    for(float t:{0.f,1.2f,2.8f,4.5f,5.99f}){
        Mesh body,arms;Builder wb(body),ab(arms);
        c.draw(wb,Jack::Motion::Recovery,t);c.eye(ab,Jack::Motion::Recovery,t);c.draw(ab,Jack::Motion::Recovery,t,Jack::View::Arms);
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
    V last;
    for(int k=0;k<=144;k++){
        Mesh arms;Builder b(arms);c.eye(b,Jack::Motion::Recovery,k/24.f);c.draw(b,Jack::Motion::Recovery,k/24.f,Jack::View::Arms);
        const V now=arms.face[0].a;if(k)assert(dot(now-last,now-last)<1);last=now;
    }
    // Every other action draws the exact same weighted vertices and triangle
    // list; the eye view is a subset of those triangles, not a second rig.
    for(auto motion:{Jack::Motion::Travel,Jack::Motion::Surface}){
        auto a=c.positions(c.transforms(motion,0)),b=c.positions(c.transforms(motion,2.5f));
        float motionChange=0;
        for(unsigned i=0;i<c.count;i++){
            assert(std::isfinite(dot(b[i],b[i]))&&dot(b[i],b[i])<256);
            motionChange+=dot(a[i]-b[i],a[i]-b[i]);
        }
        assert(motionChange/c.count>.1f);
        Mesh body,arms,left;Builder wb(body),ab(arms),lb(left);
        c.draw(wb,motion,2.5f);c.draw(ab,motion,2.5f,Jack::View::Arms);
        c.draw(lb,motion,2.5f,Jack::View::LeftArm);
        size_t ai=0,li=0;
        for(unsigned f=0;f<c.triangles;f++){
            if(c.flags[f]&1)assert(dot(body.face[f].a-arms.face[ai].a,body.face[f].a-arms.face[ai].a)==0), ai++;
            if(c.flags[f]&4)assert(dot(body.face[f].a-left.face[li].a,body.face[f].a-left.face[li].a)==0), li++;
        }
        assert(ai==arms.face.size()&&li==left.face.size()&&li>500&&li<ai);
        printf("Motion %d: %.3f displacement, %zu arm and %zu left arm triangles\n",int(motion),motionChange/c.count,ai,li);
    }
    const auto before=c.positions(c.transforms(Jack::Motion::Travel,6)),after=c.positions(c.transforms(Jack::Motion::Travel,7));
    float reach=0;
    for(unsigned i=0;i<c.count;i++){
        assert(std::isfinite(dot(after[i],after[i]))&&dot(after[i],after[i])<256);
        reach+=dot(after[i]-before[i],after[i]-before[i]);
    }
    assert(reach/c.count>.01f);
    // Malformed/missing files cannot be treated as valid clips.
    assert(!c.load("local-assets/no-such-recovery.bin")&&!c.valid);
    assert(!c.load("assets/jack.bin.xz")&&!c.valid); // compressed data is not a valid runtime file
    bool rejected=false;try { Mesh m;Builder b(m);c.draw(b,Jack::Motion::Recovery,0); } catch(const std::runtime_error&) { rejected=true; }
    assert(rejected);
    printf("Native 69-joint recovery: %.3f mean squared displacement, fractional movement %.3f\n",change/c.count,subframe);
}
