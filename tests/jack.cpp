#include "jack.h"
#include <cassert>
#include <limits>
#include <map>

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
            const auto& skin=all.skin[f];
            for(int j=0;j<3;j++){
                const auto i=c.faces[f][j];
                assert((skin.uv[j].y>1.5f)==(i>=4809));
                assert(int(skin.uv[j].x)==c.part[f]);
                if(!(c.flags[f]&Jack::Rig::HEAD)){
                    auto uv=own.skin[mine].uv[j];
                    assert(uv.x==skin.uv[j].x&&uv.y==skin.uv[j].y);
                }
            }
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
    // His clothes move on him: they never leave him by more than eight centimetres (they are cut to give 7.5) or go into him, stay whole at the seams,
    // and hands, face and boots are as the bones have them. They are cut up to 15% wider than he is, and hardly stretch. They hang one way in the water and another way ashore.
    Jack::Rig bare=c;std::fill(bare.weights.begin(),bare.weights.end(),0);
    vector<V> cut;for(auto& v:c.vertices)cut.push_back({v.p[0]*.001f,v.p[1]*.001f,v.p[2]*.001f});
    vector<char> worn(c.count,0);for(auto v:c.cloth)worn[v]=1;
    for(auto [motion,length]:{std::pair{Motion::Recovery,5.8f},{Motion::Surface,3.f},{Motion::Travel,11.5f},{Motion::Stand,10.f},{Motion::Board,13.5f}}){
        double off=0,moves=0;float most=0,gap=0,stretch=0;size_t inward=0,n=0;vector<V> was;
        for(float t=0;t<length;t+=.25f){
            const auto p=c.positions(motion,t),q=bare.positions(motion,t);vector<V> normal(c.count),away(c.count);
            for(auto [i,j,k]:c.faces){const V d=cross(q[j]-q[i],q[k]-q[i]);for(auto v:{i,j,k})normal[v]+=d;}
            std::map<std::array<int,3>,V> seam;                         // one point of the body, several of the mesh
            for(unsigned i=0;i<c.count;i++){
                const V d=away[i]=p[i]-q[i];if(!worn[i]){assert(dot(d,d)==0);continue;}
                const float far=sqrtf(dot(d,d));off+=far;most=max(most,far);inward+=dot(d,norm(normal[i]))<-.12f;n++;
                if(was.size()){const V m=d-was[i];moves+=sqrtf(dot(m,m));}
                const std::array<int,3> place{c.vertices[i].p[0],c.vertices[i].p[1],c.vertices[i].p[2]};
                auto [other,first]=seam.insert({place,p[i]});if(!first){const V g=other->second-p[i];gap=max(gap,sqrtf(dot(g,g)));}
            }
            vector<float> longer;for(auto [i,j,k]:c.faces)if(worn[i]&&worn[j]){const V a=p[i]-p[j],b=q[i]-q[j],e=cut[i]-cut[j];const float l=sqrtf(max(dot(b,b),dot(e,e)));if(l>.15f)longer.push_back(sqrtf(dot(a,a))/l);}
            std::nth_element(longer.begin(),longer.begin()+longer.size()*49/50,longer.end());stretch=max(stretch,longer[longer.size()*49/50]);
            was=away;
        }
        printf("Clothes in motion %d: %.1f cm off the skin, at most %.1f, %.2f cm moved in a quarter of a second; %.2f in a hundred go in, seams within %.2f cm, one thread in fifty is %.2f of his skin\n",
               int(motion),10*off/n,10*most,10*moves/n,100.*inward/n,10*gap,stretch);
        assert(off/n>.05&&most<.8f&&moves/n>.005&&inward<n/50&&gap<.02f&&stretch<1.15f*1.1f);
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
