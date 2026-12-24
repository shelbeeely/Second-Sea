#include "scatter.h"
#include <cassert>
#include <cmath>
#include <cstdio>
static bool near(float a,float b,float by){return fabsf(a-b)<=by;}
static float part(V v,int k){return k==0?v.x:k==1?v.y:v.z;}
// In a room that is white all over, skin gives back exactly what it gets, at its edges too.
static void room(){
    const int W=60,H=40;vector<V> lit(W*H,V{1,1,1});vector<float> depth(W*H,0);
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){if(i<9)depth[j*W+i]=-1e6f;if(i>40)depth[j*W+i]=500;}
    const vector<V> out=Scatter::skin(lit,depth,W,H,900);
    for(int i=0;i<W*H;i++)for(int k=0;k<3;k++)assert(near(part(out[i],k),depth[i]<-1e5f?0.f:1.f,1e-4f));
}
// One bright point spreads round itself: the red of it furthest, the blue least, and none of
// it jumps to a flipper that only passes in front.
static void spreads(){
    const int N=121,mid=N/2;vector<V> lit(N*N,V{});vector<float> depth(N*N,0);
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)lit[(mid+j)*N+mid+i]={1,1,1};
    for(int j=0;j<N;j++)for(int i=mid+8;i<N;i++)depth[j*N+i]=4000;
    const vector<V> out=Scatter::skin(lit,depth,N,N,3000);double far[3]={},all[3]={};
    for(int j=0;j<N;j++)for(int i=0;i<N;i++)for(int k=0;k<3;k++){
        const double v=part(out[j*N+i],k);all[k]+=v;far[k]+=v*std::hypot(i-mid,j-mid);
        if(i>=mid+8)assert(v==0);
    }
    const double r=far[0]/all[0],g=far[1]/all[1],b=far[2]/all[2];printf("Light in skin goes %.1f, %.1f and %.1f px on average.\n",r,g,b);
    assert(r>1.2*g&&g>1.1*b&&b>.5);
}
// What water turns aside is all of it still there, whichever way it goes.
static void aside(){
    for(float deep:{0.f,1.f,20.f}){
        double sum=0;const int n=200000;for(int i=0;i<n;i++)sum+=Scatter::aside(-1+2*(i+.5f)/n,deep)*4*PI/n;
        assert(near(float(sum),Scatter::TURNED+Scatter::BUBBLES*expf(-deep/1.2f),.003f));
    }
    // A ray that goes in is bent by the law of Snell, and straight down it is not bent at all.
    const V n={0,1,0};for(float a:{0.f,.4f,1.f,1.5f}){const V d=Scatter::bend({sinf(a),-cosf(a),0},n);assert(near(d.x*1.34f,sinf(a),1e-4f)&&near(dot(d,d),1,1e-4f)&&d.y<0);}
}
// More air makes more milk, never more light than there was, and turquoise: red is what the water keeps.
static void milk(){
    float was=0;for(float air:{0.f,.5f,2.f,8.f,30.f,200.f}){const V m=Scatter::milk(air);assert(m.x>=0&&m.z<1&&m.x<=m.y&&m.y<=m.z&&m.y>=was);was=m.y;}
    assert(was>.4f&&Scatter::milk(0).y<.01f);
}
int main(){
    assert(!Scatter::on);                      // not part of the film until it is asked for
    const V leaf=Scatter::LEAF;assert(leaf.y>leaf.x&&leaf.x>leaf.z&&leaf.y<1);
    room();spreads();aside();milk();puts("Light in skin, leaves and water: nothing added, nothing lost.");
}
