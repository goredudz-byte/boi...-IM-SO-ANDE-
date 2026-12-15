#include "authority.h"
#include "session.h"
#include <zlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <stdatomic.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
static char dir[512],base[600],sockname[640],action[640],stopfile[640],logpath[640];
static atomic_int state,progress,abort_install;
static pid_t child;
static int unpack(void *arg,const char *marker,const char *asset){
 AAssetManager *manager=arg;
 char path[1024],buf[65536];
 snprintf(path,sizeof path,"%s/%s",base,marker);
 if(!access(path,F_OK)){return 1;}
 AAsset *a=AAssetManager_open(manager,asset,AASSET_MODE_STREAMING);
 if(!a){return 0;}
 off64_t off,len;int fd=AAsset_openFileDescriptor64(a,&off,&len);AAsset_close(a);
 if(fd<0||lseek64(fd,off,SEEK_SET)<0){return 0;}
 gzFile g=gzdopen(fd,"rb");if(!g){close(fd);return 0;}
 mkdir(base,0700);
 int ok=0;
 while(!abort_install){
  uint32_t h[3];
  if(gzread(g,h,12)!=12)break;
  if(!h[0]){ok=1;break;}
  int k=snprintf(path,sizeof path,"%s/",base);
  if(h[0]>=sizeof(path)-k||gzread(g,path+k,h[0])!=(int)h[0])break;
  path[k+h[0]]=0;
  if(strstr(path+k,"../")||path[k]=='/')break;
  if(h[1]==1){if(mkdir(path,0700)&&errno!=EEXIST)break;continue;}
  unlink(path);
  if(!h[1]){
   if(h[2]>=sizeof buf||gzread(g,buf,h[2])!=(int)h[2])break;
   buf[h[2]]=0;if(symlink(buf,path))break;continue;
  }
  int out=open(path,O_WRONLY|O_CREAT|O_EXCL, h[1]==2?0700:0600);
  if(out<0)break;
  while(h[2]&&!abort_install){
   int n=h[2]>sizeof buf?sizeof buf:h[2];
   if(gzread(g,buf,n)!=n||write(out,buf,n)!=n)break;
   h[2]-=n;
   progress=(int)((lseek64(fd,0,SEEK_CUR)-off)*100/len);
  }
  close(out);if(h[2])break;
 }
 gzclose(g);
 if(ok){snprintf(path,sizeof path,"%s/%s",base,marker);int f=creat(path,0600);if(f>=0)close(f);}
 return ok;
}
static void *install(void *arg){
 state=(unpack(arg,"ready","desktop.gz")&&!abort_install&&unpack(arg,"x11-04","x11.gz")&&!abort_install&&unpack(arg,"keys-05","keys.gz")&&!abort_install&&unpack(arg,"repo-06","repo.gz")&&!abort_install&&unpack(arg,"fix-065","fix.gz")&&!abort_install&&unpack(arg,"modes-066","modes.gz")&&!abort_install&&unpack(arg,"nscde-067","upstream.gz"))?1:-1;
 return NULL;
}
static void start(void){
 char path[700],root[640],bin[640],loader[700],libs[700],tmp[700];
 snprintf(root,sizeof root,"%s/root",base);
 snprintf(path,sizeof path,"%s/root/.icewm",root);mkdir(path,0700);
 strcat(path,"/menu");menu(path,root);
 snprintf(bin,sizeof bin,"%s/proot",base);
 snprintf(loader,sizeof loader,"PROOT_LOADER=%s/loader",base);
 snprintf(libs,sizeof libs,"LD_LIBRARY_PATH=%s",base);
 snprintf(tmp,sizeof tmp,"PROOT_TMP_DIR=%s",base);
 char *env[]={loader,libs,tmp,"PROOT_NO_SECCOMP=1","PATH=/system/bin",NULL};
 // Mount only Android runtime paths. The Termux prefix is entirely private.
 char uid[64],gid[64];snprintf(uid,sizeof uid,"ANDE_UID=%u",(unsigned)getuid());
 snprintf(gid,sizeof gid,"ANDE_GID=%u",(unsigned)getgid());
 char *args[48]={bin,"--kill-on-exit","-0","-r",root,"-b","/dev","-b","/proc"};
 int n=9;
 char *mounts[]={"/system","/apex","/linkerconfig","/vendor","/product","/system_ext","/odm",NULL};
 for(int j=0;mounts[j];j++)if(!access(mounts[j],F_OK)){args[n++]="-b";args[n++]=mounts[j];}
 char *rest[]={"-w","/root","/bin/busybox","env","-i",uid,gid,"/bin/sh","-c",ande_session,"/session",NULL};
 memcpy(args+n,rest,sizeof rest);
 unlink(sockname);unlink(action);unlink(stopfile);
 int log=open(logpath,O_CREAT|O_TRUNC|O_WRONLY,0600);
 if(log<0){state=-2;return;}
 if(make_authority(root)){
  dprintf(log,"ANDE: cannot create session cookie: %s\n",strerror(errno));
  close(log);state=-2;return;
 }
 child=fork();
 if(!child){
  setpgid(0,0);dup2(log,1);dup2(log,2);close(log);
  execve(bin,args,env);perror("ANDE: launching proot");_exit(127);
 }
 close(log);state=child>0?2:-2;
}
static int connect_display(void){
 struct sockaddr_un addr={.sun_family=AF_UNIX};
 if(strlen(sockname)>=sizeof addr.sun_path)return -1;
 strcpy(addr.sun_path,sockname);
 int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);
 if(fd<0)return -1;
 struct timeval tv={3,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);
 setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);
 if(connect(fd,(void*)&addr,sizeof addr)||!handshake(fd,fd)){close(fd);return -1;}
 return fd;
}
