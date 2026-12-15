from pathlib import Path
import struct,gzip,sys,subprocess,os,tempfile,zipfile
apk=Path(sys.argv[1])
intel='intel' in str(apk) or 'x86_64' in str(apk)
with tempfile.TemporaryDirectory() as tmp:
 r=Path(tmp);seen=set()
 for asset in ['desktop','x11','modes','upstream']:
  with gzip.open(zipfile.ZipFile(apk).open('assets/'+asset+'.gz') if apk.is_file() else apk/(asset+'.gz')) as f:
   sz=0
   while True:
    h=f.read(12)
    n,t,s=struct.unpack('<III',h)
    if not n:break
    p=f.read(n).decode();sz+=s
    if p.startswith('root/'):p=p[5:]
    if asset=='upstream':
     assert p not in seen and len(p)<800 and '..' not in p.split('/'),p
    seen.add(p)
    if intel and t and (p.endswith(('/nscde','/ksh93','/fpclock','/colorpicker','/cpp','/cc1','/python3.12','/magick','/xdpyinfo','/getdpi','/FvwmCommand')) or '.so' in p or p.startswith('usr/lib/python3.12/')):
     dst=r/p;dst.parent.mkdir(parents=True,exist_ok=True)
     if t!=1:dst.write_bytes(f.read(s));dst.chmod(0o755);continue
    if intel and t==0 and '.so' in p and p.startswith(('usr/lib/','lib/')):
     dst=r/p;dst.parent.mkdir(parents=True,exist_ok=True)
     link=f.read(s).decode()
     if not dst.exists() and not dst.is_symlink():dst.symlink_to(str(r/link[1:]) if link.startswith('/') else link)
     continue
    f.seek(s,1)
   print(asset,sz,flush=True)
 for p in ['usr/bin/nscde','usr/bin/ksh93','bin/ksh93','usr/bin/FvwmCommand','usr/bin/cpp','usr/share/NsCDE/fvwm/Main.fvwmconf','usr/share/NsCDE/fvwm/FrontPanel.fvwm2.fvwmconf','usr/lib/python3.12/site-packages/PyQt5/QtGui.abi3.so','usr/bin/xrdb','usr/bin/xdpyinfo','usr/bin/xterm']:
  assert p in seen,p
 if intel:
  ld=str(r/'lib/ld-musl-x86_64.so.1')
  musl=[ld,'--library-path',str(r/'lib')+':'+str(r/'usr/lib')]
  glibc=[r/'lib/x86_64-linux-gnu/ld-linux-x86-64.so.2','--library-path',r/'lib/x86_64-linux-gnu',r/'bin/ksh93']
  subprocess.run(glibc+[r/'usr/bin/nscde','-V'],check=True)
  subprocess.run(glibc+[r/'usr/lib/x86_64-linux-gnu/NsCDE/getdpi'],env=dict(os.environ,DPI='96'),check=True)
  for p in ['usr/bin/FvwmCommand','usr/bin/cpp','usr/bin/magick','usr/bin/xdpyinfo','usr/lib/x86_64-linux-gnu/NsCDE/Linux_x86_64/fpclock','usr/lib/x86_64-linux-gnu/NsCDE/Linux_x86_64/colorpicker']:
   z=subprocess.run(musl+['--list',r/p],capture_output=True)
   if z.returncode:print(p,z.stderr[:350])
  z=subprocess.run(musl+[r/'usr/bin/python3.12','-c','import yaml,xdg,psutil;from PyQt5 import QtCore,QtGui; print(QtCore.qVersion(),QtGui.QImage(20,20,4).width())'],env=dict(os.environ,PYTHONHOME=str(r/'usr')),capture_output=True)
  print(z.stdout,z.stderr[-650:])
