#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#define W 1280
#define H 720
static uint32_t frame[H][W];
static int button(int x,int width,int fingers){return fingers>1||x<width/2?1:4;}
static int getn(int fd,void *buf,int len){
 unsigned char *p=buf;
 while(len){int n=read(fd,p,len);if(n<0&&errno==EINTR)continue;if(n<=0)return 0;p+=n;len-=n;}
 return 1;
}
static unsigned short be(const unsigned char *p){return p[0]*256+p[1];}
static int handshake(int fd,int out){
 unsigned char b[4096];
 if(!getn(fd,b,12)||memcmp(b,"RFB 003.008\n",12)||write(out,b,12)!=12)return 0;
 if(!getn(fd,b,1))return 0;
 int n=b[0];
 if(!getn(fd,b,n)||!memchr(b,1,n)||write(out,"\1",1)!=1||!getn(fd,b,4)||memcmp(b,"\0\0\0\0",4))return 0;
 if(write(out,"\1",1)!=1||!getn(fd,b,24)||be(b)!=W||be(b+2)!=H||be(b+20))return 0;
 n=be(b+22);if(n>4096||!getn(fd,b,n))return 0;
 unsigned char setup[]={0,0,0,0,32,24,0,1,0,255,0,255,0,255,0,8,16,0,0,0,
 2,0,0,2,0,0,0,0,255,255,255,17};
 return write(out,setup,sizeof setup)==sizeof setup;
}
enum { CORNER_NONE, CORNER_KEYS, CORNER_EXIT };
static int near_corner(int x,int y){
 if(y>=88)return CORNER_NONE;
 return x<112?CORNER_KEYS:x>=W-112?CORNER_EXIT:CORNER_NONE;
}
static int hit_corner(int visible,int x,int y){
 if(visible==CORNER_KEYS&&x<66&&y<40)return CORNER_KEYS;
 if(visible==CORNER_EXIT&&x>=W-54&&y<48)return CORNER_EXIT;
 return CORNER_NONE;
}
// Match the 16.16 nearest-neighbour sampler exactly at both damage edges.
static int boundary(int col,int width){
 unsigned step=(W<<16)/width;
 if(!step)return col?width:0;
 unsigned result=((unsigned)col*65536+step-1)/step;
 return result>(unsigned)width?width:(int)result;
}
static int top_row=H,end_row,left_col=W,end_col;
#include "cursor.h"
static int message(int fd){
 unsigned char b[4096];if(!getn(fd,b,1))return -1;
 if(b[0]==2)return 0;
 if(b[0]==3){
  if(!getn(fd,b,7)||be(b+3)>16)return -1;
  int n=be(b+3)*65536+be(b+5);
  while(n){int k=n>4096?4096:n;if(!getn(fd,b,k))return -1;n-=k;}return 0;
 }
 if(b[0]||!getn(fd,b,3))return -1;
 int n=be(b+1);top_row=H;end_row=0;left_col=W;end_col=0;
 while(n--){
  if(!getn(fd,b,12))return -1;
  int x=be(b),y=be(b+2),w=be(b+4),h=be(b+6);
  if(be(b+8)==65535&&be(b+10)==0xff11){
   if(!cursor_read(fd,x,y,w,h))return -1;
   continue;
  }
  if(be(b+8)||be(b+10)||x+w>W||y+h>H)return -1;
  if(!w||!h)continue;
  if(x<left_col)left_col=x;
  if(x+w>end_col)end_col=x+w;
  if(y<top_row)top_row=y;
  if(y+h>end_row)end_row=y+h;
  if(w==W){
   if(!getn(fd,frame[y],4*W*h))return -1;
  }else{
   static uint32_t block[16384];
   for(int i=0;i<h;){
    int rows=16384/w;if(rows>h-i)rows=h-i;
    if(!getn(fd,block,4*w*rows))return -1;
    for(int j=0;j<rows;j++)memcpy(&frame[y+i+j][x],block+j*w,w*4);
    i+=rows;
   }
  }
 }
 return 1;
}
