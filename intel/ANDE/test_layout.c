#include <assert.h>
#include <stdio.h>
#include "layout.h"
int main(void){
 struct bounds b,a,c;
 assert(!place_window(0,0,CASCADE,0,&b));
 for(int w=320;w<=7680;w+=83)for(int h=240;h<=4320;h+=97){
  for(int m=0;m<LAYOUT_COUNT;m++)for(int i=0;i<10;i++){
   if(m==SYSTEM_DEFAULT){assert(!place_window(w,h,m,i,&b));continue;}
   assert(place_window(w,h,m,i,&b));
   assert(b.l>0&&b.t>0&&b.r<w&&b.b<h&&b.r>b.l&&b.b>b.t);
   if(m==CASCADE&&i%5)assert(b.l>a.l&&b.t>a.t);
   a=b;
  }
  place_window(w,h,LEFT_HALF,0,&a);place_window(w,h,RIGHT_HALF,0,&c);
  assert(a.r<=c.l);
 }
 puts("PASS window placement, cascade wrap, split, system and invalid displays");
}
