import gzip,struct,zipfile,sys,re,subprocess
from pathlib import Path
file=sys.argv[1]
arch='x86_64' if 'x86_64' in file else 'aarch64'
seen={}
with zipfile.ZipFile(file) as z:
 assert not z.getinfo('assets/modes.gz').compress_type
 for asset in ['desktop','x11','modes']:
  with gzip.open(z.open('assets/'+asset+'.gz')) as f:
   while True:
    n,t,size=struct.unpack('<III',f.read(12))
    if not n:break
    name=f.read(n).decode()
    if asset=='modes':assert len(name)<810 and '..' not in name.split('/') and name.startswith('root/')
    seen[name]=(t,f.read(size))
for name in ('root/usr/bin/fvwm','root/usr/libexec/fvwm/2.7.0/FvwmButtons'):
 t,b=seen[name]; assert t==2 and b[18:20]==(b'\x3e\0' if arch=='x86_64' else b'\xb7\0')
for icon in re.findall('Icon (NsCDE/[^, ]+)',seen['root/opt/nscde/FrontPanel'][1].decode()):
 assert 'root/opt/nscde/icons/'+icon in seen,icon
print(arch,'PASS FVWM, FvwmButtons, panel icons and asset paths')
if arch=='x86_64':
 import tempfile
 with tempfile.TemporaryDirectory() as tmp:
  d=Path(tmp)
  for p,(t,b) in seen.items():
   if (p.startswith(('root/lib/','root/usr/lib/')) and '.so' in p) or p.endswith(('/fvwm','/FvwmButtons')):
    if t==2 or t==3:
     dest=d/Path(p).name;dest.write_bytes(b);dest.chmod(0o755)
    if not t:
     dest=d/Path(p).name
     if not dest.is_symlink() and not dest.exists():dest.symlink_to(Path(b.decode()).name)
  for binary in ['fvwm','FvwmButtons']:
   subprocess.run([d/'ld-musl-x86_64.so.1','--library-path',d,'--list',d/binary],check=True,stdout=subprocess.DEVNULL)
  print('PASS x86_64 dynamic dependencies from APK')
