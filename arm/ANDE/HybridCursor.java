package org.ande.desktop;
import android.accessibilityservice.*;
import android.content.*;
import android.content.res.Configuration;
import android.graphics.*;
import android.os.*;
import android.view.*;
import android.view.accessibility.AccessibilityEvent;
import android.widget.Toast;

public final class HybridCursor extends AccessibilityService {
 static HybridCursor instance;
 private WindowManager wm;
 private final Handler ui=new Handler(Looper.getMainLooper());
 private WindowManager.LayoutParams panel;
 private Pad pad;
 private Arrow arrow;
 private int width,height;
 private float density,x,y;
 private final TapSeries taps=new TapSeries();
 private boolean tools,busy;
 private final BroadcastReceiver off=new BroadcastReceiver(){
  @Override public void onReceive(Context c,Intent i){stopPad();}
 };
 @Override protected void onServiceConnected(){
  if(instance==this)return;
  wm=(WindowManager)getSystemService(WINDOW_SERVICE);
  registerReceiver(off,new IntentFilter(Intent.ACTION_SCREEN_OFF));
  instance=this;
 }
 @Override public void onAccessibilityEvent(AccessibilityEvent event){}
 @Override public void onInterrupt(){stopPad();}
 @Override public void onDestroy(){
  stopPad();if(instance==this){instance=null;unregisterReceiver(off);}
  super.onDestroy();
 }
 @Override public void onConfigurationChanged(Configuration config){
  super.onConfigurationChanged(config);
  if(pad!=null){stopPad();startPad(false);}
 }
 private int dp(int v){return Math.round(v*density);}
 private void info(String msg){Toast.makeText(this,msg,Toast.LENGTH_SHORT).show();}
 private WindowManager.LayoutParams params(int w,int h,int extra){
  WindowManager.LayoutParams p=new WindowManager.LayoutParams(w,h,WindowManager.LayoutParams.TYPE_ACCESSIBILITY_OVERLAY,
   WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE|WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL|extra,PixelFormat.TRANSLUCENT);
  p.gravity=Gravity.TOP|Gravity.LEFT;return p;
 }
 void toggle(){if(pad!=null)stopPad();else startPad(true);}
 private void startPad(boolean home){
  try{
   density=getResources().getDisplayMetrics().density;
   Point size=new Point();wm.getDefaultDisplay().getRealSize(size);
   width=size.x;height=size.y;x=width*.5f;y=height*.34f;
   arrow=new Arrow();
   wm.addView(arrow,params(-1,-1,WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE|WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN));
   panel=params(Math.min(dp(274),width-dp(12)),Math.min(dp(174),height-dp(70)),0);
   panel.x=Math.max(0,width-panel.width-dp(16));panel.y=Math.max(0,height-panel.height-dp(104));
   pad=new Pad();wm.addView(pad,panel);
   if(home)performGlobalAction(GLOBAL_ACTION_HOME);
  }catch(Exception e){stopPad();info("Unable to show ANDE Cursor");}
 }
 private void stopPad(){
  ui.removeCallbacksAndMessages(null);taps.clear();tools=busy=false;
  if(pad!=null)try{wm.removeViewImmediate(pad);}catch(Exception ignored){}
  if(arrow!=null)try{wm.removeViewImmediate(arrow);}catch(Exception ignored){}
  pad=null;arrow=null;
 }
 private final class Arrow extends View {
  final Paint ink=new Paint(Paint.ANTI_ALIAS_FLAG);
  final Path shape=new Path();
  final int[] origin=new int[2];
  Arrow(){super(HybridCursor.this);shape.moveTo(0,0);shape.lineTo(1,23);shape.lineTo(7,17);shape.lineTo(12,27);shape.lineTo(16,25);shape.lineTo(11,15);shape.lineTo(20,15);shape.close();}
  @Override protected void onDraw(Canvas c){
   getLocationOnScreen(origin);c.save();c.translate(x-origin[0],y-origin[1]);c.scale(density,density);
   ink.setStyle(Paint.Style.STROKE);ink.setStrokeWidth(2);ink.setColor(0xff071423);c.drawPath(shape,ink);
   ink.setStyle(Paint.Style.FILL);ink.setColor(0xffffffff);c.drawPath(shape,ink);c.restore();
  }
 }
 private void clearTaps(){ui.removeCallbacks(commit);taps.clear();}
 private boolean right;
 private final Runnable commit=()->{
  if(pad==null||taps.count==0)return;
  int n=taps.count;taps.clear();
  if(tools){tools=false;pad.invalidate();}
  else if(right){tools=true;pad.invalidate();}
  else gesture(0,65,n==2);
 };
 private void gesture(float dy,int duration,boolean twice){
  if(pad==null||busy)return;
  int[] pos=new int[2];pad.getLocationOnScreen(pos);
  float dst=Math.max(1,Math.min(height-2,y+dy));
  if(x>=pos[0]&&x<pos[0]+pad.getWidth()&&Math.max(y,dst)>=pos[1]&&Math.min(y,dst)<pos[1]+pad.getHeight()){
   info("Drag the pad by its title to uncover the target");return;
  }
  Path path=new Path();path.moveTo(x,y);if(dst!=y)path.lineTo(x,dst);
  GestureDescription.Builder b=new GestureDescription.Builder();
  b.addStroke(new GestureDescription.StrokeDescription(path,0,duration));
  if(twice)b.addStroke(new GestureDescription.StrokeDescription(path,150,duration));
  busy=true;
  final Pad current=pad;
  try{
   if(!dispatchGesture(b.build(),new GestureResultCallback(){
    @Override public void onCompleted(GestureDescription g){if(current==pad)busy=false;}
    @Override public void onCancelled(GestureDescription g){if(current==pad)busy=false;}
   },ui)){busy=false;info("Android declined the gesture");}
  }catch(Exception e){busy=false;info("Gesture unavailable");}
 }
 private final class Pad extends View{
  final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
  final String[] actions={"Hold","Back","Home","Recents","Scroll up","Scroll down"};
  float startX,startY,lx,ly;
  boolean dragged,ignore;
  int zone;
  long began;
  final int slop=ViewConfiguration.get(HybridCursor.this).getScaledTouchSlop();
  Pad(){super(HybridCursor.this);setContentDescription("ANDE trackpad");}
  void text(Canvas c,String s,float px,float py,int size,int color){
   paint.setColor(color);paint.setTextSize(dp(size));paint.setTextAlign(Paint.Align.CENTER);
   c.drawText(s,px,py-(paint.ascent()+paint.descent())/2,paint);
  }
  @Override protected void onDraw(Canvas c){
   float w=getWidth(),h=getHeight(),bar=dp(38);
   paint.setColor(0xf21a2b3f);c.drawRoundRect(0,0,w,h,dp(14),dp(14),paint);
   text(c,"ANDE   •   drag to move",(w-dp(60))/2,bar/2,12,0xff9bdccb);
   paint.setColor(0xffb02a49);c.drawRoundRect(w-dp(62),dp(3),w-dp(4),bar-dp(3),dp(9),dp(9),paint);
   text(c,"OFF",w-dp(33),bar/2,13,Color.WHITE);
   paint.setColor(0xff445b71);c.drawRect(0,bar,w,bar+1,paint);
   if(tools){
    for(int i=0;i<6;i++)text(c,actions[i],w*((i%3)+.5f)/3,bar+(h-bar)*((i/3)+.5f)/2,12,Color.WHITE);
   }else{
    c.drawRect(w/2,bar,w/2+1,h-dp(27),paint);
    text(c,"Left click",w*.25f,(h+bar-dp(24))/2,14,Color.WHITE);
    text(c,"Tools",w*.75f,(h+bar-dp(24))/2,14,Color.WHITE);
    text(c,"Swipe to move   ·   Triple-tap to exit",w*.5f,h-dp(15),12,0xffadd6eb);
   }
  }
  void tool(int i){
   tools=false;invalidate();
   switch(i){
    case 0:gesture(0,Math.max(700,ViewConfiguration.getLongPressTimeout()+150),false);break;
    case 1:performGlobalAction(GLOBAL_ACTION_BACK);break;
    case 2:performGlobalAction(GLOBAL_ACTION_HOME);break;
    case 3:performGlobalAction(GLOBAL_ACTION_RECENTS);break;
    case 4:gesture(height*.3f,280,false);break;
    case 5:gesture(-height*.3f,280,false);break;
   }
  }
  @Override public boolean onGenericMotionEvent(MotionEvent e){
   if(e.getActionMasked()==MotionEvent.ACTION_BUTTON_PRESS&&e.getActionButton()==MotionEvent.BUTTON_SECONDARY){
    clearTaps();tools=true;invalidate();return true;
   }
   return super.onGenericMotionEvent(e);
  }
  @Override public boolean onTouchEvent(MotionEvent e){
   float rx=e.getRawX(),ry=e.getRawY();
   switch(e.getActionMasked()){
    case MotionEvent.ACTION_DOWN:
     ui.removeCallbacks(commit);
     startX=lx=rx;startY=ly=ry;began=e.getEventTime();dragged=ignore=false;
     zone=e.getY()<dp(38)?(e.getX()>=getWidth()-dp(62)?2:1):0;
     if(zone!=0)clearTaps();
     if((e.getButtonState()&MotionEvent.BUTTON_SECONDARY)!=0){ignore=true;clearTaps();tools=true;invalidate();}
     break;
    case MotionEvent.ACTION_POINTER_DOWN:case MotionEvent.ACTION_CANCEL:
     ignore=true;clearTaps();break;
    case MotionEvent.ACTION_MOVE:
     if(ignore)break;
     if(!dragged&&Math.hypot(rx-startX,ry-startY)>slop){dragged=true;clearTaps();}
     if(dragged&&zone==1){
      panel.x=Math.max(0,Math.min(width-getWidth(),panel.x+Math.round(rx-lx)));
      panel.y=Math.max(0,Math.min(height-getHeight()-dp(45),panel.y+Math.round(ry-ly)));
      wm.updateViewLayout(this,panel);
     }else if(dragged&&zone==0){
      if(tools){tools=false;invalidate();}
      x=Math.max(1,Math.min(width-2,x+1.65f*(rx-lx)));
      y=Math.max(1,Math.min(height-2,y+1.65f*(ry-ly)));arrow.invalidate();
     }
     lx=rx;ly=ry;break;
    case MotionEvent.ACTION_UP:
     if(ignore||dragged)break;
     if(zone==2){stopPad();break;}
     if(zone==1){tools=!tools;invalidate();break;}
     if(tools){
      int col=Math.max(0,Math.min(2,(int)(3*e.getX()/getWidth())));
      tool(col+(e.getY()>(getHeight()+dp(38))/2?3:0));break;
     }
     if(e.getEventTime()-began>450){clearTaps();tools=true;invalidate();break;}
     if(taps.count==0)right=e.getX()>getWidth()/2;
     if(taps.add(e.getEventTime())){stopPad();break;}
     ui.postDelayed(commit,TapSeries.GAP);break;
   }
   return true;
  }
 }
}
