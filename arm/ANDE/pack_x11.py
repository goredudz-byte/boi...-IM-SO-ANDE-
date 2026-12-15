from pathlib import Path
import gzip,struct,os,shutil
seen=set()
with gzip.open('assets/desktop.gz') as f:
 while True:
  n,t,s=struct.unpack('<III',f.read(12))
  if not n:break
  seen.add(f.read(n).decode())
  f.seek(s,1)
with gzip.open('assets/x11.gz','wb',compresslevel=3) as out:
 def add(dest,f):
  if dest in seen:return
  name=dest.encode()
  link=f.is_symlink()
  mode=0 if link else 1 if f.is_dir() else 2 if f.stat().st_mode&73 else 3
  data=os.readlink(f).encode() if link else b''
  size=len(data) if mode<2 else f.stat().st_size
  out.write(struct.pack('<III',len(name),mode,size)+name+data)
  if mode>=2:
   with f.open('rb') as src: shutil.copyfileobj(src,out)
 for f in sorted(Path('root').rglob('*')):
  p=str(f)
  if p in ['root/usr/bin/adb','root/usr/bin/scrcpy','root/usr/share/scrcpy','root/usr/share/scrcpy/scrcpy-server'] or (p.startswith(('root/usr/lib/','root/lib/')) and not p.startswith(('root/lib/apk/','root/usr/lib/python','root/usr/lib/perl'))):
   if f.is_dir() or '.so' in f.name or 'scrcpy' in p or p.endswith('/adb'):add(p,f)
 add('root/xapp',Path('xapp'))
 out.write(bytes(12))
