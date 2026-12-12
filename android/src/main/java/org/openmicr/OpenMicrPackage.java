package org.openmicr;
import com.facebook.react.ReactPackage;
import com.facebook.react.bridge.*;
import com.facebook.react.uimanager.ViewManager;
import java.util.*;
public final class OpenMicrPackage implements ReactPackage {
 public List<NativeModule> createNativeModules(ReactApplicationContext context){
   return Collections.singletonList(new OpenMicrModule(context));
 }
 public List<ViewManager> createViewManagers(ReactApplicationContext context){return Collections.emptyList();}
}
