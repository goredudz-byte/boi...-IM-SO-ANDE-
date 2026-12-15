// Coordinates are in remote desktop pixels. pointer() emits an RFB button mask.
enum gesture { IDLE, TAP, MOVE, DRAG, SCROLL, IGNORE };
static struct {
 enum gesture mode;
 int x,y,origin,lastx,lasty,scroll,held;
 int locked,previous,prevx,prevy;
 long long down,prevup;
} pad;

static void emit(int mask){
 pad.held=mask;
 pointer(pad.x,pad.y,mask);
}
static void cancel_pad(void){
 if(pad.held)emit(0);
 pad.mode=IDLE;pad.previous=pad.locked=0;
}
static void begin_pad(int x,int y,long long t){

 if(!pad.locked&&(pad.mode!=IDLE||pad.held))cancel_pad();
 pad.mode=TAP;pad.origin=pad.lastx=x;pad.lasty=y;pad.down=t;
}
static void hold_pad(long long t){
 if(pad.mode==TAP&&t-pad.down>=380){pad.mode=DRAG;pad.previous=0;if(!pad.locked){pad.locked=button(pad.origin,W,1);emit(pad.locked);}}
}
static int clamp(int n,int limit){return n<0?0:n>=limit?limit-1:n;}
static void slide_pad(int x,int y){
 if(pad.mode!=TAP&&pad.mode!=MOVE&&pad.mode!=DRAG)return;
 int dx=x-pad.lastx,dy=y-pad.lasty;
 if(!dx&&!dy)return;
 if(pad.mode==TAP){
  if(dx*dx+dy*dy<=36)return;
  pad.mode=MOVE;pad.previous=0;
 }
 pad.lastx=x;pad.lasty=y;
 pad.x=clamp(pad.x+dx,W);pad.y=clamp(pad.y+dy,H);
 emit(pad.locked);
}
static void begin_scroll(int center){
 if(!pad.locked)cancel_pad();pad.previous=0;pad.mode=SCROLL;pad.lasty=center;pad.scroll=0;
}
static void scroll_pad(int center){
 if(pad.mode!=SCROLL)return;
 pad.scroll+=center-pad.lasty;pad.lasty=center;
 while(pad.scroll>=32||pad.scroll<=-32){
  int down=pad.scroll>0;emit(pad.locked|(down?8:16));emit(pad.locked);
  pad.scroll+=down?-32:32;
 }
}
static void end_pad(int x,int y,long long t){
 hold_pad(t);slide_pad(x,y);
 if(pad.mode!=TAP){pad.mode=IDLE;pad.previous=0;return;}
 int mask=button(pad.origin,W,1);
 int dx=pad.origin-pad.prevx,dy=pad.lasty-pad.prevy;
 int twice=pad.previous==mask&&pad.down>=pad.prevup&&t-pad.prevup<=320&&dx*dx+dy*dy<=48*48;
 pad.mode=IDLE;
 if(pad.locked&&mask!=pad.locked){pad.previous=0;return;}
 if(twice){
  pad.previous=0;
  pad.locked=pad.locked?0:mask;
  emit(pad.locked);
  return;
 }
 pad.previous=mask;pad.prevup=t;pad.prevx=pad.origin;pad.prevy=pad.lasty;
 if(!pad.locked){emit(mask);emit(0);}
}
