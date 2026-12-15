#include "authority.h"
#include <assert.h>
int main(int argc,char **argv){
 assert(argc==2);
 char name[800];snprintf(name,sizeof name,"%s/tmp/ande.Xauthority",argv[1]);
 unsigned char last[46],record[46];
 for(int i=0;i<50;i++){
  assert(make_authority(argv[1])==0);
  struct stat st;assert(stat(name,&st)==0&&st.st_size==46&&(st.st_mode&0777)==0600);
  FILE *f=fopen(name,"rb");assert(f&&fread(record,1,46,f)==46);fclose(f);
  if(i)assert(memcmp(last+30,record+30,16));
  memcpy(last,record,46);
 }
 puts("PASS: 50 private, rotating Xauthority records");
}
