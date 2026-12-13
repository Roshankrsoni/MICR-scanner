package org.openmicr;
import android.graphics.*;
import android.content.Context;
import android.net.Uri;
import java.io.IOException;

public final class Engine {
 static { System.loadLibrary("openmicr"); }
 static native String read(byte[] gray,int w,int h,String hint);
 public static Bitmap load(Context ctx, Uri uri) throws IOException {
   if(!"content".equals(uri.getScheme())&&!"file".equals(uri.getScheme()))
     throw new IOException("Select a local image");
   return ImageDecoder.decodeBitmap(ImageDecoder.createSource(ctx.getContentResolver(),uri),
     (decoder,info,source)->{
       int max=Math.max(info.getSize().getWidth(),info.getSize().getHeight());
       if(max>2400)decoder.setTargetSize(Math.max(1,Math.round(info.getSize().getWidth()*(2400f/max))),
         Math.max(1,Math.round(info.getSize().getHeight()*(2400f/max))));
       decoder.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE);
     });
 }
 public static String scan(Bitmap image,String hint){
   int w=image.getWidth(), h=image.getHeight();
   if(w>4096||h>4096)throw new IllegalArgumentException("Crop image first");
   byte[] gray=new byte[w*h];
   int[] row=new int[w];
   for(int y=0;y<h;y++){
     image.getPixels(row,0,w,0,y,w,1);
     for(int x=0;x<w;x++){
       int c=row[x];
       gray[y*w+x]=(byte)((77*((c>>16)&255)+150*((c>>8)&255)+29*(c&255))>>8);
     }
   }
   return read(gray,w,h,hint);
 }
}
