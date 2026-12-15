import gzip,hashlib,struct,sys,zipfile,posixpath
from pathlib import Path
abi=sys.argv[1]
sha={'aarch64':'0a8e54d74183e906585d81e00fb12366b0ded42deb1ff19d43ca3250cb5d1639','x86_64':'bc203962f5e4ce5d2874ad4ec8cbec645b1de46fd2c6d638e6cfa4384edde51b'}
archive=Path('../../'+abi+'.zip')
if not archive.exists() or hashlib.sha256(archive.read_bytes()).hexdigest()!=sha[abi]:
 raise SystemExit('Missing or incorrect Termux ZIP. Run bootstrap.sh from the archive root.')
seen=set()
base='root/data/data/com.termux/files'
prefix=base+'/usr'
with zipfile.ZipFile(archive) as z,gzip.open('assets/repo.gz','wb',compresslevel=5) as out:
 def add(name,t,data=b''):
  assert name.startswith('root/') and posixpath.normpath(name)==name,name
  if name in seen:
   assert t==1,name
   return
  parent=posixpath.dirname(name)
  if parent!='root' and parent not in seen:add(parent,1)
  seen.add(name)
  encoded=name.encode()
  out.write(struct.pack('<III',len(encoded),t,len(data))+encoded+data)
 for p in ['system','apex','vendor','product','linkerconfig','system_ext','odm','sys']:add('root/'+p,1)
 add('root/usr/local/bin/ande',2,Path('ande-cli').read_bytes())
 add('root/opt/ande/packages.sh',3,Path('packages.sh').read_bytes())
 add(base+'/home',1)
 for item in z.infolist():
  if item.filename=='SYMLINKS.txt':continue
  name=prefix+'/'+item.filename.rstrip('/')
  mode=1 if item.is_dir() else 2 if ((item.external_attr>>16)&0o111) else 3
  data=z.read(item)
  if item.filename=='etc/apt/sources.list':
   data=b'deb https://packages.termux.dev/apt/termux-main/ stable main\n'
  add(name,mode,data)
 for line in z.read('SYMLINKS.txt').decode().splitlines():
  target,link=line.split('←')
  add(prefix+'/'+link.removeprefix('./'),0,target.encode())
 add(prefix+'/tmp/.X11-unix',0,b'/tmp/.X11-unix')
 out.write(bytes(12))
print('Termux entries',len(seen))
# Separate update overlay preserves already-installed packages and home.
with zipfile.ZipFile(archive) as z,gzip.open('assets/fix.gz','wb') as out:
 stage=z.read('etc/termux/termux-bootstrap/second-stage/termux-bootstrap-second-stage.sh')
 assert stage.count(b'id -u 2>&1')==1
 stage=stage.replace(b'id -u 2>&1',b'id -u')
 seen={'root','root/opt','root/opt/ande','root/usr','root/usr/local','root/usr/local/bin'}
 add('root/opt/ande/stage.sh',3,stage)
 add('root/opt/ande/packages.sh',3,Path('packages.sh').read_bytes())
 add('root/usr/local/bin/ande',2,Path('ande-cli').read_bytes())
 import tarfile
 fetch=next(Path('cache/community',abi).glob('fastfetch-2.44.0-r0.apk'))
 assert hashlib.sha256(fetch.read_bytes()).hexdigest()+' '+str(fetch)+' ' in Path('downloads.lock').read_text()
 import io
 with tarfile.open(fileobj=io.BytesIO(gzip.decompress(fetch.read_bytes())),mode='r:',ignore_zeros=True) as pkg:
  add('root/usr/bin/fastfetch',2,pkg.extractfile('usr/bin/fastfetch').read())
 add('root/usr/local/bin/fastfetch',2,Path('fastfetch').read_bytes())
 for p in ['ande-keys','xapp','sbridge']:add('root/'+p,2,Path(p).read_bytes())
 out.write(bytes(12))
