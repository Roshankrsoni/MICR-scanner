package org.openmicr;
import android.app.*;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.*;
import android.view.*;
import android.widget.*;
import android.text.*;
import android.text.style.ForegroundColorSpan;
import android.hardware.Camera;
import java.util.concurrent.*;
import java.util.regex.*;
import java.util.*;
import org.json.JSONObject;

public class Main extends Activity {
 final ExecutorService worker=Executors.newSingleThreadExecutor();
 int generation,mode,selected;
 final int green=0xff007b50,navy=0xff121b34,muted=0xff526074;
 final String[] names={"Automatic","United States","Canada","India","Australia","France","Kuwait","Israel","United Arab Emirates"};
 final String[] codes={"","US","CA","IN","AU","FR","KW","IL","AE"};
 final ArrayList<String> history=new ArrayList<>();
 LinearLayout page;
 Preview preview;
 TextView output;
 Camera camera;
 TextureView texture;
 ImageButton light;
 TextView liveStatus;
 int misses;
 void indicator(String text,String icon,int color){
   if(text.contentEquals(liveStatus.getText()))return;
   liveStatus.setText(text);liveStatus.setTextColor(color);
   liveStatus.setCompoundDrawables(new ScanIcon(icon,dp(20),color),null,null,null);
 }
 void watch(Camera source,int w,int h,int angle){
   if(source!=camera||busy||mode!=1)return;
   try{
     source.setOneShotPreviewCallback((data,cam)->{
       if(cam!=camera||busy||data==null)return;
       final int tw=texture.getWidth(),th=texture.getHeight();
       final String hint=codes[selected];
       worker.execute(()->{
         String state;
         try{
           int W=angle%180==0?w:h,H=angle%180==0?h:w;
           // Mirror the centre crop applied to TextureView, then rotate only the guide.
           float scale=Math.max((float)tw/W,(float)th/H);
           int width=Math.min(W,(int)(Math.min(.99f*tw,1.8f*th)/scale));
           int height=Math.min(H,(int)(width*.60f));
           byte[] gray=new byte[width*height];
           for(int y=0;y<height;y++)for(int x=0;x<width;x++){
             int u=(W-width)/2+x,v=(H-height)/2+y;
             int i=angle==90?(h-1-u)*w+v:angle==270?u*w+w-1-v:angle==180?(h-1-v)*w+w-1-u:v*w+u;
             gray[y*width+x]=data[i];
           }
           state=new JSONObject(Engine.read(gray,width,height,hint)).optString("status");
         }catch(Exception e){state="error";}
         String result=state;
         runOnUiThread(()->{
           if(cam!=camera||busy||mode!=1)return;
           if("unreadable".equals(result)){
             if(++misses>=3)indicator("No MICR code found","alert",0xffffbf80);
           }else{
             misses=0;
             if("error".equals(result))indicator("Capture to check MICR","camera",Color.WHITE);
             else if("partial".equals(result))indicator("Partial MICR · Hold steady","scan",0xffffd082);
             else indicator("MICR detected","check",0xff5ef2af);
           }
           texture.postDelayed(()->watch(cam,w,h,angle),240);
         });
       });
     });
   }catch(RuntimeException e){indicator("Capture to check MICR","camera",Color.WHITE);}
 }
 ImageButton control(String icon,String description,View.OnClickListener handler){
   ImageButton b=new ImageButton(this);b.setContentDescription(description);b.setTooltipText(description);
   b.setImageDrawable(new ScanIcon(icon,dp(24),Color.WHITE));
   b.setScaleType(ImageView.ScaleType.FIT_CENTER);b.setPadding(dp(12),dp(12),dp(12),dp(12));
   b.setBackground(bg(0xff28312f,28,0));b.setOnClickListener(handler);return b;
 }
 void spacer(LinearLayout l){l.addView(new View(this),new LinearLayout.LayoutParams(0,1,1));}
 void flashState(boolean enabled,boolean available){
   light.setEnabled(available);light.setAlpha(available?1f:.4f);
   light.setImageDrawable(new ScanIcon(enabled?"flash":"off",dp(24),enabled?0xffffd082:Color.WHITE));
   light.setContentDescription(!available?"Flash unavailable":enabled?"Turn flash off":"Turn flash on");
 }
 void decorate(TextView v,String icon,int color){
   v.setCompoundDrawables(new ScanIcon(icon,dp(21),color),null,null,null);
   v.setCompoundDrawablePadding(dp(10));v.setMinHeight(dp(48));v.setGravity(Gravity.CENTER_VERTICAL);
 }

