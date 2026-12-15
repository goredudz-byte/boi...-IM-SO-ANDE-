#include <assert.h>
#include <stdio.h>
#include "display.h"
extern void scale_span(uint32_t*,const uint32_t*,int,unsigned,unsigned);
int main(void){
 assert(near_corner(640,360)==0&&near_corner(100,80)==CORNER_KEYS&&near_corner(1200,40)==CORNER_EXIT);
 assert(!near_corner(1279,88)&&!hit_corner(0,1279,2)&&!hit_corner(0,1,1));
 assert(hit_corner(CORNER_KEYS,65,39)==CORNER_KEYS&&hit_corner(CORNER_EXIT,1279,47)==CORNER_EXIT);
 assert(!hit_corner(CORNER_KEYS,66,39)&&!hit_corner(CORNER_EXIT,1279,48));
 uint32_t src[W],dst[4098]={0};
 for(int x=0;x<W;x++)src[x]=x;
 for(int w=1;w<=4096;w++){
  unsigned step=(W<<16)/w;
  int l=boundary(73,w),r=boundary(913,w);
  dst[l]=dst[r+1]=42;
  scale_span(dst+l+1,src,r-l,step,l*step);
  assert(dst[l]==42&&dst[r+1]==42);
  for(int x=0;x<w;x++){
   int s=(x*step)>>16;
   assert((x>=l&&x<r)==(s>=73&&s<913));
   if(x>=l&&x<r)assert(dst[x+1]==(0xff000000u|s));
  }
 }
 puts("PASS corner visibility, hidden targets, exact partial scaling and guard pixels at 4096 widths");
}
