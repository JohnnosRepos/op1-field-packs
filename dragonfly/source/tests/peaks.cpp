// the highest peak of each preset over the keyboard at the hardest key, a voice alone
#include <cstdio>
#include <cstring>
#include <cmath>
#include "../synth.h"
using namespace df;
int main(){
  for (u32 p=0;p<(u32)kPresetCount;++p){ double pk=0;
    for(int n=36;n<=96;n+=5){ Voice v; memset(&v,0,sizeof v); i32 vals[PCount]={(i32)p,50,50,50,50,50,50,50};
      for(int b=0;b<60;++b){ i32 o[2*FRAMES]; render(v,vals,kNoteStep[n],127u<<24,b==0?EvFresh|EvBegins:b==40?EvEnds:0,60211200u,RLinked,0,0,0,o);
        for(int k=0;k<2*FRAMES;++k){double x=fabs(o[k]/2147483648.0); if(x>pk)pk=x;}}}
    printf("%s\t%.4f\n",kPresets[p].name,pk);}
}
