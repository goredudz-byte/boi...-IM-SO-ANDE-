import sys,os,hashlib,subprocess,gzip,tarfile,io,struct,tempfile
from pathlib import Path
arch=sys.argv[1]
triple=arch+'-linux-gnu'
seen=set()
for asset in ('desktop','x11','modes'):
 with gzip.open('assets/'+asset+'.gz') as f:
  while True:
   n,t,s=struct.unpack('<III',f.read(12))
   if not n:break
   seen.add(f.read(n).decode())
   f.seek(s,1)
with gzip.open('assets/upstream.gz','wb',compresslevel=3) as out:
 def add(p,t,b=b''):
  if p in seen:return
  assert p.startswith('root/') and '..' not in p.split('/') and len(p.encode())<800,p
  par=p.rsplit('/',1)[0]
  if par!='root':add(par,1)
  seen.add(p)
  out.write(struct.pack('<III',len(p.encode()),t,len(b))+p.encode()+b)
 for line in Path('upstream.lock').read_text().splitlines():
  sha,fn,url=line.split()
  file=Path(fn)
  assert hashlib.sha256(file.read_bytes()).hexdigest()==sha
  if fn.endswith('.deb'):
   with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(['dpkg-deb','-x',fn,tmp],check=True)
    for f in sorted(Path(tmp).rglob('*')):
     p=str(f.relative_to(tmp))
     if file.name.startswith('libc6_') and not (f.name in ('libm.so.6','libc.so.6','libnss_files.so.2') or f.name.startswith('ld-linux-') or 'share/doc/libc6/' in p):continue
     if f.is_symlink():add('root/'+p,0,os.readlink(f).encode())
     elif f.is_file():
      data=f.read_bytes()
      if '/NsCDE/Linux_' in p and f.name in ('XOverrideFontCursor.so','colorpicker','fpclock'):data=Path(f.name).read_bytes()
      if p.endswith('/fvwm/Menus.fvwmconf'):
       data+=b'\n# ANDE launcher integration\nRead /opt/ande/AndroidMenu\n'
      if p.endswith('/fvwm/Style.fvwmconf'):data+=b'\nStyle AndeKeys NeverFocus, !FPGrabFocus, StaysOnTop, Sticky, UsePPosition\n'
      add('root/'+p,2 if f.stat().st_mode&73 else 3,data)
   continue
  with tarfile.open(fileobj=io.BytesIO(gzip.decompress(file.read_bytes())),mode='r:',ignore_zeros=True) as pkg:
   for item in pkg:
    p=item.name
    if not p.startswith(('usr/','lib/','etc/','bin/')) or 'root/'+p in seen:continue
    if file.name.startswith('gcc-') and p!='usr/bin/cpp' and not p.endswith('/cc1'):continue
    if p.startswith(('usr/share/man/','usr/share/doc/','usr/share/locale/','usr/share/icons/','usr/include/','lib/apk/','usr/lib/perl','usr/share/perl')) or p.endswith(('.a','.pyc','.pyi')):continue
    if '/PyQt5/Qt' in p and not p.endswith(('QtCore.abi3.so','QtGui.abi3.so','QtWidgets.abi3.so','QtSvg.abi3.so')):continue
    if item.issym():add('root/'+p,0,item.linkname.encode())
    elif item.isfile() or item.islnk():add('root/'+p,2 if item.mode&73 else 3,pkg.extractfile(item).read())
 add('root/usr/bin/ksh93',0,b'/bin/ksh93')
 add('root/bin/ksh',0,b'/bin/ksh93')
 add('root/usr/bin/ksh',0,b'/bin/ksh93')
 add('root/opt/ande/AndroidMenu',3,Path('AndroidMenu').read_bytes())
 for p in ['usr/bin/nscde','usr/bin/ksh93','bin/ksh93','usr/bin/python3','usr/bin/FvwmCommand','usr/bin/cpp','usr/share/NsCDE/fvwm/Main.fvwmconf','usr/lib/'+triple+'/NsCDE/bootstrap','usr/lib/'+triple+'/NsCDE/scripts/StyleMgr','usr/lib/python3.12/site-packages/PyQt5/QtGui.abi3.so']:assert 'root/'+p in seen,p
 out.write(bytes(12))
