#define main keyboard_entry
#include "keys.c"
#undef main
#include <assert.h>
static unsigned trace[16],n;
int XGetInputFocus(Display *display,Window *focus,int *rev){*focus=42;return 1;}
KeyCode XKeysymToKeycode(Display *display, KeySym s){return s&255;}
int XTestFakeKeyEvent(Display *display,unsigned code,int down,unsigned long delay){
 assert(n<16);trace[n++]=code+256*down;return 1;
}
int XFlush(Display *display){return 1;}
int main(void){
 for(int row=0;row<5;row++){
  int sum=0;
  for(int col=0;rows[row][col].name;col++){
   const Key *k=&rows[row][col];
   int x=width*(sum+k->units/2)/154;
   assert(paint(x,(row*2+1)*height/10)==row*16+col);sum+=k->units;
  }
  assert(sum==154);
 }
 send_key(&rows[3][0]);send_key(&rows[2][1]);
 assert(n==4&&trace[0]==256+(XK_Shift_L&255)&&trace[1]==256+'a'&&trace[2]=='a'&&trace[3]==(XK_Shift_L&255)&&!mods);
 n=0;send_key(&rows[4][0]);send_key(&rows[3][3]);assert(n==4&&trace[1]==256+'c'&&!mods);
 n=0;send_key(&rows[2][0]);send_key(&rows[2][1]);assert(n==4&&mods==8);
 n=0;send_key(&rows[0][2]);assert(n==2&&trace[0]==256+'1');
 n=0;send_key(&rows[3][11]);assert(n==4&&trace[0]==256+(XK_Shift_L&255)&&trace[1]==256+XK_slash&&trace[2]==XK_slash&&trace[3]==(XK_Shift_L&255));
 puts("PASS key hit targets, Shift+A, Ctrl+C, Caps and number row");
 int fds[2];assert(!pipe(fds));
 tx=146;ty=397;visible=1;mods=0;n=0;
 assert(touch_id(tx-1,ty)==-1&&touch_id(tx+width,ty)==-1);
 uint16_t taps[]={tx+width*23/154,ty+height/2,tx+width*33/154,ty+height/2};
 for(int i=0;i<5000;i++){
  n=0;assert(write(fds[1],taps,sizeof taps)==sizeof taps);
  read_touches(fds[0]);assert(n==4&&trace[0]==256+'a'&&trace[1]=='a'&&trace[2]==256+'s'&&trace[3]=='s');
 }
 visible=0;assert(touch_id(taps[0],taps[1])==-1);
 close(fds[0]);close(fds[1]);
 puts("PASS 10,000 queued key dispatches, ordering, hidden and edge checks");
}
