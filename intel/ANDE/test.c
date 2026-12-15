#include <assert.h>
#include <stdio.h>
#include "display.h"
int main(void){
 int in[2],out[2];assert(!pipe(in)&&!pipe(out));
 unsigned char h[24]={5,0,2,208};
 assert(write(in[1],"RFB 003.008\n\1\1\0\0\0\0",18)==18);
 assert(write(in[1],h,24)==24);
 assert(handshake(in[0],out[1]));
 unsigned char reply[46];assert(getn(out[0],reply,sizeof reply));
 assert(reply[12]==1&&reply[13]==1&&reply[18]==32&&reply[28]==0&&reply[29]==8&&reply[30]==16);
 unsigned char r[]={0,0,0,1,0,7,0,8,0,1,0,1,0,0,0,0,17,33,49,0};
 assert(write(in[1],r,sizeof r)==sizeof r);
 assert(message(in[0])==1&&frame[8][7]==0x312111);
 assert(top_row==8&&end_row==9);
 unsigned char box[]={0,0,0,1,0,3,0,10,0,2,0,2,0,0,0,0,1,0,0,0,2,0,0,0,3,0,0,0,4,0,0,0};
 assert(write(in[1],box,sizeof box)==sizeof box);
 assert(message(in[0])==1&&top_row==10&&end_row==12&&frame[11][4]==4&&frame[10][3]==1);
 assert(reply[37]==2&&reply[45]==17);
 unsigned char cur[]={0,0,0,1,0,1,0,0,0,2,0,1,255,255,255,17,11,22,33,0,22,44,66,0,128};
 assert(write(in[1],cur,sizeof cur)==sizeof cur&&message(in[0])==1);
 assert(cursor_move(16,23,0)==2);
 uint32_t line[W]={0};cursor_line(line,23,W,0,W);
 assert(line[15]==0xff21160b&&line[16]==0);
 assert(cursor_move(0,0,0)==2&&left_col==0&&end_col==17);
 cursor_line(line,0,W,0,W);assert(line[0]==0);
 r[4]=5;assert(write(in[1],r,sizeof r)==sizeof r);
 assert(message(in[0])==-1);
 assert(button(639,1280,1)==1&&button(640,1280,1)==4&&button(990,1280,2)==1);
 puts("PASS handshake, raw pixel, bounds, split and override");
}
