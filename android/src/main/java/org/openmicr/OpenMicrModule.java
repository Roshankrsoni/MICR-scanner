package org.openmicr;
import android.net.Uri;
import com.facebook.react.bridge.*;
import java.util.concurrent.*;
public final class OpenMicrModule extends ReactContextBaseJavaModule {
 private final ExecutorService queue=Executors.newSingleThreadExecutor();
 public OpenMicrModule(ReactApplicationContext ctx){super(ctx);}
 public String getName(){return "OpenMicr";}
 @ReactMethod public void readLine(String uri,String hint,Promise promise){
   queue.execute(()->{
     try{promise.resolve(Engine.scan(Engine.load(getReactApplicationContext(),Uri.parse(uri)),hint));}
     catch(Exception e){promise.reject("E_IMAGE","Cannot decode local image");}
   });
 }
 @Override public void invalidate(){queue.shutdown();super.invalidate();}
}
