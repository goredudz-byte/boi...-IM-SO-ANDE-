from pathlib import Path
import gzip,hashlib,io,tarfile,struct
seen=set()
for asset in ('desktop','x11'):
 with gzip.open('assets/'+asset+'.gz') as f:
  while True:
   n,t,s=struct.unpack('<III',f.read(12))
   if not n:break
   seen.add(f.read(n).decode())
   f.seek(s,1)
with gzip.open('assets/modes.gz','wb',compresslevel=4) as out:
 def add(p,t,b):
  if p in seen:return
  assert p.startswith('root/') and '..' not in p.split('/')
  par=p.rsplit('/',1)[0]
  if par!='root':add(par,1,b'')
  seen.add(p)
  out.write(struct.pack('<III',len(p.encode()),t,len(b))+p.encode()+b)
 for line in Path('modes.lock').read_text().splitlines():
  sha,fn,url=line.split()
  data=Path(fn).read_bytes()
  assert hashlib.sha256(data).hexdigest()==sha
  with tarfile.open(fileobj=io.BytesIO(gzip.decompress(data)),mode='r:',ignore_zeros=True) as pkg:
   for item in pkg:
    p=item.name
    if not (p.startswith(('usr/libexec/fvwm/','usr/share/fvwm/','usr/bin/fvwm')) or (p.startswith(('lib/','usr/lib/')) and '.so' in p) or p in ['usr/bin/xprop','usr/bin/xset','usr/bin/xrefresh','usr/bin/xdotool']):continue
    if item.issym():add('root/'+p,0,item.linkname.encode())
    elif item.isfile() or item.islnk():add('root/'+p,2 if item.mode&73 else 3,pkg.extractfile(item).read())
 ns=Path('../../nscde')
 for f in sorted(ns.rglob('*')):
  if f.is_file():add('root/opt/nscde/'+str(f.relative_to(ns)),3,f.read_bytes())
 for p in ['usr/bin/fvwm','usr/libexec/fvwm/2.7.0/FvwmButtons','opt/nscde/Main','opt/nscde/FrontPanel']:assert 'root/'+p in seen
 out.write(bytes(12))
