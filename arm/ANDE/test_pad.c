#include <assert.h>
#include <stdio.h>
#include "display.h"
static int count,masks[64];
static void pointer(int x,int y,int mask){
 assert(x>=0&&x<W&&y>=0&&y<H);
 masks[count++]=mask;
}
#include "trackpad.h"
int main(void){
 pad.x=640;pad.y=360;
 begin_pad(1000,400,0);slide_pad(1020,390);end_pad(1020,390,120);
 assert(count==1&&masks[0]==0&&pad.x==660&&pad.y==350);
 begin_pad(50,20,150);end_pad(53,22,230);
 begin_pad(900,24,270);end_pad(900,24,330);
 assert(count==5&&masks[1]==1&&!masks[2]&&masks[3]==4&&!masks[4]&&pad.x==660);
 for(int side=0;side<2;side++){
  int x=side?940:240,b=side?4:1;
  count=0;cancel_pad();pad.x=640;pad.y=360;
  begin_pad(x,300,1000);end_pad(x,300,1050);
  begin_pad(x,300,1100);end_pad(x,300,1150);
  assert(pad.held==b&&pad.locked==b&&count==3&&masks[2]==b);
  begin_pad(300,300,1200);slide_pad(340,330);end_pad(340,330,1300);
  assert(count==4&&masks[3]==b&&pad.held==b&&pad.x==680);
  begin_pad(x,300,2000);end_pad(x,300,2050);assert(count==4&&pad.held==b);
  begin_pad(x,300,2100);end_pad(x,300,2150);assert(count==5&&!masks[4]&&!pad.locked);
  begin_pad(x,300,3000);hold_pad(3380);end_pad(x,300,3900);assert(count==6&&pad.held==b);
  begin_scroll(300);scroll_pad(335);end_pad(x,300,4100);assert(pad.held==b&&masks[6]==(8|b)&&masks[7]==b);
  for(int i=0;i<2;i++){begin_pad(W-x,300,4200+i*100);end_pad(W-x,300,4250+i*100);}
  assert(pad.held==b&&count==8);
  cancel_pad();assert(!pad.held&&!pad.locked&&count==9);
 }
 puts("PASS both button locks, long press, drag, scroll, single tap, matching release and cancellation");
}
