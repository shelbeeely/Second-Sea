#include "cut.h"
#include <cassert>
// The light the city sends up reaches the whale before the city is seen, grows all
// the time, holds over the cut to her eye, and is the city's own from then on.
int main(){
    const Cut in(Cut::marks[2]),out(EDIT[0].from+EDIT[0].count-1),eye(EDIT[1].from),last(EDIT[1].from+EDIT[1].count-1);
    printf("The glow goes from %.2f to %.2f while she turns up, and from %.2f to %.2f at her eye.\n",in.glow,out.glow,eye.glow,last.glow);
    assert(fabsf(in.glow-.20f)<.01f&&fabsf(out.glow-.85f)<.01f&&fabsf(eye.glow-out.glow)<.01f&&last.glow>.99f);
    for(int i=0;i<FRAMES;i++){
        const int f=onClock(i);const Cut c(f);
        assert(c.glow>=c.city&&c.glow<=1);
        if(c.shot==2)assert(c.city==0);                             // nothing of the city itself: no reflection in her eye
        else if(c.shot!=4)assert(c.glow==c.city);
        if(c.under()&&i){const Cut was(onClock(i-1));assert(c.glow>=was.glow-1e-6f&&c.glow-was.glow<.012f);}
    }
    for(int f=WIDE;f<Cut::marks[7];f+=9){const Cut c(f,true);assert(c.glow==c.city);}
    const Cut held(Cut::marks[7]+20,true);assert(held.shot==6&&held.glow==held.city);          // the farewell inside the glass too
}
