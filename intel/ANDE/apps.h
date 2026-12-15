#include <fcntl.h>
#include <sys/stat.h>
#include <ctype.h>
static JNIEnv *e;
static jobject activity,pm;
#define M(o,n,s) (*e)->GetMethodID(e,(*e)->GetObjectClass(e,o),n,s)
#define S(s) (*e)->NewStringUTF(e,s)
#define CALL(o,n,s,...) (*e)->CallObjectMethod(e,o,M(o,n,s),##__VA_ARGS__)
#define INTENT "Landroid/content/Intent;"
#define STR "Ljava/lang/String;"
static int failed(void){
 if(!(*e)->ExceptionCheck(e))return 0;
 (*e)->ExceptionDescribe(e);(*e)->ExceptionClear(e);return 1;
}
static jobject intent(const char *action){
 jclass c=(*e)->FindClass(e,"android/content/Intent");
 return (*e)->NewObject(e,c,(*e)->GetMethodID(e,c,"<init>","(" STR ")V"),S(action));
}
static void copystr(jstring s,char *out,size_t len){
 const char *p=(*e)->GetStringUTFChars(e,s,NULL);
 snprintf(out,len,"%s",p);(*e)->ReleaseStringUTFChars(e,s,p);
}
struct entry {char label[256],pkg[256],cls[512];};
static struct entry apps[2048];
static int count;
static int cmp(const void *a,const void *b){return strcasecmp(((const struct entry*)a)->label,((const struct entry*)b)->label);}
static void menu(const char *path,const char *root){
 (*e)->PushLocalFrame(e,64);
 jobject q=intent("android.intent.action.MAIN");
 CALL(q,"addCategory","(" STR ")" INTENT,S("android.intent.category.LAUNCHER"));
 jobject list=CALL(pm,"queryIntentActivities","(" INTENT "I)Ljava/util/List;",q,0);
 if(failed()||!list){(*e)->PopLocalFrame(e,NULL);return;}
 int size=(*e)->CallIntMethod(e,list,M(list,"size","()I"));
 count=0;
 for(int i=0;i<size&&count<2048;i++){
  (*e)->PushLocalFrame(e,40);
  jobject ri=CALL(list,"get","(I)Ljava/lang/Object;",i);
  jobject ai=(*e)->GetObjectField(e,ri,(*e)->GetFieldID(e,(*e)->GetObjectClass(e,ri),"activityInfo","Landroid/content/pm/ActivityInfo;"));
  jobject label=CALL(ri,"loadLabel","(Landroid/content/pm/PackageManager;)Ljava/lang/CharSequence;",pm);
  if(!failed()&&ai&&label){
   struct entry *a=&apps[count];
   copystr(CALL(label,"toString","()" STR),a->label,sizeof a->label);
   copystr((*e)->GetObjectField(e,ai,(*e)->GetFieldID(e,(*e)->GetObjectClass(e,ai),"packageName",STR)),a->pkg,sizeof a->pkg);
   copystr((*e)->GetObjectField(e,ai,(*e)->GetFieldID(e,(*e)->GetObjectClass(e,ai),"name",STR)),a->cls,sizeof a->cls);
   for(unsigned char *p=(unsigned char*)a->label;*p;p++)
    if(*p<32||strchr("\"\\$`{}",*p))*p=' ';
   if(strcmp(a->pkg,"org.ande.desktop"))count++;
  }
  (*e)->PopLocalFrame(e,NULL);
 }
 (*e)->PopLocalFrame(e,NULL);
 qsort(apps,count,sizeof *apps,cmp);
 FILE *f=fopen(path,"w");if(!f)return;
 fprintf(f,"prog \"Keyboard\" - /ande-keys\nprog \"Files\" folder xfe /root\nprog \"Android downloads\" folder /bin/sh /request -2\nprog \"Terminal\" xterm xterm -fa Monospace -fs 13\nprog \"Fastfetch\" xterm xterm -hold -T Fastfetch -fa Monospace -fs 13 -e /usr/local/bin/fastfetch\nprog \"Termux shell\" xterm xterm -T ANDE-Packages -fa Monospace -fs 13 -e /usr/local/bin/ande shell\nseparator\nmenu \"X11 setup\" folder {\nprog \"Use Shizuku\" - /bin/sh /request -4\nprog \"Switch to ADB\" - /bin/sh /request -5\nseparator\n");
 const char *ops[]={"waydroid","pair","connect","stop"};
 const char *names[]={"Connect Waydroid","Pair this phone","Reconnect phone","Stop local bridge"};
 for(int i=0;i<4;i++)fprintf(f,"prog \"%s\" - xterm -T ANDE-X11 -geometry 76x16 -fa Monospace -fs 12 -e /bin/sh /xapp %s\n",names[i],ops[i]);
 fprintf(f,"}\n");
 char titles[800];snprintf(titles,sizeof titles,"%s/tmp/ande-titles",root);mkdir(titles,0700);
 for(int pass=2;pass>=0;pass--){
  fprintf(f,"menu \"%s\" folder {\n",pass==2?"Android apps (fast)":pass?"Android apps (system)":"Android apps (X11)");
  for(int i=0;i<count;i++){
   if(count>18&&i%18==0)fprintf(f,"menu \"%d - %d\" folder {\n",i+1,i+18<count?i+18:count);
   const char *pkg=apps[i].pkg;
   if(pass)fprintf(f,"prog \"%s\" - /bin/sh /request %d\n",apps[i].label,pass==2?4096+i:i);
   else if(pkg[0]&&pkg[0]!='.'&&strspn(pkg,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.")==strlen(pkg)){
    char title[1100];snprintf(title,sizeof title,"%s/%s",titles,pkg);
    int fd=open(title,O_CREAT|O_WRONLY|O_TRUNC|O_NOFOLLOW,0600);
    if(fd>=0){write(fd,apps[i].label,strlen(apps[i].label));close(fd);}
    fprintf(f,"prog \"%s\" - /bin/sh /xapp run %s %d\n",apps[i].label,pkg,i);
   }
   if(count>18&&(i%18==17||i==count-1))fprintf(f,"}\n");
  }
  fprintf(f,"}\n");
 }
 fprintf(f,"separator\nprog \"Home app settings\" - /bin/sh /request -1\nprog \"End ANDE session\" - /bin/sh /request -3\n");
 fclose(f);
 char nspath[800];snprintf(nspath,sizeof nspath,"%s/root/.icewm/nscde-menu",root);
 FILE *ns=fopen(nspath,"w");if(!ns)return;
 const char *groups[]={"XApps","SystemApps","NativeApps"};
 for(int m=0;m<3;m++){
  const char *g=groups[m];
  fprintf(ns,"AddToMenu %s \"Android apps\" Title\n",g);
  for(int i=0;i<count;i+=16)fprintf(ns,"+ \"Apps %d - %d\" Popup %s%d\n",i+1,i+16<count?i+16:count,g,i);
  for(int i=0;i<count;i++){
   if(i%16==0)fprintf(ns,"AddToMenu %s%d \"Android apps\" Title\n",g,i);
   char label[256];snprintf(label,sizeof label,"%s",apps[i].label);
   for(char *p=label;*p;p++)if(strchr("%*&@~^",*p))*p=' ';
   if(m)fprintf(ns,"+ \"%s\" Exec exec /bin/sh /request %d\n",label,m==2?4096+i:i);
   else if(apps[i].pkg[0]&&strspn(apps[i].pkg,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.")==strlen(apps[i].pkg))
    fprintf(ns,"+ \"%s\" Exec exec /bin/sh /xapp run %s %d\n",label,apps[i].pkg,i);
  }
 }
 fclose(ns);
}
#include "windowing.h"
static int launch(int n){
 if(n>=4096&&n<4096+count){
  n-=4096;
  (*e)->PushLocalFrame(e,16);
  jobject app=CALL(activity,"getApplication","()Landroid/app/Application;");
  if(!failed()&&app){
   (*e)->CallVoidMethod(e,app,M(app,"openFast","(" STR STR ")V"),S(apps[n].pkg),S(apps[n].cls));
   if(!failed()){(*e)->PopLocalFrame(e,NULL);return 1;}
  }
  (*e)->PopLocalFrame(e,NULL);
 }
 if(n< -2||n>=count)return 0;
 (*e)->PushLocalFrame(e,64);
 jobject q=intent(n==-1?"android.settings.HOME_SETTINGS":n==-2?"android.intent.action.VIEW_DOWNLOADS":"android.intent.action.MAIN");
 if(n>=0){
  CALL(q,"addCategory","(" STR ")" INTENT,S("android.intent.category.LAUNCHER"));
  CALL(q,"setClassName","(" STR STR ")" INTENT,S(apps[n].pkg),S(apps[n].cls));
  CALL(q,"addFlags","(I)" INTENT,0x10200000);
 }
 if(n==-2)CALL(q,"addFlags","(I)" INTENT,0x10000000);
 if(failed()){(*e)->PopLocalFrame(e,NULL);return 0;}
 jobject opts=n==-1?NULL:launch_bundle();
 int ok=0;
 if(opts){
  (*e)->CallVoidMethod(e,activity,M(activity,"startActivity","(" INTENT "Landroid/os/Bundle;)V"),q,opts);
  ok=!failed();
  if(ok)launch_index++;
 }
 if(!ok){
  (*e)->CallVoidMethod(e,activity,M(activity,"startActivity","(" INTENT ")V"),q);
  ok=!failed();
 }
 (*e)->PopLocalFrame(e,NULL);return ok;
}
