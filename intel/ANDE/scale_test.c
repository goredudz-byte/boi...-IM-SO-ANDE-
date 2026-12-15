#include <stdint.h>
#include <assert.h>
#include <stdio.h>
extern void scale_row(uint32_t *,const uint32_t *,int,unsigned);
int main(void){
 uint32_t src[1280],dest[4096];
 for(int i=0;i<1280;i++)src[i]=i;
 for(unsigned w=1;w<=4096;w++){
  unsigned step=(1280u<<16)/w;
  scale_row(dest,src,w,step);
  for(unsigned x=0;x<w;x++)assert(dest[x]==(0xff000000u|((x*step)>>16)));
 }
 puts("PASS x86_64 scaler widths 1..4096");
}
