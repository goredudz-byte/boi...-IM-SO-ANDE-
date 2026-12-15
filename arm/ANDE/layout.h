enum placement {CASCADE, LEFT_HALF, RIGHT_HALF, SYSTEM_DEFAULT, LAYOUT_COUNT};
struct bounds {int l,t,r,b;};
static int place_window(int w,int h,int mode,unsigned index,struct bounds *v){
 if(w<100||h<100||w>65536||h>65536||mode<0||mode>=SYSTEM_DEFAULT)return 0;
 int gap=w/100;
 if(mode==CASCADE){
  int step=index%5;
  int x=w*(8+5*step)/100,y=h*(7+4*step)/100;
  *v=(struct bounds){x,y,x+w*63/100,y+h*70/100};
 }else{
  int left=mode==LEFT_HALF;
  *v=(struct bounds){left?gap:w/2+gap/2,h*7/100,left?w/2-gap/2:w-gap,h*92/100};
 }
 return 1;
}
