package org.openmicr;
import android.app.*;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.*;
import android.provider.MediaStore;
import android.view.*;
import android.widget.*;
import java.io.File;
import java.util.concurrent.*;

public class Main extends Activity {
 final ExecutorService worker=Executors.newSingleThreadExecutor();
 Preview preview;
 TextView output;
 Button scan;
 int generation;
 int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
 LinearLayout page;
 TextView label(String s,int size,int color){
   TextView v=new TextView(this);v.setText(s);v.setTextSize(size);v.setTextColor(color);
   v.setPadding(0,dp(6),0,dp(6));page.addView(v);return v;
 }
 Button action(String s,View.OnClickListener click,int color){
   Button b=new Button(this);b.setAllCaps(false);b.setText(s);b.setTextSize(16);b.setTextColor(Color.WHITE);
   GradientDrawable bg=new GradientDrawable();bg.setColor(color);bg.setCornerRadius(dp(14));b.setBackground(bg);
   b.setOnClickListener(click);
   LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,dp(52));p.topMargin=dp(10);page.addView(b,p);return b;
 }
 public void onCreate(Bundle state){
   super.onCreate(state);getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
   ScrollView scroll=new ScrollView(this);page=new LinearLayout(this);page.setOrientation(LinearLayout.VERTICAL);
   page.setPadding(dp(22),dp(24),dp(22),dp(32));scroll.addView(page);scroll.setBackgroundColor(0xfff3f7f6);
   scroll.setOnApplyWindowInsetsListener((v,i)->{v.setPadding(0,i.getSystemWindowInsetTop(),0,i.getSystemWindowInsetBottom());return i;});
   setContentView(scroll);
   label("OFFLINE    /    EXPERIMENTAL",12,0xff007568).setTypeface(Typeface.DEFAULT_BOLD);
   label("OpenMICR",34,0xff112c34).setTypeface(Typeface.DEFAULT_BOLD);
   label("Choose a horizontal cheque for automatic reading. To retry, drag the green band onto the MICR line and pinch to resize.",16,0xff415960);
   preview=new Preview();page.addView(preview,-1,dp(224));
   label("MICR JSON   /   US · CA · IN",13,0xff007568);
   output=label("No image selected",14,0xff112c34);output.setTypeface(Typeface.MONOSPACE);output.setTextIsSelectable(true);
   action("Take a photo",v->pick(true),0xff006c60);
   action("Choose an image",v->pick(false),0xff193943);
   scan=action("Read selected line",v->recognize(false),0xff006c60);scan.setEnabled(false);scan.setAlpha(.4f);

   label("Verify each field. Layout is inferred. A null layout means only raw groups were recovered. ? means uncertain. T / A / D / U mark possible transit, amount, dash and on-us symbols.",14,0xff52676c);
   for(String country:new String[]{"US","CA","IN"})action("Try "+country+" sample",v->{
     try(java.io.InputStream stream=getAssets().open(country+".png")){
       generation++;show(BitmapFactory.decodeStream(stream));recognize(true);
     }catch(java.io.IOException e){output.setText("Sample unavailable");}
   },0xff006c60);
   
   action("Clear image and result",v->{generation++;show(null);},0xff405861);
 }
 void pick(boolean camera){
   try{
     Intent i=camera?new Intent(MediaStore.ACTION_IMAGE_CAPTURE).putExtra(MediaStore.EXTRA_OUTPUT,Capture.URI)
       .addFlags(Intent.FLAG_GRANT_WRITE_URI_PERMISSION|Intent.FLAG_GRANT_READ_URI_PERMISSION):
       new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("image/*").putExtra(Intent.EXTRA_LOCAL_ONLY,true);
     startActivityForResult(i,camera?1:2);
   }catch(ActivityNotFoundException e){output.setText("No compatible app. Try another source.");}
 }
 void show(Bitmap b){
   preview.image=b;preview.center=.86f;preview.band=.15f;preview.invalidate();
   scan.setEnabled(b!=null);scan.setAlpha(b==null?.4f:1);
   output.setText(b==null?"No image selected":"Align the band, then tap Read.");
 }
 protected void onActivityResult(int code,int status,Intent data){
   super.onActivityResult(code,status,data);
   File temp=new File(getCacheDir(),"photo.jpg");
   if(status!=RESULT_OK){if(code==1)temp.delete();return;}
   int id=++generation;
   Uri u=code==1?Capture.URI:data==null?null:data.getData();
   show(null);output.setText("Loading…");
   worker.execute(()->{
     try{Bitmap b=Engine.load(this,u);runOnUiThread(()->{if(id==generation){show(b);recognize(true);}});}
     catch(Exception e){runOnUiThread(()->{if(id==generation)output.setText("Cannot open image.");});}
     finally{if(code==1)temp.delete();}
   });
 }
 String format(String data){
   try{
     org.json.JSONObject json=new org.json.JSONObject(data);
     StringBuilder out=new StringBuilder("{");
     java.util.Iterator<String> keys=json.keys();
     while(keys.hasNext()){
       String k=keys.next();
       out.append("\n  ").append(org.json.JSONObject.quote(k)).append(": ");
       Object v=json.get(k);
       out.append(v instanceof String?org.json.JSONObject.quote((String)v):v.toString());
       if(keys.hasNext())out.append(",");
     }
     return out.append("\n}").toString();
   }catch(Exception ex){return "{\"status\":\"error\"}";}
 }
 void recognize(boolean auto){
   Bitmap b=preview.image;if(b==null)return;
   int top=(int)(b.getHeight()*(preview.center-preview.band/2));
   int height=Math.max(1,(int)(b.getHeight()*preview.band));
   int id=++generation;output.setText("Reading…");
   worker.execute(()->{
     Bitmap crop=auto?b:Bitmap.createBitmap(b,0,top,b.getWidth(),Math.min(height,b.getHeight()-top));
     String raw=Engine.scan(crop);
     runOnUiThread(()->{if(id==generation)output.setText(format(raw));});
   });
 }
 protected void onDestroy(){generation++;worker.shutdownNow();super.onDestroy();}
 class Preview extends View{
   Bitmap image;float center,band;RectF box=new RectF();Paint paint=new Paint(3);
   ScaleGestureDetector zoom=new ScaleGestureDetector(Main.this,new ScaleGestureDetector.SimpleOnScaleGestureListener(){
     public boolean onScale(ScaleGestureDetector d){band=Math.max(.035f,Math.min(1f,band*d.getScaleFactor()));return true;}
   });
   Preview(){super(Main.this);setBackgroundColor(0xff132f38);}
   protected void onDraw(Canvas c){
     float w=getWidth(),h=getHeight();
     if(image==null){paint.setColor(0xffaad9ce);paint.setTextSize(dp(16));paint.setTextAlign(Paint.Align.CENTER);c.drawText("Cheque preview",w/2,h/2,paint);return;}
     box.set(0,0,image.getWidth(),image.getHeight());Matrix m=new Matrix();
     m.setRectToRect(box,new RectF(0,0,w,h),Matrix.ScaleToFit.CENTER);m.mapRect(box);
     c.drawBitmap(image,null,box,paint);
     float y=box.top+center*box.height(),r=band*box.height()/2;
     paint.setColor(0x99051d24);c.drawRect(0,0,w,y-r,paint);c.drawRect(0,y+r,w,h,paint);
     paint.setColor(0xff39efb8);paint.setStrokeWidth(dp(2));c.drawLine(0,y-r,w,y-r,paint);c.drawLine(0,y+r,w,y+r,paint);
   }
   public boolean onTouchEvent(MotionEvent e){
     if(image==null||box.height()==0)return false;
     getParent().requestDisallowInterceptTouchEvent(true);zoom.onTouchEvent(e);
     float y=e.getPointerCount()>1?zoom.getFocusY():e.getY();
     if(e.getActionMasked()!=MotionEvent.ACTION_UP){
       center=Math.max(band/2,Math.min(1-band/2,(y-box.top)/box.height()));
       generation++;output.setText("Tap Read to check this line.");invalidate();
     }
     return true;
   }
 }
}
