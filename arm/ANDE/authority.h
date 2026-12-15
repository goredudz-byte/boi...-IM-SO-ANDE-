#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>

// Xauthority uses big-endian length-prefixed fields. FamilyWild works with
// the Android and PRoot hostnames. Keep the cookie private to the app.
static int make_authority(const char *root){
 static const unsigned char prefix[] =
   "\xff\xff" "\0\0" "\0\2" "37" "\0\022" "MIT-MAGIC-COOKIE-1" "\0\020";
 unsigned char record[sizeof(prefix)-1+16];
 memcpy(record,prefix,sizeof(prefix)-1);
 int randomfd=open("/dev/urandom",O_RDONLY|O_CLOEXEC);
 if(randomfd<0)return -1;
 size_t i=sizeof(prefix)-1;
 while(i<sizeof(record)){
  ssize_t n=read(randomfd,record+i,sizeof(record)-i);
  if(n<0&&errno==EINTR)continue;
  if(n<=0){int e=n?errno:EIO;close(randomfd);errno=e;return -1;}
  i+=n;
 }
 close(randomfd);
 char tmp[800],dest[800];
 if(snprintf(tmp,sizeof tmp,"%s/tmp/.ande-XXXXXX",root)>=(int)sizeof tmp ||
    snprintf(dest,sizeof dest,"%s/tmp/ande.Xauthority",root)>=(int)sizeof dest){
  errno=ENAMETOOLONG;return -1;
 }
 int fd=mkstemp(tmp);
 if(fd<0)return -1;
 i=0;
 while(i<sizeof record){
  ssize_t n=write(fd,record+i,sizeof(record)-i);
  if(n<0&&errno==EINTR)continue;
  if(n<=0){int e=n?errno:EIO;close(fd);unlink(tmp);errno=e;return -1;}
  i+=n;
 }
 if(close(fd)||rename(tmp,dest)){int e=errno;unlink(tmp);errno=e;return -1;}
 return 0;
}
