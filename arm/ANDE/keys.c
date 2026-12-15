// ANDE floating keyboard. Uses ICCCM passive no-input hints and XTEST.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
extern int XTestFakeKeyEvent(Display *, unsigned int, int, unsigned long);
static Display *d; static Window win; static GC gc; static XFontStruct *font;
static int width=988,height=256,mods,active=-1;
typedef struct {const char *name,*upper;KeySym sym;int units,mod;} Key;
#define K(a,b) {a,b,0,10,0}
#define S(a,b,c) {a,a,b,c,0}
#define M(a,b,c) {a,a,0,b,c}
static const Key rows[][16]={
 {S("Esc",XK_Escape,12),K("`","~"),K("1","!"),K("2","@"),K("3","#"),K("4","$"),K("5","%"),K("6","^"),K("7","&"),K("8","*"),K("9","("),K("0",")"),K("-","_"),K("=","+"),S("Del",XK_Delete,12)},
 {S("Tab",XK_Tab,15),K("q","Q"),K("w","W"),K("e","E"),K("r","R"),K("t","T"),K("y","Y"),K("u","U"),K("i","I"),K("o","O"),K("p","P"),K("[","{"),K("]","}"),S("Bksp",XK_BackSpace,19)},
 {M("Caps",18,8),K("a","A"),K("s","S"),K("d","D"),K("f","F"),K("g","G"),K("h","H"),K("j","J"),K("k","K"),K("l","L"),K(";",":"),K("'","\""),K("\\","|"),S("Enter",XK_Return,16)},
 {M("Shift",22,1),K("z","Z"),K("x","X"),K("c","C"),K("v","V"),K("b","B"),K("n","N"),K("m","M"),K(",","<"),K(".",">"),K("/","?"),S("?",XK_question,10),S("Up",XK_Up,11),S("End",XK_End,11)},
 {M("Ctrl",17,2),M("Alt",16,4),S("Space",XK_space,54),S("Home",XK_Home,17),S("Left",XK_Left,16),S("Down",XK_Down,17),S("Right",XK_Right,17)}
};
static int shifted(const Key *k){
 int c=k->name[0];return !!(mods&1)^((mods&8)&&!k->sym&&c>='a'&&c<='z');
}
static int paint(int px,int py){
 int hit=-1;
 for(int r=0;r<5;r++){
  int u=0;
  for(int j=0;rows[r][j].name;j++){
   const Key *k=&rows[r][j];int id=r*16+j;
   int x=width*u/154,y=height*r/5;u+=k->units;
   int w=width*u/154-x,h=height*(r+1)/5-y;
   if(px>=x&&px<x+w&&py>=y&&py<y+h)hit=id;
   if(px>=0)continue;
   const char *s=shifted(k)?k->upper:k->name;
   XSetForeground(d,gc,(id==active||(mods&k->mod))?0x137e78:k->sym==XK_Return?0x21649a:(k->sym||k->mod)?0x334760:0x233449);
   XFillRectangle(d,win,gc,x+2,y+2,w-4,h-4);
   int len=strlen(s),tw=XTextWidth(font,s,len);
   XSetForeground(d,gc,0xf2f7fc);
   XDrawString(d,win,gc,x+(w-tw)/2,y+(h+font->ascent-font->descent)/2,s,len);
  }
 }
 return hit;
}
static void key(KeySym sym,int down){
 KeyCode code=XKeysymToKeycode(d,sym);if(code)XTestFakeKeyEvent(d,code,down,0);
}
static void send_key(const Key *k){
 if(k->mod){mods^=k->mod;return;}
 Window focus;int rev;XGetInputFocus(d,&focus,&rev);
 if(focus==win||focus==None||focus==PointerRoot){XBell(d,0);return;}
 int shift=k->sym==XK_question||shifted(k);
 if(mods&2)key(XK_Control_L,1);
 if(mods&4)key(XK_Alt_L,1);
 if(shift)key(XK_Shift_L,1);
 KeySym code=k->sym?k->sym:(unsigned char)k->name[0];
 if(code==XK_question)code=XK_slash;
 key(code,1);key(code,0);
 if(shift)key(XK_Shift_L,0);
 if(mods&4)key(XK_Alt_L,0);
 if(mods&2)key(XK_Control_L,0);
 mods&=8;
}
#include <poll.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdint.h>
#include <errno.h>
static int tx,ty,visible;
static void release_key(int id){
 if(id<0)return;
 int old=mods;
 send_key(&rows[id/16][id%16]);
 XFlush(d);
 if(mods!=old){paint(-1,-1);XFlush(d);}
}
static int touch_id(int x,int y){
 if(!visible||x<tx||x>=tx+width||y<ty||y>=ty+height)return -1;
 return paint(x-tx,y-ty);
}
static int touch_open(void){
 unlink("/tmp/ande-touch");
 if(mkfifo("/tmp/ande-touch",0600))return -1;
 return open("/tmp/ande-touch",O_RDWR|O_NONBLOCK|O_CLOEXEC);
}
static void read_touches(int fd){
 uint16_t xy[32];ssize_t bytes=read(fd,xy,sizeof xy);
 for(ssize_t i=0;i+4<=bytes;i+=4)release_key(touch_id(xy[i/2],xy[i/2+1]));
}
static void published(void){
 Window child;int x,y;
 XWindowAttributes a;
 if(!XGetWindowAttributes(d,win,&a)||a.map_state!=IsViewable){visible=0;unlink("/tmp/keyboard.rect");return;}
 XTranslateCoordinates(d,win,DefaultRootWindow(d),0,0,&x,&y,&child);
 tx=x;ty=y;visible=1;
 FILE *f=fopen("/tmp/keyboard.new","w");
 if(f){fprintf(f,"%d %d %d %d",x,y,width,height);fclose(f);rename("/tmp/keyboard.new","/tmp/keyboard.rect");}
}
static void hide(void){visible=0;unlink("/tmp/keyboard.rect");}
#include <X11/Xatom.h>
// Only send scrcpy's reset shortcut to a focused, verified scrcpy process.
static int reset_focused(void){
 Window focus;int revert,fmt;Atom type;
 unsigned long n,after;unsigned char *value=NULL;
 XGrabServer(d);
 XGetInputFocus(d,&focus,&revert);
 int ok=0;
 if(focus!=None&&focus!=PointerRoot&&
    XGetWindowProperty(d,focus,XInternAtom(d,"_NET_WM_PID",False),0,1,False,XA_CARDINAL,
                       &type,&fmt,&n,&after,&value)==Success&&type==XA_CARDINAL&&fmt==32&&n==1&&value){
  char path[80],name[32]={0};
  snprintf(path,sizeof path,"/proc/%lu/comm",*(unsigned long*)value);
  FILE *f=fopen(path,"r");
  if(f){if(fgets(name,sizeof name,f))ok=!strcmp(name,"scrcpy\n");fclose(f);}
 }
 if(value)XFree(value);
 if(ok){
  char held[32];XQueryKeymap(d,held);
  for(int i=0;i<32;i++)if(held[i])ok=0;
 }
 if(ok){
  key(XK_Alt_L,1);key(XK_Shift_L,1);key(XK_r,1);
  key(XK_r,0);key(XK_Shift_L,0);key(XK_Alt_L,0);
 }
 XUngrabServer(d);XSync(d,False);XCloseDisplay(d);return !ok;
}
int main(int argc,char **argv){
 d=XOpenDisplay(NULL);if(!d)return 1;
 if(argc==2&&!strcmp(argv[1],"--reset-video"))return reset_focused();
 Window root=DefaultRootWindow(d);
 Atom sel=XInternAtom(d,"ANDE_FLOATING_KEYBOARD",False);
 Window old=XGetSelectionOwner(d,sel);
 if(old){XMapRaised(d,old);XSync(d,False);return 0;}
 win=XCreateSimpleWindow(d,root,146,397,width,height,0,0,0x111d2a);
 XSetSelectionOwner(d,sel,win,CurrentTime);atexit(hide);
 XStoreName(d,win,"ANDE Keyboard");
 XClassHint cls={"ande-keys","AndeKeys"};XSetClassHint(d,win,&cls);
 XWMHints hints={.flags=InputHint,.input=False};XSetWMHints(d,win,&hints);
 XSizeHints sh={.flags=USPosition|PMinSize,.x=146,.y=397,.min_width=770,.min_height=172};
 XSetWMNormalHints(d,win,&sh);
 Atom above=XInternAtom(d,"_NET_WM_STATE_ABOVE",False);
 XChangeProperty(d,win,XInternAtom(d,"_NET_WM_STATE",False),4,32,PropModeReplace,(unsigned char*)&above,1);
 Atom del=XInternAtom(d,"WM_DELETE_WINDOW",False);XSetWMProtocols(d,win,&del,1);
 gc=XCreateGC(d,win,0,NULL);
 font=XLoadQueryFont(d,"10x20");if(!font)font=XLoadQueryFont(d,"fixed");if(!font)return 2;
 XSetFont(d,gc,font->fid);
 XSelectInput(d,win,ExposureMask|StructureNotifyMask|ButtonPressMask|ButtonReleaseMask);
 int touch=touch_open();
 XMapRaised(d,win);
 for(;;){
  if(touch>=0&&!XPending(d)){
   struct pollfd fds[2]={{ConnectionNumber(d),POLLIN,0},{touch,POLLIN,0}};
   int r=poll(fds,2,-1);if(r<0&&errno==EINTR)continue;
   if(r<0)return 1;
   if(fds[1].revents&POLLIN)read_touches(touch);
   if(!XPending(d))continue;
  }
  XEvent ev;XNextEvent(d,&ev);
  switch(ev.type){
   case SelectionClear:case DestroyNotify:return 0;
   case ClientMessage:if((Atom)ev.xclient.data.l[0]==del)return 0;continue;
   case UnmapNotify:hide();continue;
   case MapNotify:published();break;
   case ConfigureNotify:width=ev.xconfigure.width;height=ev.xconfigure.height;published();break;
   case ButtonPress:active=paint(ev.xbutton.x,ev.xbutton.y);continue;
   case ButtonRelease:
    if(active>=0&&active==paint(ev.xbutton.x,ev.xbutton.y))release_key(active);
    active=-1;continue;
   case Expose:if(ev.xexpose.count)continue;break;
   default:continue;
  }
  paint(-1,-1);XFlush(d);
 }
}
