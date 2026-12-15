import gzip,struct,pathlib
with gzip.open("assets/keys.gz","wb") as f:
 for n in ['ande-keys','sbridge','xapp']:
  name=('root/'+n).encode()
  data=pathlib.Path(n).read_bytes()
  f.write(struct.pack('<III',len(name),2,len(data))+name+data)
 f.write(bytes(12))
