import zipfile,gzip,struct,sys,os
with zipfile.ZipFile(sys.argv[1]) as apk:
 assert not apk.testzip()
 assert apk.getinfo("assets/desktop.gz").compress_type==0
 files={}
 for name in ("assets/desktop.gz","assets/x11.gz"):
  assert apk.getinfo(name).compress_type==0
  with gzip.open(apk.open(name)) as f:
   while True:
    n,t,s=struct.unpack('<III',f.read(12))
    if not n:break
    path=f.read(n).decode()
    assert '..' not in path.split('/') and not path.startswith('/') and path not in files,path
    if '/' in path:assert files[os.path.dirname(path)]==1,path
    files[path]=t
    if t==2 and s>=64:
     head=f.read(64);s-=64
     if head.startswith(b'\x7fELF'):assert head[18:20]==b'\xb7\0',path
    while s:
     b=f.read(min(65536,s));assert b;s-=len(b)
   assert not f.read(1)
  for p in ('proot','loader','root/usr/bin/Xvnc','root/bin/busybox','root/usr/bin/icewm','root/usr/bin/xfe','root/usr/bin/xterm','root/usr/bin/xauth','root/usr/bin/xsetroot'):
   assert files[p]==2,p
  print('Verified',len(files),'entries')
 for p in ("root/usr/bin/adb","root/usr/bin/scrcpy","root/usr/share/scrcpy/scrcpy-server","root/xapp"):
  assert p in files,p
