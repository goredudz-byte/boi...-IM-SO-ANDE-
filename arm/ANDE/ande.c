#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/keycodes.h>
#include <android/input.h>
#include <android/native_window.h>
#include <stdio.h>
#include <stdlib.h>
#include <poll.h>
#include <time.h>
#include "display.h"
#include "apps.h"
#include "runtime.h"
#include "font.h"
extern void scale_row(uint32_t *,const uint32_t *,int,unsigned);
extern void scale_span(uint32_t*,const uint32_t*,int,unsigned,unsigned);
static int corner,stopped,refresh,away;
static char modefile[720];
static int simulate,keypad,pad_touch,shown_lock;
static char keyboard_rect[720],touch_path[720];
static void bridge_mode(int mode){
 (*e)->PushLocalFrame(e,12);
 jobject app=CALL(activity,"getApplication","()Landroid/app/Application;");
 if(!failed()&&app){(*e)->CallVoidMethod(e,app,M(app,"mode","(I)V"),mode);failed();}
 (*e)->PopLocalFrame(e,NULL);
}
static int conn=-1,dirty,dialog,closing,warning;
static uint32_t screen[H][W];
static long long now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000LL+t.tv_nsec/1000000;}
static void rect(int x,int y,int w,int h,uint32_t c){
 for(int i=y;i<y+h;i++)for(int j=x;j<x+w;j++)screen[i][j]=c;
}
static void label(int x,int y,const char *s){
 for(;*s&&x<=W-12;s++,x+=12){
  int k=(unsigned char)*s-32;if(k<0||k>94)continue;
  for(int i=0;i<26;i++)for(int j=0;j<12;j++)if(glyph[k][i]&(1<<j))screen[y+i][x+j]=0xffffff;
 }
}
static void draw(ANativeWindow *win){
 if(!win)return;
 // dirty=2 means a framebuffer-only update. UI changes always repaint fully.
 int partial=dirty==2&&state==3&&top_row<end_row;
 int height=ANativeWindow_getHeight(win),width=ANativeWindow_getWidth(win);
 if(width<1||height<1)return;
 ARect area={0,partial?top_row*height/H:0,ANativeWindow_getWidth(win),partial?(end_row*height+H-1)/H:height};
 if(partial){
  area.left=boundary(left_col,width);area.right=boundary(end_col,width);
  if(area.left>=area.right){dirty=0;return;}
 }
 ANativeWindow_Buffer b;if(ANativeWindow_lock(win,&b,&area))return;
 // Android may enlarge the requested region for an older surface buffer.
 if(b.width!=width||area.left<0||area.right>b.width||area.right<=area.left||b.height!=height||area.top<0||area.bottom>b.height||area.bottom<=area.top){
  area.left=0;area.right=b.width;area.top=0;area.bottom=b.height;
 }
 int plain=state==3&&!corner&&!keypad&&!dialog&&!warning&&!shown_lock;
 if(plain){/* Read the framebuffer directly when no overlays are visible. */}
 else if(state==3){
  int first=area.top*H/b.height,last=(area.bottom*H+b.height-1)/b.height;
  memcpy(screen+first,frame+first,(last-first)*sizeof frame[0]);
 }
 else{
  rect(0,0,W,H,0x362416);label(460,260,"ANDE   /   Android Desktop");
  label(460,314,state==0?"Unpacking desktop...":state>0?"Starting desktop...":state==-1?"Unpack failed. Check free storage.":"Desktop stopped. See session log below.");
  if(state==0){rect(460,365,360,8,0x54432b);rect(460,365,progress*36/10,8,0xe3cc48);}
  if(state<0){
   FILE *f=fopen(logpath,"r");if(f){
    char lines[8][100]={0};int n=0;
    while(fgets(lines[n%8],100,f))n++;
    fclose(f);
    for(int j=n>8?n-8:0,i=0;j<n;j++,i++)label(40,380+i*32,lines[j%8]);
   }
  }
 }
 if(state==3&&!dialog){
  if(corner==CORNER_KEYS){rect(68,0,90,40,0x6e5130);label(77,6,"Keys");rect(0,0,66,40,0x635035);label(14,6,keypad?"---":"123");}
  if(shown_lock){
   rect(450,0,380,38,0x635035);
   label(462,5,shown_lock==1?"LEFT HELD - double tap left":"RIGHT HELD - double tap right");
  }
  if(keypad){
   for(int i=0;i<12;i++){
    int x=40+i*100;
    rect(x,582,96,70,0x65442a);
    char digit[2]={(char)('0'+(i+1)%10),0};
    label(x+(i<10?42:18),603,i==10?"Erase":i==11?"Enter":digit);
   }
  }
 }
 if(warning){rect(395,40,490,46,0x302b96);label(410,49,"Android could not open that activity");}
 if(corner==CORNER_EXIT&&!dialog){
 rect(W-54,0,54,48,0x4933ae);
 for(int i=0;i<22;i++){rect(W-39+i,12+i,4,4,0xffffff);rect(W-18-i,12+i,4,4,0xffffff);}
 }
 if(dialog){
  rect(377,155,526,500,0x473225);label(420,177,"ANDE  /  Session");
  const char *names[]={"Return to desktop",simulate?"Mouse mode: trackpad (switch)":"Mouse mode: direct (switch)",layout_labels[layout],"Choose Android Home app","Refresh app video",access(modefile,F_OK)?"Switch to NsCDE":"Switch to IceWM","Show keyboard","Hybrid cursor  /  Android","End session"};
  for(int i=0;i<9;i++){rect(420,216+48*i,440,43,i==8?0x4933ae:i==2?0x70602c:0x775635);label(450,224+48*i,names[i]);}
 }
 unsigned step=(W<<16)/b.width;
 for(int y=area.top;y<area.bottom;y++){
  int row=y*H/b.height;
  const uint32_t *src=plain?frame[row]:screen[row];
  uint32_t *dst=(uint32_t*)b.bits+y*b.stride;
  if(b.width==W){
   for(int i=area.left;i<area.right;i++)dst[i]=src[i]|0xff000000u;
  }else scale_span(dst+area.left,src,area.right-area.left,step,area.left*step);
  if(state==3&&!dialog)cursor_line(dst,row,b.width,area.left,area.right);
 }
 ANativeWindow_unlockAndPost(win);dirty=0;
}
static void pointer(int x,int y,int mask){
 unsigned char p[]={5,mask,x>>8,x,y>>8,y};if(conn>=0)send(conn,p,6,MSG_NOSIGNAL);
}
#include "trackpad.h"
static int keyboard_tap(int x,int y){
 FILE *rectfile=fopen(keyboard_rect,"r");
 if(!rectfile)return 0;
 int l,t,w,h;
 int n=fscanf(rectfile,"%d%d%d%d",&l,&t,&w,&h);fclose(rectfile);
 if(n!=4||w<=0||w>W||h<=0||h>H||l< -W||l>=W||t< -H||t>=H||
    x<l||x>=l+w||y<t||y>=t+h)return 0;
 if(!pad.locked)cancel_pad();
 int fd=open(touch_path,O_WRONLY|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);
 if(fd>=0){
  struct stat st;
  uint16_t xy[2]={x,y};
  int ok=!fstat(fd,&st)&&S_ISFIFO(st.st_mode)&&write(fd,xy,sizeof xy)==sizeof xy;
  close(fd);if(ok)return 1;
 }
 // Compatibility with an existing keyboard that lacks the direct channel.
 if(!pad.locked){pointer(x,y,1);pointer(x,y,0);pointer(pad.x,pad.y,0);}
 return 1;
}
static void show_keys(void){
 char f[720];snprintf(f,sizeof f,"%s/root/tmp/ande-show-keys",base);
 int fd=open(f,O_CREAT|O_WRONLY|O_CLOEXEC|O_NOFOLLOW,0600);if(fd>=0)close(fd);
}
static int32_t input(struct android_app *a,AInputEvent *ev){
 if(AInputEvent_getType(ev)==AINPUT_EVENT_TYPE_KEY){
  int code=AKeyEvent_getKeyCode(ev),down=AKeyEvent_getAction(ev)==AKEY_EVENT_ACTION_DOWN;
  if(down)pad.previous=0;
  if(code==AKEYCODE_BACK){if(down){cancel_pad();dialog=!dialog;dirty=1;}return 1;}
  if(conn<0||dialog)return 0;
  int key=0;
  if(code>=AKEYCODE_A&&code<=AKEYCODE_Z)key='a'+code-AKEYCODE_A;
  if(code>=AKEYCODE_0&&code<=AKEYCODE_9)key='0'+code-AKEYCODE_0;
  switch(code){
   case AKEYCODE_SPACE:key=32;break;case AKEYCODE_ENTER:key=0xff0d;break;
   case AKEYCODE_DEL:key=0xff08;break;case AKEYCODE_TAB:key=0xff09;break;
   case AKEYCODE_ESCAPE:key=0xff1b;break;case AKEYCODE_SHIFT_LEFT:key=0xffe1;break;
   case AKEYCODE_CTRL_LEFT:key=0xffe3;break;case AKEYCODE_ALT_LEFT:key=0xffe9;break;
   case AKEYCODE_DPAD_UP:key=0xff52;break;case AKEYCODE_DPAD_DOWN:key=0xff54;break;
   case AKEYCODE_DPAD_LEFT:key=0xff51;break;case AKEYCODE_DPAD_RIGHT:key=0xff53;break;
   case AKEYCODE_PERIOD:key='.';break;case AKEYCODE_SLASH:key='/';break;
   case AKEYCODE_MINUS:key='-';break;case AKEYCODE_EQUALS:key='=';break;
  }
  if(!key)return 0;
  unsigned char k[]={4,down,0,0,0,0,key>>8,key};send(conn,k,8,MSG_NOSIGNAL);return 1;
 }
 if(!a->window||AInputEvent_getType(ev)!=AINPUT_EVENT_TYPE_MOTION)return 0;
 int act=AMotionEvent_getAction(ev)&255;
 int x=AMotionEvent_getX(ev,0)*W/ANativeWindow_getWidth(a->window);
 int y=AMotionEvent_getY(ev,0)*H/ANativeWindow_getHeight(a->window);
 if(x<0)x=0;if(x>=W)x=W-1;if(y<0)y=0;if(y>=H)y=H-1;
 if(act==AMOTION_EVENT_ACTION_DOWN){

  pad_touch=0;
 }
 if(pad_touch==2){
  if(act==AMOTION_EVENT_ACTION_POINTER_DOWN){
   int i=(AMotionEvent_getAction(ev)&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
   if(i<AMotionEvent_getPointerCount(ev))keyboard_tap(AMotionEvent_getX(ev,i)*W/ANativeWindow_getWidth(a->window),
    AMotionEvent_getY(ev,i)*H/ANativeWindow_getHeight(a->window));
  }
  if(act==AMOTION_EVENT_ACTION_UP||act==AMOTION_EVENT_ACTION_CANCEL)pad_touch=0;
  return 1;
 }
 if(pad_touch){if(act==AMOTION_EVENT_ACTION_UP||act==AMOTION_EVENT_ACTION_CANCEL)pad_touch=0;return 1;}
 if(!dialog&&state==3&&act==AMOTION_EVENT_ACTION_DOWN){
  if(corner==CORNER_KEYS&&x>=68&&x<158&&y<40){
   cancel_pad();show_keys();pad_touch=1;return 1;
  }
  if(hit_corner(corner,x,y)==CORNER_KEYS){cancel_pad();keypad=!keypad;dirty=pad_touch=1;return 1;}
  if(keypad&&x>=40&&x<1240&&y>=582&&y<652){
   cancel_pad();
   int i=(x-40)/100,key=i==10?0xff08:i==11?0xff0d:'0'+(i+1)%10;
   unsigned char k[]={4,1,0,0,0,0,key>>8,key,4,0,0,0,0,0,key>>8,key};
   send(conn,k,sizeof k,MSG_NOSIGNAL);pad_touch=1;return 1;
  }
 }
 if(!dialog&&state==3&&act==AMOTION_EVENT_ACTION_DOWN&&
    (AInputEvent_getSource(ev)&AINPUT_SOURCE_MOUSE)!=AINPUT_SOURCE_MOUSE&&hit_corner(corner,x,y)!=CORNER_EXIT){
  if(keyboard_tap(x,y)){pad_touch=2;return 1;}
 }
 int mouse=(AInputEvent_getSource(ev)&AINPUT_SOURCE_MOUSE)==AINPUT_SOURCE_MOUSE;
 if(act==AMOTION_EVENT_ACTION_DOWN){
  if(warning||dialog||hit_corner(corner,x,y)==CORNER_EXIT)dirty=1;
  warning=0;
  if(dialog){
   if(x>=420&&x<860&&y>=216&&y<648&&(y-216)%48<43){
    int i=(y-216)/48;dialog=0;
    if(i==1)simulate=!simulate;
    if(i==2){next_layout();dialog=1;}
    if(i==3)warning=!launch(-1);
    if(i==4)refresh=1;
    if(i==5){
     if(!access(modefile,F_OK))unlink(modefile);
     else{int fd=open(modefile,O_CREAT|O_WRONLY|O_CLOEXEC|O_NOFOLLOW,0600);if(fd>=0)close(fd);}
    }
    if(i==6)show_keys();
    if(i==7)bridge_mode(4);
    if(i==8)closing=1;
   }
   return 1;
  }
  if(hit_corner(corner,x,y)==CORNER_EXIT){cancel_pad();pad_touch=1;dialog=1;return 1;}
 }
 if(dialog||conn<0)return 1;
 if(act==AMOTION_EVENT_ACTION_CANCEL){cancel_pad();return 1;}
 if(act==AMOTION_EVENT_ACTION_SCROLL){
  pad.previous=0;
  int mask=pad.held;
  pointer(pad.x,pad.y,mask|(AMotionEvent_getAxisValue(ev,AMOTION_EVENT_AXIS_VSCROLL,0)>0?8:16));
  emit(mask);return 1;
 }
 if(mouse&&!simulate){
  pad.previous=0;
  if(act==AMOTION_EVENT_ACTION_DOWN||act==AMOTION_EVENT_ACTION_MOVE||
     act==AMOTION_EVENT_ACTION_HOVER_MOVE||act==AMOTION_EVENT_ACTION_UP){
   if(pad.mode!=IDLE||pad.locked)cancel_pad();
   pad.x=x;pad.y=y;
   int b=AMotionEvent_getButtonState(ev);
   emit(act==AMOTION_EVENT_ACTION_UP?0:(b&2)?4:(b&4)?2:(b&1)||act==AMOTION_EVENT_ACTION_DOWN?1:0);
  }
  return 1;
 }
 long long t=AMotionEvent_getEventTime(ev)/1000000;
 int fingers=AMotionEvent_getPointerCount(ev);
 if(act==AMOTION_EVENT_ACTION_DOWN)begin_pad(x,y,t);
 else if(act==AMOTION_EVENT_ACTION_POINTER_UP||(act==AMOTION_EVENT_ACTION_POINTER_DOWN&&fingers>2)){
  if(!pad.locked)cancel_pad();pad.previous=0;pad.mode=IGNORE;
 }else if(fingers==2){
  int center=(y+AMotionEvent_getY(ev,1)*H/ANativeWindow_getHeight(a->window))/2;
  if(act==AMOTION_EVENT_ACTION_POINTER_DOWN&&pad.mode!=IGNORE)begin_scroll(center);
  else if(act==AMOTION_EVENT_ACTION_MOVE)scroll_pad(center);
 }else if(act==AMOTION_EVENT_ACTION_MOVE)slide_pad(x,y);
 else if(act==AMOTION_EVENT_ACTION_UP){
  int hit=(corner==CORNER_KEYS&&pad.x>=68&&pad.x<158&&pad.y<40)?3:hit_corner(corner,pad.x,pad.y);
  if(hit&&!pad.locked&&pad.mode==TAP&&t-pad.down<380&&abs(x-pad.lastx)<=6&&abs(y-pad.lasty)<=6){
   cancel_pad();dirty=1;
   if(hit==3)show_keys();else if(hit==CORNER_KEYS)keypad=!keypad;else dialog=1;
  }else end_pad(x,y,t);
 }
 return 1;
}
static void cmd(struct android_app *a,int32_t c){
 if(c==APP_CMD_STOP||c==APP_CMD_TERM_WINDOW){stopped=1;away=1;}
 if(c==APP_CMD_PAUSE)away=1;
 if(c==APP_CMD_START||c==APP_CMD_RESUME||c==APP_CMD_INIT_WINDOW)stopped=0;
 if((c==APP_CMD_GAINED_FOCUS||c==APP_CMD_RESUME||c==APP_CMD_INIT_WINDOW)&&away){away=0;refresh=1;}
 if(c==APP_CMD_INIT_WINDOW&&a->window)ANativeWindow_setBuffersGeometry(a->window,0,0,WINDOW_FORMAT_RGBA_8888);
 if(c==APP_CMD_PAUSE||c==APP_CMD_STOP||c==APP_CMD_LOST_FOCUS||c==APP_CMD_TERM_WINDOW){pad_touch=0;cancel_pad();}
 dirty=1;
}
static int request_update(int incremental){
 unsigned char p[]={3,incremental,0,0,0,0,W>>8,W&255,H>>8,H&255};
 return send(conn,p,sizeof p,MSG_NOSIGNAL)==sizeof p;
}
void android_main(struct android_app *a){
 memset(&cursor,0,sizeof cursor);memset(&pad,0,sizeof pad);pad.x=W/2;pad.y=H/2;away=stopped=refresh=corner=shown_lock=simulate=keypad=pad_touch=0;state=0;progress=abort_install=0;child=0;dirty=1;closing=dialog=warning=0;
 activity=a->activity->clazz;JavaVM *vm=a->activity->vm;
 (*vm)->AttachCurrentThread(vm,&e,NULL);
 pm=CALL(activity,"getPackageManager","()Landroid/content/pm/PackageManager;");
 jobject files=CALL(activity,"getFilesDir","()Ljava/io/File;");
 copystr(CALL(files,"getAbsolutePath","()" STR),dir,sizeof dir);
 load_layout(dir);
 snprintf(base,sizeof base,"%s/v1",dir);
 snprintf(modefile,sizeof modefile,"%s/root/root/.ande-nscde",base);
 snprintf(touch_path,sizeof touch_path,"%s/root/tmp/ande-touch",base);
 snprintf(keyboard_rect,sizeof keyboard_rect,"%s/root/tmp/keyboard.rect",base);
 snprintf(sockname,sizeof sockname,"%s/root/tmp/display",base);
 snprintf(stopfile,sizeof stopfile,"%s/root/tmp/end",base);
 snprintf(action,sizeof action,"%s/root/tmp/action",base);
 snprintf(logpath,sizeof logpath,"%s/session.log",base);
 a->onAppCmd=cmd;a->onInputEvent=input;
 pthread_t worker;int worker_ok=!pthread_create(&worker,NULL,install,a->activity->assetManager);
 if(!worker_ok)state=-1;
 long long next=0,deadline=0;
 while(!a->destroyRequested){
  struct android_poll_source *src=NULL;
  int id=ALooper_pollOnce(state==3?30:75,NULL,NULL,(void**)&src);
  if(id>=0&&src)src->process(a,src);
  if(closing==1){ANativeActivity_finish(a->activity);closing=2;}
  if(closing||a->destroyRequested)continue;
  if(state==3&&!dialog)hold_pad(now());
  if(state==1){bridge_mode(0);start();deadline=now()+60000;}
  if(state!=3&&state>=0)dirty=1;
  if(state<0&&deadline!=-1){dirty=1;deadline=-1;}
  if(state==2&&now()>=next){
   next=now()+150;
   if(!access(sockname,F_OK))conn=connect_display();
   if(conn>=0){
    ALooper_addFd(a->looper,conn,LOOPER_ID_USER,ALOOPER_EVENT_INPUT,NULL,NULL);
    state=request_update(0)?3:-2;
    if(state==3)emit(0);
   }else if(now()>deadline)state=-2;
  }
  if(state==3&&id==LOOPER_ID_USER){
   int r=message(conn);
   if(r<0||(r&&!stopped&&!request_update(1))){state=-2;ALooper_removeFd(a->looper,conn);}
   if(state!=3)dirty=1;
   else if(r&&top_row<end_row)dirty=dirty?1:2;
  }
  if(state==3&&now()>=next){
   next=now()+75;
   FILE *f=fopen(action,"r");if(f){
    int n;if(fscanf(f,"%d",&n)==1){
     cancel_pad();
     if(n==-4||n==-5)bridge_mode(n==-4?1:2);else if(n==-3){cancel_pad();dialog=1;}else warning=!launch(n);dirty=1;
    }
    fclose(f);unlink(action);
   }
  }
  if(child>0&&waitpid(child,NULL,WNOHANG)==child){child=0;state=-2;dirty=1;if(conn>=0)ALooper_removeFd(a->looper,conn);}
  if(pad.locked&&(state!=3||dialog||!a->window))cancel_pad();
  if(shown_lock!=pad.locked){shown_lock=pad.locked;dirty=1;}
  if(state==3&&!dialog)dirty=cursor_move(pad.x,pad.y,dirty);
  int visible=state==3&&!dialog?near_corner(pad.x,pad.y):0;
  if(state==3&&!dialog&&corner==CORNER_KEYS&&pad.x<166&&pad.y<88)visible=CORNER_KEYS;
  if(visible!=corner){corner=visible;dirty=1;}
  if(state==3&&a->window&&!stopped&&refresh){
   refresh=0;dirty=1;
   if(!request_update(0)){state=-2;ALooper_removeFd(a->looper,conn);}
   char path[720];snprintf(path,sizeof path,"%s/root/tmp/ande-refresh",base);
   int fd=open(path,O_WRONLY|O_CREAT|O_NOFOLLOW|O_CLOEXEC,0600);if(fd>=0)close(fd);
  }
  if(dirty&&!stopped)draw(a->window);
 }
 bridge_mode(3);
 abort_install=1;if(worker_ok)pthread_join(worker,NULL);
 if(conn>=0){ALooper_removeFd(a->looper,conn);close(conn);conn=-1;}
 if(child>0){
  int f=creat(stopfile,0600);if(f>=0)close(f);
  for(int i=0;i<15;i++){if(waitpid(child,NULL,WNOHANG)==child){child=0;break;}usleep(50000);}
  if(child>0){kill(-child,SIGKILL);waitpid(child,NULL,0);}
 }
 (*vm)->DetachCurrentThread(vm);
}
