#include "jack.h"
#include <cassert>
#include <limits>

// Deterministic native cache, including actual skinned triangles and subframes.
int main(int argc,char** argv){
    const char* path=argc>1?argv[1]:"local-assets/jack.bin";
    Jack::Rig c;
    assert(c.load(path)&&c.valid);
    const auto a=c.positions(Jack::Motion::Recovery,0),b=c.positions(Jack::Motion::Recovery,3),z=c.positions(Jack::Motion::Recovery,6);
    const auto clamped=c.positions(Jack::Motion::Recovery,20);
    float change=0,subframe=0;
    const auto mid=c.positions(Jack::Motion::Recovery,3+1.f/120.f);
    for(unsigned i=0;i<c.count;i++){
        for(V p:{a[i],b[i],z[i],mid[i]})assert(std::isfinite(dot(p,p))&&dot(p,p)<256);
        assert(dot(z[i]-clamped[i],z[i]-clamped[i])==0);
        change+=dot(a[i]-b[i],a[i]-b[i]);subframe+=dot(b[i]-mid[i],b[i]-mid[i]);
    }
    assert(change/c.count>.1f&&subframe>0);
    // What he sees of himself: from the lens on the bone of his head, the same skin in the same pose without his head.
    // His head hides none of it from both of his own eyes, and he never looks into his clothes from within.
    struct Moment {Jack::Motion motion;float t;Jack::Look look;bool body;};
    const Jack::Look feet{{0,-.9925f,.122f},.85f},hands{{0,-.6f,.8f},.86f},level{{0,-.05f,1},.86f};
    using Jack::Motion;
    for(auto [motion,t,look,body]:{Moment{Motion::Recovery,1.2f,feet,true},{Motion::Recovery,2.8f,feet,true},{Motion::Recovery,4.5f,feet,true},{Motion::Travel,6.0f,hands,true},
                                   {Motion::Travel,7.0f,feet,true},{Motion::Travel,9.9f,feet,true},{Motion::Travel,10.7f,level,false},{Motion::Stand,1.f,feet,true},{Motion::Stand,2.8f,level,true},{Motion::Stand,8.f,level,false}}){
        Mesh all,own,skull;Builder ab(all),ob(own);const auto lens=Jack::gaze(c,motion,t,look,.8f);
        c.draw(ab,motion,t,Jack::View::Body,look);c.draw(ob,motion,t,Jack::View::Own,look);
        assert(all.face.size()==c.triangles&&own.face.size()<all.face.size());
        size_t mine=0;
        for(unsigned f=0;f<c.triangles;f++){
            assert(std::isfinite(dot(all.face[f].a,all.face[f].a)));
            if(c.flags[f]&Jack::Rig::HEAD){skull.face.push_back(all.face[f]);skull.skin.push_back(all.skin[f]);}
            else {const V d=all.face[f].a-own.face[mine].a;assert(dot(d,d)==0);mine++;}
        }
        assert(mine==own.face.size());own.build();skull.build();
        const auto still=c.eyes(motion,t,look);const V side=still.right*.33f,front=still.at+still.ahead*.15f;
        int seen=0,hidden=0,inside=0;
        for(int y=0;y<68;y++)for(int x=0;x<160;x++){
            const V d=norm(lens.right*((x-79.5f)/66.7f)+lens.up*((33.5f-y)/66.7f)+lens.ahead);Hit h;
            if(!own.cast<false>(lens.at,d,h))continue;
            seen++;const V q=lens.at+d*h.t;const auto& s=own.skin[h.tri];if(dot(s.n[0]+s.n[1]+s.n[2],d)>.6f)inside++;
            int blind=0;
            for(float k:{-1.f,1.f}){V to=front+side*k-q;const float far=sqrtf(dot(to,to));Hit g;g.t=far-.25f;if(skull.cast<true>(q,to/far,g))blind++;}
            if(blind==2)hidden++;
        }
        printf("Motion %d at %.1f s: %d of 10880 pixels are himself, %d hidden by his face, %d from within\n",int(motion),t,seen,hidden,inside);
        if(body)assert(seen>400);
        assert(hidden<=seen/50+4&&inside<=seen/100+4);
    }
    // Every action draws the exact same weighted vertices and triangle list.
    for(auto motion:{Motion::Travel,Motion::Surface,Motion::Stand}){
        const auto a=c.positions(motion,0),b=c.positions(motion,2.6f);float motionChange=0;
        for(unsigned i=0;i<c.count;i++){
            assert(std::isfinite(dot(b[i],b[i]))&&dot(b[i],b[i])<256);
            motionChange+=dot(a[i]-b[i],a[i]-b[i]);
        }
        assert(motionChange/c.count>.1f);
        printf("Motion %d: %.3f displacement\n",int(motion),motionChange/c.count);
    }
    const auto before=c.positions(Jack::Motion::Travel,6),after=c.positions(Jack::Motion::Travel,7);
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
