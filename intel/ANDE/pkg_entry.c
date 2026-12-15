// Alpine entry point. Termux package management runs with the real Android
// application identity, not the desktop's simulated root identity.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#define BASE "/data/data/com.termux/files"
#define PREFIX BASE "/usr"
#include <sys/wait.h>
// Keep prompts immediate and suppress only duplicates of this Bionic warning.
static void filter(int fd){
 static const char noise[]="WARNING: linker: Warning: failed to find generated linker configuration from \"/linkerconfig/ld.config.txt\"\n";
 char buf[4096];size_t matched=0;int seen=0;ssize_t n;
 while((n=read(fd,buf,sizeof buf))!=0){
  if(n<0){if(errno==EINTR)continue;break;}
  for(ssize_t i=0;i<n;i++){
   if(buf[i]==noise[matched]){
    if(++matched==sizeof noise-1){
     if(!seen)fputs(noise,stderr);
     seen=1;matched=0;
    }
   }else{
    if(matched)fwrite(noise,1,matched,stderr);
    matched=0;fputc(buf[i],stderr);
   }
  }
  fflush(stderr);
 }
 if(matched)fwrite(noise,1,matched,stderr);
}
static void monitor(void){
 int p[2];if(pipe(p))return;
 pid_t pid=fork();
 if(pid==0){close(p[0]);dup2(p[1],2);close(p[1]);return;}
 close(p[1]);if(pid<0){close(p[0]);return;}
 filter(p[0]);close(p[0]);int status;
 while(waitpid(pid,&status,0)<0)if(errno!=EINTR)exit(1);
 exit(WIFEXITED(status)?WEXITSTATUS(status):128+WTERMSIG(status));
}
static unsigned identity(const char *name){
 char *s=getenv(name),*end;unsigned long id=s?strtoul(s,&end,10):0;
 if(!id||id>2147483647UL||*end){fprintf(stderr,"ande: missing Android identity. Restart ANDE.\n");exit(1);}
 return (unsigned)id;
}
int main(int argc,char **argv){
 unsigned uid=identity("ANDE_UID"),gid=identity("ANDE_GID");
 if((getegid()!=gid&&setgid(gid))||(geteuid()!=uid&&setuid(uid))||getuid()!=uid||geteuid()!=uid){
  fprintf(stderr,"ande: cannot restore the unprivileged app identity.\n");return 1;
 }
 setenv("PREFIX",PREFIX,1);setenv("TERMUX_PREFIX",PREFIX,1);
 setenv("HOME",BASE "/home",1);setenv("TMPDIR",PREFIX "/tmp",1);
 setenv("PATH",PREFIX "/bin:/system/bin:/usr/local/bin",1);
 setenv("SHELL",PREFIX "/bin/bash",1);setenv("TERMUX_PACKAGE_MANAGER","apt",1);
 setenv("ANDROID_ROOT","/system",1);setenv("ANDROID_DATA","/data",1);
 setenv("ANDROID_RUNTIME_ROOT","/apex/com.android.runtime",1);
 setenv("ANDROID_TZDATA_ROOT","/apex/com.android.tzdata",1);
 setenv("ANDROID_I18N_ROOT","/apex/com.android.i18n",1);
 setenv("TERMUX__UID",getenv("ANDE_UID"),1);
 setenv("SSL_CERT_FILE",PREFIX "/etc/tls/cert.pem",1);
 unsetenv("LD_PRELOAD");unsetenv("LD_LIBRARY_PATH");
 unsetenv("USER");unsetenv("LOGNAME");unsetenv("APT_CONFIG");
 char **args=calloc(argc+3,sizeof(char*));if(!args)return 1;
 args[0]=PREFIX "/bin/bash";args[1]="/opt/ande/packages.sh";
 for(int i=1;i<argc;i++)args[i+1]=argv[i];
 if(argc>1&&strcmp(argv[1],"shell")&&strcmp(argv[1],"run"))monitor();
 execv(args[0],args);perror("ande: Termux bash");return 1;
}
