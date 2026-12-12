package org.openmicr;
import android.content.*;
import android.database.*;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import java.io.*;
public class Capture extends ContentProvider {
 static final Uri URI=Uri.parse("content://org.openmicr.demo.capture/photo.jpg");
 public boolean onCreate(){return true;}
 public String getType(Uri u){return "image/jpeg";}
 public ParcelFileDescriptor openFile(Uri uri,String mode)throws FileNotFoundException{
   if(!URI.equals(uri))throw new FileNotFoundException();
   return ParcelFileDescriptor.open(new File(getContext().getCacheDir(),"photo.jpg"),ParcelFileDescriptor.parseMode(mode));
 }
 public Cursor query(Uri u,String[] p,String s,String[] a,String o){return null;}
 public Uri insert(Uri u,ContentValues v){throw new UnsupportedOperationException();}
 public int update(Uri u,ContentValues v,String s,String[] a){return 0;}
 public int delete(Uri u,String s,String[] a){return 0;}
}
