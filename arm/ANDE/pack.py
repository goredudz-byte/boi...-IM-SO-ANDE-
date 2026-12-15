from pathlib import Path
import gzip,struct,os,shutil
with gzip.open('assets/desktop.gz','wb',compresslevel=3) as out:
 def add(dest,f):
  name=dest.encode()
  link=f.is_symlink()
  mode=0 if link else 1 if f.is_dir() else 2 if f.stat().st_mode&73 else 3
  data=os.readlink(f).encode() if link else b''
  size=len(data) if mode<2 else f.stat().st_size
  out.write(struct.pack('<III',len(name),mode,size)+name+data)
  if mode>=2:
   with f.open('rb') as src: shutil.copyfileobj(src,out)
 d=Path('../deps/data/data/com.termux/files/usr')
 for n,s in [('proot','bin/proot'),('loader','libexec/proot/loader'),('libandroid-shmem.so','lib/libandroid-shmem.so'),('libtalloc.so.2','lib/libtalloc.so.2.5.0')]: add(n,d/s)
 add('root',Path('root'))
 for f in sorted(Path('root').rglob('*')):
  if str(f).startswith(('root/usr/lib/perl5','root/usr/share/perl5')):continue
  add(str(f),f)
 for n in ('session','request'):add('root/'+n,Path(n))
 out.write(bytes(12))
