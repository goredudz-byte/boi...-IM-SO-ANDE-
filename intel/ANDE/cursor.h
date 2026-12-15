// RFB RichCursor pixels are independent of the desktop framebuffer.
static struct {
 int x,y,hx,hy,w,h;
 uint32_t pixel[256*256];
 unsigned char mask[256*32];
} cursor;
static void cursor_damage(void){
 if(!cursor.w||!cursor.h)return;
 int x=cursor.x-cursor.hx,y=cursor.y-cursor.hy;
 if(x<left_col)left_col=x<0?0:x;
 if(x+cursor.w>end_col)end_col=x+cursor.w>W?W:x+cursor.w;
 if(y<top_row)top_row=y<0?0:y;
 if(y+cursor.h>end_row)end_row=y+cursor.h>H?H:y+cursor.h;
}
static int cursor_read(int fd,int hx,int hy,int w,int h){
 cursor_damage();
 cursor.w=cursor.h=0;
 if(!w||!h)return 1;
 if(w>256||h>256){
  uint64_t size=4ULL*w*h+(uint64_t)((w+7)/8)*h;
  if(size>16777216)return 0;
  unsigned char buf[4096];
  while(size){int part=size>sizeof buf?sizeof buf:size;if(!getn(fd,buf,part))return 0;size-=part;}
  cursor.w=cursor.h=12;cursor.hx=cursor.hy=0;
  for(int i=0;i<12;i++){cursor.mask[2*i]=0xff;cursor.mask[2*i+1]=0xf0;}
  memset(cursor.pixel,255,12*12*4);
 }else{
  if(!getn(fd,cursor.pixel,w*h*4)||!getn(fd,cursor.mask,((w+7)/8)*h))return 0;
  cursor.w=w;cursor.h=h;cursor.hx=hx<w?hx:0;cursor.hy=hy<h?hy:0;
 }
 cursor_damage();return 1;
}
static int cursor_move(int x,int y,int pending){
 if(x==cursor.x&&y==cursor.y)return pending;
 if(!pending){left_col=W;end_col=0;top_row=H;end_row=0;}
 cursor_damage();cursor.x=x;cursor.y=y;cursor_damage();
 return pending?pending:cursor.w?2:0;
}
static void cursor_line(uint32_t *dst,int row,int width,int l,int r){
 int cy=row-cursor.y+cursor.hy,base=cursor.x-cursor.hx;
 if(cy<0||cy>=cursor.h)return;
 int begin=boundary(base<0?0:base,width),end=boundary(base+cursor.w,width);
 unsigned step=(W<<16)/width;
 if(begin<l)begin=l;if(end>r)end=r;
 for(int i=begin;i<end;i++){
  int cx=((i*step)>>16)-base;
  if(cx>=0&&cx<cursor.w&&(cursor.mask[cy*((cursor.w+7)/8)+cx/8]&(128>>(cx%8))))
   dst[i]=cursor.pixel[cy*cursor.w+cx]|0xff000000u;
 }
}
