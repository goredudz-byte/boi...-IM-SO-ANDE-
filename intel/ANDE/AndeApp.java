package org.ande.desktop;
import android.app.Application;
import android.content.*;
import android.content.pm.PackageManager;
import android.os.*;
import android.widget.Toast;
import android.util.Log;
import rikka.shizuku.Shizuku;
import java.io.*;
import java.net.*;
import java.util.concurrent.*;

public final class AndeApp extends Application {
 private final Handler main=new Handler(Looper.getMainLooper());
 private final ExecutorService worker=Executors.newSingleThreadExecutor();
 private volatile IBinder remote;
 private volatile File tmp;
 private FileObserver observer;
 private SharedPreferences prefs;
 private Shizuku.UserServiceArgs args;
 private boolean binding;
 private boolean enabled(){return prefs.getBoolean("shizuku",false);}
 private void notice(String text){main.post(()->Toast.makeText(this,text,Toast.LENGTH_LONG).show());}
 private void state(String value){
  if(tmp==null)return;
  File file=new File(tmp,"ande-shizuku");
  if(!enabled()){file.delete();return;}
  try{write(file,value);}catch(IOException ex){Log.e("ANDE","Mode file",ex);}
 }
 private static void write(File f,String value)throws IOException{
  File t=File.createTempFile(".mode","tmp",f.getParentFile());
  try(FileOutputStream o=new FileOutputStream(t)){o.write((value+"\n").getBytes("UTF-8"));}
  if(!t.renameTo(f)){t.delete();throw new IOException("rename failed");}
 }
 private final ServiceConnection connection=new ServiceConnection(){
  public void onServiceConnected(ComponentName name,IBinder binder){
   main.post(()->{
    binding=false;
    if(!enabled())return;
    remote=binder;state("ready");notice("Shizuku connected. Choose Android apps (X11).");
   });
  }
  public void onServiceDisconnected(ComponentName name){main.post(()->offline());}
 };
 private void offline(){binding=false;remote=null;state("offline");}
 @Override public void onCreate(){
  super.onCreate();
  prefs=getSharedPreferences("bridge",MODE_PRIVATE);
  args=new Shizuku.UserServiceArgs(new ComponentName(this,DisplayService.class))
    .daemon(false).processNameSuffix("windows").version(13);
  Shizuku.addRequestPermissionResultListener((code,result)->{
   if(code!=51)return;
   if(result==PackageManager.PERMISSION_GRANTED){prefs.edit().putBoolean("shizuku",true).apply();connect(false);}
   else notice("Shizuku permission denied. You can change it in Shizuku.");
  });
  Shizuku.addBinderReceivedListenerSticky(()->{if(tmp!=null&&enabled())connect(false);});
  Shizuku.addBinderDeadListener(()->offline());
 }
 // Called from the native app thread. Only a deliberate selection may prompt.
 public void mode(int action){
  main.post(()->{
   if(action==4){
    if(HybridCursor.instance!=null){HybridCursor.instance.toggle();return;}
    notice("Enable ANDE Cursor in Accessibility, then return and select Hybrid cursor again.");
    try{startActivity(new Intent(android.provider.Settings.ACTION_ACCESSIBILITY_SETTINGS).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));}
    catch(Exception ex){notice("Open Settings > Accessibility > ANDE Cursor");}
    return;
   }
   if(action==0){
    tmp=new File(getFilesDir(),"v1/root/tmp");
    if(observer!=null)observer.stopWatching();
    observer=new FileObserver(tmp.getPath(),FileObserver.MOVED_TO){
     public void onEvent(int event,String name){
      if(name!=null&&name.matches("display-[0-9a-f]{8}\\.request"))worker.execute(()->serve(name));
     }
    };
    observer.startWatching();
    state("offline");if(enabled())connect(false);
   }else if(action==1)connect(true);
   else if(action==2){
    prefs.edit().putBoolean("shizuku",false).apply();offline();
    try{Shizuku.unbindUserService(args,connection,true);}catch(Exception ignored){}
    notice("Shizuku mode off. ADB mode selected.");
   }else if(action==3){
    if(observer!=null)observer.stopWatching();
    if(binding||remote!=null)try{Shizuku.unbindUserService(args,connection,true);}catch(Exception ignored){}
    offline();tmp=null;
   }
  });
 }
 private void connect(boolean explicit){
  try{
   if(!Shizuku.pingBinder()||Shizuku.getVersion()<13){
    if(explicit)notice("Start Shizuku 13 or later, then select Use Shizuku again.");
    return;
   }
   if(Shizuku.checkSelfPermission()!=PackageManager.PERMISSION_GRANTED){
    if(explicit)Shizuku.requestPermission(51);
    return;
   }
   if(explicit)prefs.edit().putBoolean("shizuku",true).apply();
   if(!enabled())return;
   if(remote!=null&&remote.pingBinder()){state("ready");if(explicit)notice("Shizuku is connected.");return;}
   if(binding)return;
   binding=true;state("starting");Shizuku.bindUserService(args,connection);
   main.postDelayed(()->{if(binding&&remote==null){offline();notice("Shizuku service did not start. Retry or choose ADB.");}},12000);
  }catch(Exception ex){offline();Log.e("ANDE","Shizuku",ex);if(explicit)notice("Check ANDE in Shizuku's authorized applications.");}
 }
 private static Socket socket(int port)throws IOException{
  Socket s=new Socket();s.connect(new InetSocketAddress("127.0.0.1",port),1500);s.setTcpNoDelay(true);return s;
 }
 public void openFast(String pkg,String cls){
  worker.execute(()->{
   IBinder service=remote;
   try{
    if(enabled()&&service!=null&&service.pingBinder()&&
       Shizuku.checkSelfPermission()==PackageManager.PERMISSION_GRANTED){
     Parcel data=Parcel.obtain(),response=Parcel.obtain();
     try{
      data.writeInterfaceToken(DisplayService.TOKEN);
      data.writeString(pkg);data.writeString(cls);
      if(service.transact(2,data,response,0)){
       response.readException();
       String error=response.readString();
       if(error==null)return;
       if(error.contains("timed out")){notice(error);return;}
       Log.w("ANDE",error);
      }
     }finally{response.recycle();data.recycle();}
    }
   }catch(Exception ex){Log.w("ANDE","Fast launch",ex);}
   main.post(()->{
    if(tmp==null)return;
    try{
     Intent intent=new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER)
      .setClassName(pkg,cls).setFlags(Intent.FLAG_ACTIVITY_NEW_TASK|Intent.FLAG_ACTIVITY_RESET_TASK_IF_NEEDED);
     startActivity(intent);
     notice("Using standard Android launch.");
    }catch(Exception ex){notice("Android could not start this app.");}
   });
  });
 }
 private void serve(String name){
  File dir=tmp;if(dir==null)return;
  File request=new File(dir,name),reply=new File(dir,name.replace(".request",".reply"));
  try{
   int port;
   try(DataInputStream in=new DataInputStream(new FileInputStream(request))){port=Integer.parseInt(in.readLine());}
   IBinder b=remote;
   if(!enabled()||b==null||!b.pingBinder()||port<27183||port>27199||
      Shizuku.checkSelfPermission()!=PackageManager.PERMISSION_GRANTED)throw new IOException("Not authorized");
   Socket video=socket(port),control=null;
   boolean handedOff=false;
   try{
    control=socket(port);
    final Socket channel=control;
    ParcelFileDescriptor[][] pipes=new ParcelFileDescriptor[3][];
    try{
     for(int i=0;i<3;i++)pipes[i]=ParcelFileDescriptor.createPipe();
     Parcel data=Parcel.obtain(),response=Parcel.obtain();
     try{
      data.writeInterfaceToken(DisplayService.TOKEN);
      for(int i=0;i<3;i++)pipes[i][i==2?0:1].writeToParcel(data,0);
      if(!b.transact(1,data,response,0))throw new IOException("Service unavailable");
      response.readException();
      String error=response.readString();
      if(error!=null)throw new IOException(error);
     }finally{data.recycle();response.recycle();}
     for(int i=0;i<3;i++)pipes[i][i==2?0:1].close();
     InputStream frames=new ParcelFileDescriptor.AutoCloseInputStream(pipes[0][0]);
     InputStream events=new ParcelFileDescriptor.AutoCloseInputStream(pipes[1][0]);
     OutputStream commands=new ParcelFileDescriptor.AutoCloseOutputStream(pipes[2][1]);
     OutputStream screen=video.getOutputStream(),out=control.getOutputStream();
     InputStream in=control.getInputStream();
     write(reply,"ok");
     new Thread(()->relay(events,out,channel)).start();
     new Thread(()->relay(in,commands,channel)).start();
     new Thread(()->relay(frames,screen,video)).start();
     handedOff=true;return;
    }catch(Exception ex){
     for(ParcelFileDescriptor[] pair:pipes)if(pair!=null)for(ParcelFileDescriptor fd:pair)closeQuiet(fd);
     report(dir,reply,ex);
    }
   }finally{if(!handedOff){closeQuiet(video);closeQuiet(control);}}
  }catch(Exception ex){report(dir,reply,ex);}
  finally{request.delete();}
 }
 private static void closeQuiet(Closeable c){try{c.close();}catch(Exception ignored){}}
 private static void relay(InputStream in,OutputStream out,Socket socket){
  try{byte[] buf=new byte[32768];int n;while((n=in.read(buf))>0)out.write(buf,0,n);}
  catch(IOException ignored){}finally{closeQuiet(socket);closeQuiet(in);closeQuiet(out);}
 }
 private void report(File dir,File reply,Exception ex){
  Log.e("ANDE","Display launch",ex);
  String msg=("Shizuku: "+ex).replaceAll("[^ -~]"," ");
  try{write(new File(dir,"ande-display-error"),msg);write(reply,msg);}catch(IOException ignored){}
  notice("X11 launch failed. See the launch window for details.");
 }
}