 boolean busy;
 int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
 GradientDrawable bg(int color,int r,int stroke){
   GradientDrawable shape=new GradientDrawable();shape.setColor(color);shape.setCornerRadius(dp(r));
   if(stroke!=0)shape.setStroke(dp(1),stroke);return shape;
 }
 void screen(int next){
   stop();generation++;mode=next;
   ScrollView root=new ScrollView(this);root.setFillViewport(true);
   page=new LinearLayout(this);page.setOrientation(LinearLayout.VERTICAL);
   page.setPadding(dp(20),dp(20),dp(20),dp(24));root.addView(page);
   root.setBackgroundColor(next==1?0xff101314:0xfffafbf9);
   root.setOnApplyWindowInsetsListener((v,i)->{v.setPadding(0,i.getSystemWindowInsetTop(),0,i.getSystemWindowInsetBottom());return i;});
   setContentView(root);
 }
 TextView label(String s,int size,int color){
   TextView v=new TextView(this);v.setText(s);v.setTextSize(size);v.setTextColor(color);
   v.setPadding(0,dp(7),0,dp(7));page.addView(v);return v;
 }
 TextView title(String text,int size){
   TextView v=label(text,size,navy);v.setTypeface(Typeface.DEFAULT_BOLD);v.setLetterSpacing(-.025f);return v;
 }
 Button button(String text,int color,View.OnClickListener click){
   Button b=new Button(this);b.setAllCaps(false);b.setText(text);b.setTextSize(16);b.setTextColor(color==Color.WHITE?navy:Color.WHITE);
   b.setBackground(bg(color,14,color==Color.WHITE?0xffdae1df:0));String icon=text.startsWith("Choose")?"photo":text.startsWith("Format")?"format":
     text.startsWith("Copy")?"copy":text.startsWith("Adjust")?"crop":text.equals("Home")?"home":
     text.equals("Scan cheque")?"camera":text.startsWith("Scan")||text.startsWith("Read")?"scan":"document";
   String end=text.startsWith("Format")?"down":text.contains("••")?"next":null;
   int tint=color==Color.WHITE?green:Color.WHITE;
   int pad=dp(text.length()<=3?8:16);
   b.setPadding(pad,0,pad,0);b.setGravity(Gravity.CENTER);
   b.setCompoundDrawables(new ScanIcon(icon,dp(21),tint),null,end==null?null:new ScanIcon(end,dp(18),tint),null);
   b.setCompoundDrawablePadding(dp(6));b.setOnClickListener(click);return b;
 }
 Button action(String text,View.OnClickListener click,int color){
   Button b=button(text,color,click);LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,dp(54));p.topMargin=dp(10);page.addView(b,p);return b;
 }
 LinearLayout row(){
   LinearLayout l=new LinearLayout(this);l.setGravity(Gravity.CENTER_VERTICAL);page.addView(l,-1,dp(54));return l;
 }
 void half(LinearLayout l,View b){
   LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(0,dp(48),1);p.setMargins(dp(3),0,dp(3),0);l.addView(b,p);
 }
 public void onCreate(Bundle state){
   super.onCreate(state);getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
   if(state!=null)selected=state.getInt("selected");home();
 }
 protected void onSaveInstanceState(Bundle state){state.putInt("selected",selected);super.onSaveInstanceState(state);}
 void home(){
   screen(0);preview=null;
   LinearLayout l=row();TextView brand=new TextView(this);brand.setText("OPENMICR");brand.setTextSize(21);brand.setTypeface(Typeface.DEFAULT_BOLD);brand.setTextColor(navy);
   l.addView(brand,new LinearLayout.LayoutParams(0,-2,1));
   TextView status=new TextView(this);status.setText("  ●  On-device · Offline  ");status.setTextSize(12);status.setTextColor(green);status.setBackground(bg(0xffe2f5eb,18,0));status.setGravity(17);l.addView(status,-2,dp(32));
   page.addView(new Art(false),-1,dp(166));
   title("Scan a cheque",30).setGravity(17);
   label("Read MICR details securely on your device.",15,muted).setGravity(17);
   action("Scan cheque",v->launch(),green);
   action("Choose from photos",v->pick(),Color.WHITE);
   action("Format   ·   "+names[selected],v->new AlertDialog.Builder(this).setTitle("Cheque format")
     .setSingleChoiceItems(names,selected,(d,i)->{selected=i;d.dismiss();home();}).show(),Color.WHITE);
   if(selected>=4)label("Experimental format. Check all fields against the original.",13,muted);
   title("Recent scans",20);
   if(history.isEmpty())label("Scans appear here during this session.",14,muted);
   for(String s:history){
     try{
       JSONObject obj=new JSONObject(s);
       String a=obj.optString("accountNumber","");
       action(obj.optString("checkType","MICR")+"    •••• "+a.substring(Math.max(0,a.length()-4)),v->details(s,null),Color.WHITE);
     }catch(Exception ignored){}
   }
   if(!history.isEmpty()){TextView clear=label("Clear session history",15,green);decorate(clear,"clear",green);clear.setOnClickListener(v->{history.clear();home();});}
   label("Try a sample",15,muted);
   LinearLayout samples=row();
   for(String country:new String[]{"US","CA","IN"})half(samples,button(country,Color.WHITE,v->{
     try(java.io.InputStream in=getAssets().open(country+".png")){read(BitmapFactory.decodeStream(in),"");}
     catch(Exception e){message("Sample unavailable");}
   }));
 }
 void message(String s){Toast.makeText(this,s,Toast.LENGTH_LONG).show();}
 void pick(){
   startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("image/*").addCategory(Intent.CATEGORY_OPENABLE),2);
 }
 protected void onActivityResult(int code,int result,Intent data){
   super.onActivityResult(code,result,data);
   if(result!=RESULT_OK||data==null)return;
   Uri uri=data.getData();
   if(uri==null){message("Cannot open image");return;}
   screen(3);title("Opening photo…",24);int id=generation;
   worker.execute(()->{try{Bitmap image=Engine.load(this,uri);runOnUiThread(()->{if(id==generation)read(image,codes[selected]);});}
     catch(Exception e){runOnUiThread(()->{if(id==generation){home();message("Cannot open image");}});}});
 }
 void read(Bitmap image,String hint){read(image,hint,image);}
 void read(Bitmap image,String hint,Bitmap original){
   screen(3);title("Reading MICR…",24);label("Processing on this device",15,muted);
   int id=generation;
   worker.execute(()->{
     try{
       JSONObject result=new JSONObject(Engine.scan(image,hint));
       String s=result.toString(2);
       boolean missing="unreadable".equals(result.optString("status"));
       runOnUiThread(()->{if(id!=generation)return;
         if(missing){noLine(original);return;}
         history.add(0,s);if(history.size()>5)history.remove(5);
         details(s,original);
       });
     }catch(Exception e){runOnUiThread(()->{if(id==generation){home();message("Cannot read this image");}});}
   });
 }
 void noLine(Bitmap image){
   screen(2);
   TextView back=label("OPENMICR",18,green);decorate(back,"back",green);back.setOnClickListener(v->home());
   page.addView(new Art(false),-1,dp(160));
   title("No MICR code found",26).setGravity(Gravity.CENTER);
   label("Make sure the entire printed number line at the bottom of the cheque is visible, in focus and free of glare.",16,muted).setGravity(Gravity.CENTER);
   action("Scan again",v->launch(),green);
   action("Choose another photo",v->pick(),Color.WHITE);
   action("Adjust MICR area",v->adjust(image),Color.WHITE);
 }
 void details(String s,Bitmap image){
   screen(2);
   TextView back=label("OPENMICR",18,green);decorate(back,"back",green);back.setOnClickListener(v->home());
   if(image!=null){
     ImageView photo=new ImageView(this);
     photo.setImageBitmap(image);photo.setScaleType(ImageView.ScaleType.FIT_CENTER);
     photo.setContentDescription("Scanned cheque");
     photo.setAdjustViewBounds(true);photo.setMaxHeight(dp(230));
     page.addView(photo,-1,-2);
   }
   title("MICR details",22);
   SpannableString code=new SpannableString(s);
   Matcher m=Pattern.compile("\"[^\"]*\"|true|false|null|[{}\\[\\]]").matcher(s);
   while(m.find()){
     String t=m.group();int color=t.startsWith("\"")?(m.end()<s.length()&&s.charAt(m.end())==':'?0xff9cdcfe:0xffce9178):t.length()==1?0xffffd700:0xff569cd6;
     code.setSpan(new ForegroundColorSpan(color),m.start(),m.end(),33);
   }
   output=label("",14,0xffeeeeee);output.setTypeface(Typeface.MONOSPACE);output.setTextIsSelectable(true);output.setLineSpacing(dp(4),1);
   output.setBackground(bg(0xff101114,16,0));output.setPadding(dp(15),dp(16),dp(15),dp(16));output.setText(code);
   page.addView(new View(this),-1,dp(12));
   LinearLayout actions=row();
   spacer(actions);
   actions.addView(control("copy","Copy JSON",v->{ClipData clip=ClipData.newPlainText("MICR",s);
     PersistableBundle extras=new PersistableBundle();extras.putBoolean("android.content.extra.IS_SENSITIVE",true);clip.getDescription().setExtras(extras);
     getSystemService(android.content.ClipboardManager.class).setPrimaryClip(clip);message("JSON copied");}),dp(48),dp(48));
   spacer(actions);
   ImageButton scan=control("camera","Scan another cheque",v->launch());
   scan.setBackground(bg(green,28,0));actions.addView(scan,dp(52),dp(52));
   spacer(actions);
   if(image!=null){
     actions.addView(control("crop","Adjust MICR area",v->adjust(image)),dp(48),dp(48));
     spacer(actions);
   }
   label("Review the values before use. A ? marks an uncertain digit.",14,muted);
 }
 void adjust(Bitmap b){
   screen(4);title("Adjust MICR area",24);output=label("Drag the band and pinch to resize.",15,muted);
   preview=new Preview();preview.image=b;preview.center=.85f;preview.band=.18f;page.addView(preview,-1,dp(280));
   action("Read selected line",v->{
     int y=Math.max(0,(int)((preview.center-preview.band/2)*b.getHeight()));
     int h=Math.min(b.getHeight()-y,Math.max(1,(int)(preview.band*b.getHeight())));
     read(Bitmap.createBitmap(b,0,y,b.getWidth(),h),codes[selected],b);
   },green);
   action("Home",v->home(),Color.WHITE);
 }
 class Art extends View{
   boolean guide;
   Art(boolean g){super(Main.this);guide=g;}
   protected void onDraw(Canvas c){
     float w=getWidth(),h=getHeight(),a=Math.min(w*(guide?.92f:.64f),h*1.65f);
     c.translate(w/2,h/2);c.scale(a/240,a/240);
     Paint p=new Paint(3);p.setColor(0xffdff5e9);
     if(!guide){c.drawOval(-142,-72,142,72,p);c.save();c.rotate(3);p.setColor(Color.WHITE);c.drawRoundRect(-102,-49,102,49,5,5,p);
       p.setColor(0xff76b59b);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(3);c.drawRoundRect(-102,-49,102,49,5,5,p);
       c.drawLine(-86,-33,-46,-33,p);c.drawLine(-86,-14,80,-14,p);c.drawLine(-86,1,16,1,p);
       for(int i=0;i<32;i++)if(i%7!=0)c.drawLine(-85+i*4,27,-85+i*4,34,p);
       c.drawLine(42,33,85,33,p);c.restore();}
     p.setStyle(Paint.Style.STROKE);p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeWidth(4);p.setColor(guide?0xff38ed99:green);
     for(int x:new int[]{-1,1})for(int y:new int[]{-1,1}){c.drawLine(120*x,62*y,99*x,62*y,p);c.drawLine(120*x,62*y,120*x,44*y,p);}
     if(guide){p.setStrokeWidth(1);c.drawLine(-108,38,108,38,p);}
   }
 }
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
 void launch(){
   if(checkSelfPermission(android.Manifest.permission.CAMERA)!=0){requestPermissions(new String[]{android.Manifest.permission.CAMERA},7);return;}
   screen(1);
   LinearLayout bar=row();bar.addView(control("back","Back",v->home()),dp(48),dp(48));
   spacer(bar);
   light=control("off","Turn flash on",v->toggle());bar.addView(light,dp(48),dp(48));
   FrameLayout frame=new FrameLayout(this);
   texture=new TextureView(this);frame.addView(texture);frame.addView(new Art(true));
   liveStatus=new TextView(this);liveStatus.setTextSize(14);liveStatus.setTypeface(Typeface.DEFAULT_BOLD);
   liveStatus.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
   liveStatus.setGravity(Gravity.CENTER);liveStatus.setCompoundDrawablePadding(dp(8));
   liveStatus.setBackground(bg(0xe51c2424,24,0));liveStatus.setPadding(dp(14),dp(9),dp(14),dp(9));
   FrameLayout.LayoutParams chip=new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.CENTER_HORIZONTAL);
   chip.topMargin=dp(10);frame.addView(liveStatus,chip);
   indicator("Looking for MICR…","scan",Color.WHITE);
   page.addView(frame,-1,Math.max(dp(255),getResources().getDisplayMetrics().heightPixels-dp(332)));
   label("Align the cheque inside the guide",15,Color.WHITE).setGravity(17);
   SeekBar slider=new SeekBar(this);
   slider.setContentDescription("Camera zoom");slider.setMax(100);page.addView(slider,-1,dp(40));
   slider.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
     public void onProgressChanged(SeekBar b,int x,boolean user){if(user)zoom(x);}
     public void onStartTrackingTouch(SeekBar b){} public void onStopTrackingTouch(SeekBar b){}
   });
   ScaleGestureDetector pinch=new ScaleGestureDetector(this,new ScaleGestureDetector.SimpleOnScaleGestureListener(){
     public boolean onScale(ScaleGestureDetector d){
       int pos=Math.max(0,Math.min(100,slider.getProgress()+Math.round((d.getScaleFactor()-1)*90)));
       slider.setProgress(pos);zoom(pos);return true;
     }
   });
   texture.setOnTouchListener((v,e)->{v.getParent().requestDisallowInterceptTouchEvent(true);pinch.onTouchEvent(e);return true;});
   LinearLayout tools=new LinearLayout(this);tools.setGravity(Gravity.CENTER_VERTICAL);page.addView(tools,-1,dp(84));
   tools.addView(control("photo","Choose a photo",v->pick()),dp(52),dp(52));spacer(tools);
   ImageButton shutter=control("camera","Capture cheque",v->capture());
   shutter.setBackground(bg(green,40,Color.WHITE));shutter.setPadding(dp(19),dp(19),dp(19),dp(19));
   tools.addView(shutter,dp(72),dp(72));spacer(tools);
   tools.addView(control("zoom","Reset zoom to 1×",v->{slider.setProgress(0);zoom(0);}),dp(52),dp(52));
   texture.setSurfaceTextureListener(new TextureView.SurfaceTextureListener(){
     public void onSurfaceTextureAvailable(SurfaceTexture s,int w,int h){open();}
     public boolean onSurfaceTextureDestroyed(SurfaceTexture s){if(texture.getSurfaceTexture()==s)stop();return true;}
     public void onSurfaceTextureUpdated(SurfaceTexture s){}
     public void onSurfaceTextureSizeChanged(SurfaceTexture s,int w,int h){}
   });
 }
 public void onRequestPermissionsResult(int c,String[] names,int[] results){
   super.onRequestPermissionsResult(c,names,results);
   if(c==7&&results.length>0&&results[0]==0)launch();else message("Allow camera access or choose a photo.");
 }
 void open(){
   if(camera!=null||mode!=1||!texture.isAvailable()||isFinishing())return;
   try{
     int id=0;Camera.CameraInfo info=new Camera.CameraInfo();
     for(;id<Camera.getNumberOfCameras();id++){Camera.getCameraInfo(id,info);if(info.facing==Camera.CameraInfo.CAMERA_FACING_BACK)break;}
     camera=Camera.open(id);Camera.Parameters p=camera.getParameters();
     int angle=(info.orientation-90*getWindowManager().getDefaultDisplay().getRotation()+360)%360;
     camera.setDisplayOrientation(angle);p.setRotation(angle);
     if(p.getSupportedFocusModes().contains(Camera.Parameters.FOCUS_MODE_CONTINUOUS_PICTURE))p.setFocusMode(Camera.Parameters.FOCUS_MODE_CONTINUOUS_PICTURE);
     Camera.Size best=Collections.min(p.getSupportedPictureSizes(),Comparator.comparingInt(s->Math.abs(s.width-2304)));
     p.setPictureSize(best.width,best.height);
     Camera.Size live=Collections.min(p.getSupportedPreviewSizes(),Comparator.comparingDouble(s->Math.abs((double)s.width/s.height-(double)best.width/best.height)*10000+Math.abs(s.width-1280)));
     p.setPreviewSize(live.width,live.height);p.setPreviewFormat(ImageFormat.NV21);
     float ratio=angle%180==0?(float)live.width/live.height:(float)live.height/live.width;
     float factor=ratio*texture.getHeight()/texture.getWidth();
     Matrix matrix=new Matrix();matrix.setScale(Math.max(1,factor),Math.max(1,1/factor),texture.getWidth()/2f,texture.getHeight()/2f);
     texture.setTransform(matrix);
     boolean torch=p.getSupportedFlashModes()!=null&&p.getSupportedFlashModes().contains(Camera.Parameters.FLASH_MODE_TORCH);
     flashState(false,torch);
     camera.setParameters(p);camera.setPreviewTexture(texture.getSurfaceTexture());camera.startPreview();
     misses=0;indicator("Looking for MICR…","scan",Color.WHITE);watch(camera,live.width,live.height,angle);
   }catch(Exception e){home();message("Camera unavailable. Choose a photo.");}
 }
 void zoom(int x){
   if(camera==null||busy)return;
   try{Camera.Parameters p=camera.getParameters();
     if(!p.isZoomSupported()){message("Zoom unavailable");return;}
     p.setZoom(Math.round(x*p.getMaxZoom()/100f));camera.setParameters(p);
   }catch(Exception e){message("Zoom unavailable");}
 }
 void toggle(){
   if(camera==null||busy)return;
   try{Camera.Parameters p=camera.getParameters();boolean enable=!"torch".equals(p.getFlashMode());
     p.setFlashMode(enable?"torch":"off");camera.setParameters(p);flashState(enable,true);
   }catch(Exception e){message("Flash unavailable");}
 }
 void capture(){
   if(camera==null||busy)return;busy=true;
   try{camera.takePicture(null,null,(bytes,cam)->{
     if(camera!=cam)return;
     screen(3);title("Reading MICR…",24);int id=generation;
     worker.execute(()->{try{
       Bitmap b=ImageDecoder.decodeBitmap(ImageDecoder.createSource(java.nio.ByteBuffer.wrap(bytes)),(d,i,s)->{
         d.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE);
         int max=Math.max(i.getSize().getWidth(),i.getSize().getHeight());
         if(max>2400)d.setTargetSize(i.getSize().getWidth()*2400/max,i.getSize().getHeight()*2400/max);
       });
       runOnUiThread(()->{if(id==generation)read(b,codes[selected]);});
     }catch(Exception e){runOnUiThread(()->{if(id==generation){home();message("Capture failed");}});}});
   });}catch(Exception e){busy=false;launch();message("Capture failed. Try again.");}
 }
 public void onConfigurationChanged(android.content.res.Configuration c){super.onConfigurationChanged(c);if(mode==1)launch();}
 void stop(){busy=false;if(camera!=null){Camera old=camera;camera=null;try{old.stopPreview();}catch(Exception ignored){}old.release();}}
 protected void onPause(){stop();super.onPause();}
 protected void onResume(){super.onResume();if(mode==1)open();}
 protected void onDestroy(){generation++;stop();worker.shutdownNow();super.onDestroy();}
 public void onBackPressed(){if(mode==0)super.onBackPressed();else home();}
}
