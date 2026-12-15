import gzip,struct,zipfile,sys,os,hashlib,subprocess
from pathlib import Path
apk=Path(sys.argv[1])
abi='x86_64' if 'x86_64' in apk.name else 'aarch64'
prefix='root/data/data/com.termux/files/usr/'
with zipfile.ZipFile(apk) as z:
 assert z.getinfo("assets/repo.gz").compress_type==0
 with gzip.open(z.open("assets/repo.gz")) as f:
  files={}
  while True:
   n,t,s=struct.unpack('<III',f.read(12))
   if not n:break
   p=f.read(n).decode()
   assert p not in files and p.startswith("root/") and '..' not in p.split('/')
   b=f.read(s)
   if b.startswith(b'\x7fELF'):
    assert b[18:20]==(b'\x3e\0' if abi=='x86_64' else b'\xb7\0'),p
   files[p]=(t,b)
  assert not f.read(1)
  for p in ['bin/apt-get','bin/apt-cache','bin/dpkg','bin/dpkg-query','bin/bash','bin/flock','lib/apt/methods/http','bin/gpgv']:
   assert files[prefix+p][0]==2,p
  assert files['root/usr/local/bin/ande'][0]==2
  assert files[prefix+'etc/apt/sources.list'][1]==b'deb https://packages.termux.dev/apt/termux-main/ stable main\n'
  assert files[prefix+'lib/apt/methods/https']==(0,b'http')
  assert files[prefix+'etc/apt/trusted.gpg.d/termux-autobuilds.gpg'][0]==0
  assert files[prefix+'share/termux-keyring/termux-autobuilds.gpg'][1]
  assert files[prefix+'var/lib/dpkg/status'][1].count(b'Status: install ok installed')>50
  print(abi,len(files),'verified package runtime entries')
with zipfile.ZipFile(apk) as z,gzip.open(z.open("assets/fix.gz")) as f:
 overlay={}
 while True:
  n,t,s=struct.unpack('<III',f.read(12))
  if not n:break
  p=f.read(n).decode()
  overlay[p]=f.read(s)
 assert overlay['root/usr/bin']==b'' and overlay['root/usr/bin/fastfetch'][:4]==b'\x7fELF'
 assert set(overlay)=={'root/usr/bin','root/usr/bin/fastfetch','root/usr/local/bin/fastfetch','root/ande-keys','root/xapp','root/sbridge','root/usr/local/bin/ande','root/opt/ande/packages.sh','root/opt/ande/stage.sh'}
 assert b'bash /opt/ande/stage.sh' in overlay['root/opt/ande/packages.sh']
 stage=overlay['root/opt/ande/stage.sh']
 raw=files[prefix+'etc/termux/termux-bootstrap/second-stage/termux-bootstrap-second-stage.sh'][1]
 assert stage==raw.replace(b'id -u 2>&1',b'id -u')
 def test(script,uid):
  func=script.split(b'ensure_running_with_termux_uid() {',1)[1].split(b'\n}',1)[0]
  code='''log_error(){ echo "$*" >&2; }
id(){ echo 'WARNING: linker: Warning: failed to find generated linker configuration from "/linkerconfig/ld.config.txt"' >&2; echo "$1" | sed "s/-u/$MOCK/"; }
TERMUX__UID=10328
check(){ '''+func.decode()+'\n}\ncheck\n'
  return subprocess.run(['bash','-c',code],env=dict(os.environ,MOCK=uid),capture_output=True).returncode
 assert test(raw,'10328')!=0 and test(stage,'10328')==0
 assert test(stage,'10329')!=0 and test(stage,'broken')!=0
 print('PASS noisy UID regression, mismatch rejection and upgrade file allowlist')
