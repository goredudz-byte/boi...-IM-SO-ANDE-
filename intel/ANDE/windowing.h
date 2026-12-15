#include "layout.h"
static int layout;
static unsigned launch_index;
static char layout_path[600];
static const char *layout_labels[LAYOUT_COUNT]={
 "System: cascade  (change)", "System: left half  (change)",
 "System: right half  (change)", "System: system default  (change)"
};
static void load_layout(const char *folder){
 snprintf(layout_path,sizeof layout_path,"%s/window-layout",folder);
 layout=CASCADE;launch_index=0;
 FILE *f=fopen(layout_path,"r");
 if(f){int m=fgetc(f)-'0';if(m>=0&&m<LAYOUT_COUNT)layout=m;fclose(f);}
}
static void next_layout(void){
 layout=(layout+1)%LAYOUT_COUNT;launch_index=0;
 FILE *f=fopen(layout_path,"w");if(f){fputc('0'+layout,f);fclose(f);}
}
// Use Android's display coordinates, independently of the 1280x720 X framebuffer.
static jobject launch_bundle(void){
 if(layout==SYSTEM_DEFAULT)return NULL;
 jobject wm=CALL(activity,"getWindowManager","()Landroid/view/WindowManager;");
 if(failed()||!wm)return NULL;
 jobject display=CALL(wm,"getDefaultDisplay","()Landroid/view/Display;");
 if(failed()||!display)return NULL;
 jclass point=(*e)->FindClass(e,"android/graphics/Point");
 if(failed()||!point)return NULL;
 jobject size=(*e)->NewObject(e,point,(*e)->GetMethodID(e,point,"<init>","()V"));
 if(failed()||!size)return NULL;
 (*e)->CallVoidMethod(e,display,M(display,"getRealSize","(Landroid/graphics/Point;)V"),size);
 if(failed())return NULL;
 int w=(*e)->GetIntField(e,size,(*e)->GetFieldID(e,point,"x","I"));
 int h=(*e)->GetIntField(e,size,(*e)->GetFieldID(e,point,"y","I"));
 struct bounds b;
 if(failed()||!place_window(w,h,layout,launch_index,&b))return NULL;
 jclass rect=(*e)->FindClass(e,"android/graphics/Rect");
 if(failed()||!rect)return NULL;
 jobject box=(*e)->NewObject(e,rect,(*e)->GetMethodID(e,rect,"<init>","(IIII)V"),b.l,b.t,b.r,b.b);
 if(failed()||!box)return NULL;
 jclass options=(*e)->FindClass(e,"android/app/ActivityOptions");
 if(failed()||!options)return NULL;
 jmethodID make=(*e)->GetStaticMethodID(e,options,"makeBasic","()Landroid/app/ActivityOptions;");
 if(failed()||!make)return NULL;
 jobject opts=(*e)->CallStaticObjectMethod(e,options,make);
 if(failed()||!opts)return NULL;
 CALL(opts,"setLaunchBounds","(Landroid/graphics/Rect;)Landroid/app/ActivityOptions;",box);
 if(failed())return NULL;
 jobject result=CALL(opts,"toBundle","()Landroid/os/Bundle;");
 return failed()?NULL:result;
}
