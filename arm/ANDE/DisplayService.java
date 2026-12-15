package org.ande.desktop;
import android.content.Context;
import android.net.LocalServerSocket;
import android.net.LocalSocket;
import android.os.*;
import android.util.Log;
import java.io.*;
import java.util.*;
import java.util.concurrent.*;
import java.security.SecureRandom;

// Shizuku user service. Accepts stream pipes or a checked launcher component.
// No command, executable path, network destination or options come from the caller.
public final class DisplayService extends Binder {
 public static final String TOKEN="org.ande.desktop.Display";
 private final Context context;
 private final String apk;
 private final int appUid;
 private final Set<Session> running=Collections.newSetFromMap(new ConcurrentHashMap<Session,Boolean>());
 private final ScheduledExecutorService timer=Executors.newSingleThreadScheduledExecutor();
 public DisplayService(Context context){
  this.context=context;apk=context.getPackageCodePath();try{appUid=context.getPackageManager().getApplicationInfo("org.ande.desktop",0).uid;}
  catch(Exception e){throw new IllegalStateException("ANDE identity unavailable",e);}
 }
 // A fixed Android launcher action. Never accept an intent, flags or command line.
 private String freeform(String pkg,String cls){
  if(pkg==null||cls==null||pkg.equals("org.ande.desktop")||
     !pkg.matches("[A-Za-z][A-Za-z0-9_.]{0,254}")||
     !cls.matches("[A-Za-z_$][A-Za-z0-9_.$]{0,510}"))return "Invalid launcher";
  long token=Binder.clearCallingIdentity();
  java.lang.Process child=null;
  try{
   android.content.Intent q=new android.content.Intent(android.content.Intent.ACTION_MAIN)
     .addCategory(android.content.Intent.CATEGORY_LAUNCHER).setPackage(pkg);
   boolean allowed=false;
   for(android.content.pm.ResolveInfo ri:context.getPackageManager().queryIntentActivities(q,0)){
    android.content.pm.ActivityInfo ai=ri.activityInfo;
    if(ai!=null&&ai.exported&&ai.enabled&&ai.applicationInfo.enabled&&ai.permission==null&&
       pkg.equals(ai.packageName)&&cls.equals(ai.name)){allowed=true;break;}
   }
   if(!allowed)return "Not an ordinary launcher activity";
   child=new ProcessBuilder("/system/bin/am","start","--user",Integer.toString(appUid/100000),
    "--windowingMode","5","-a","android.intent.action.MAIN","-c","android.intent.category.LAUNCHER",
    "-f","0x10200000","-n",pkg+"/"+cls).redirectErrorStream(true).start();
   if(!child.waitFor(5,TimeUnit.SECONDS))return "Android launch timed out";
   try(BufferedReader reader=new BufferedReader(new InputStreamReader(child.getInputStream()))){
    String line;
    while((line=reader.readLine())!=null)
     if(line.contains("Error:")||line.contains("Exception")||line.startsWith("Error type"))return "Android rejected window mode";
   }
   return child.exitValue()==0?null:"Window launch unavailable";
  }catch(Exception ex){Log.w("ANDE","Freeform launch",ex);return "Window launch failed";}
  finally{if(child!=null)child.destroy();Binder.restoreCallingIdentity(token);}
 }
 @Override protected boolean onTransact(int code,Parcel data,Parcel reply,int flags)throws RemoteException{
  if(code==16777115){for(Session s:running)s.close();System.exit(0);return true;}
  if(code!=1&&code!=2)return super.onTransact(code,data,reply,flags);
  data.enforceInterface(TOKEN);
  if(Binder.getCallingUid()!=appUid)throw new SecurityException("ANDE only");
  if(code==2){
   String error=freeform(data.readString(),data.readString());
   reply.writeNoException();reply.writeString(error);return true;
  }
  ParcelFileDescriptor v=ParcelFileDescriptor.CREATOR.createFromParcel(data);
  ParcelFileDescriptor c=ParcelFileDescriptor.CREATOR.createFromParcel(data);
  ParcelFileDescriptor back=ParcelFileDescriptor.CREATOR.createFromParcel(data);
  Session s=new Session(v,c,back);
  String error=null;
  try{
   synchronized(running){
    if(running.size()>=4)throw new IOException("Four displays already open");
    running.add(s);
   }
   s.start();
   if(!s.ready.await(9,TimeUnit.SECONDS))throw new IOException("Timed out waiting for scrcpy sockets");
   if(!s.connected)throw new IOException("Server startup failed");
  }catch(Exception ex){error=ex.toString()+" "+s.detail;Log.e("ANDE","Display service",ex);s.close();}
  reply.writeNoException();reply.writeString(error);return true;
 }
 final class Session {
  final ParcelFileDescriptor[] fds;
  final CountDownLatch ready=new CountDownLatch(1);
  volatile boolean connected;
  volatile String detail="";
  final LocalSocket[] sockets=new LocalSocket[2];
  LocalServerSocket listener;java.lang.Process proc;
  boolean closed;
  Session(ParcelFileDescriptor... descriptors){fds=descriptors;}
  synchronized void start()throws Exception{
   String id=String.format(Locale.ROOT,"%08x",new SecureRandom().nextInt(Integer.MAX_VALUE));
   listener=new LocalServerSocket("scrcpy_"+id);
   ProcessBuilder pb=new ProcessBuilder("/system/bin/app_process","/","com.genymobile.scrcpy.Server","3.2",
     "scid="+id,"new_display=720x480/120","audio=false","clipboard_autosync=false","cleanup=false",
     "video_bit_rate=2500000","max_fps=30","vd_system_decorations=false","power_on=false");
   pb.environment().put("CLASSPATH",apk);pb.redirectErrorStream(true);
   proc=pb.start();
   new Thread(()->{
    try(BufferedReader in=new BufferedReader(new InputStreamReader(proc.getInputStream()))){
     String line;while((line=in.readLine())!=null){
      Log.i("ANDE-Display",line);
      if(detail.length()<280)detail=(detail+" "+line).substring(0,Math.min(320,detail.length()+1+line.length()));
     }
     proc.waitFor();
    }catch(Exception ignored){}finally{close();}
   }).start();
   ScheduledFuture<?> timeout=timer.schedule(this::close,15,TimeUnit.SECONDS);
   new Thread(()->{
    try{
     for(int i=0;i<2;i++){
      LocalSocket local=listener.accept();
      if(local.getPeerCredentials().getUid()!=android.os.Process.myUid()){local.close();throw new SecurityException("Unexpected display peer");}
      synchronized(this){if(closed){local.close();return;}sockets[i]=local;}
      pump(local.getInputStream(),new FileOutputStream(fds[i].getFileDescriptor()));
      if(i==1)pump(new FileInputStream(fds[2].getFileDescriptor()),local.getOutputStream());
     }
     connected=true;ready.countDown();timeout.cancel(false);listener.close();
    }catch(Exception ex){detail=ex.toString();Log.w("ANDE","Relay stopped",ex);close();}
   }).start();
  }
  void pump(InputStream in,OutputStream out){
   new Thread(()->{
    byte[] buf=new byte[32768];
    try{int n;while((n=in.read(buf))>0)out.write(buf,0,n);}catch(IOException ignored){}finally{close();}
   }).start();
  }
  synchronized void close(){
   if(closed)return;closed=true;ready.countDown();running.remove(this);
   if(proc!=null)proc.destroy();
   if(listener!=null)try{listener.close();}catch(IOException ignored){}
   for(LocalSocket l:sockets)if(l!=null)try{l.close();}catch(IOException ignored){}
   for(ParcelFileDescriptor f:fds)try{f.close();}catch(IOException ignored){}
  }
 }
}
