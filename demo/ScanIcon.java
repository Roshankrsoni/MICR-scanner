package org.openmicr;
import android.graphics.*;
import android.graphics.drawable.Drawable;

final class ScanIcon extends Drawable {
 final String name;
 final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
 ScanIcon(String n,int size,int color){
   name=n;setBounds(0,0,size,size);p.setColor(color);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1.8f);
   p.setStrokeJoin(Paint.Join.ROUND);p.setStrokeCap(Paint.Cap.ROUND);
 }
 void line(Canvas c,float... xy){
   Path path=new Path();path.moveTo(xy[0],xy[1]);
   for(int i=2;i<xy.length;i+=2)path.lineTo(xy[i],xy[i+1]);
   c.drawPath(path,p);
 }
 public void draw(Canvas c){
   c.save();c.translate(getBounds().left,getBounds().top);
   c.scale(getBounds().width()/24f,getBounds().height()/24f);
   switch(name){
     case "camera":line(c,2,8,7,8,9,5,15,5,17,8,22,8,22,20,2,20,2,8);c.drawCircle(12,14,3.6f,p);break;
     case "photo":c.drawRoundRect(3,3,21,21,3,3,p);c.drawCircle(9,9,1.6f,p);line(c,3,18,9,13,12,16,17,11,21,15);break;
     case "flash":line(c,14,2,4,14,11,14,10,22,20,10,13,10,14,2);break;
     case "off":line(c,3,3,21,21);line(c,9,7,4,14,11,14,10,22,15,16);line(c,12,4,14,2,13,10,20,10,18,12);break;
     case "back":line(c,10,5,3,12,10,19);line(c,4,12,21,12);break;
     case "copy":c.drawRoundRect(8,8,21,21,2,2,p);line(c,5,16,3,16,3,3,16,3,16,5);break;
     case "down":line(c,6,9,12,15,18,9);break;
     case "next":line(c,9,6,15,12,9,18);break;
     case "format":c.drawCircle(12,12,9,p);c.drawOval(8,3,16,21,p);line(c,3,12,21,12);break;
     case "crop":line(c,6,2,6,18,22,18);line(c,2,6,18,6,18,22);break;
     case "clear":line(c,3,6,21,6);line(c,9,3,15,3);line(c,5,6,7,21,17,21,19,6);line(c,10,10,10,17);line(c,14,10,14,17);break;
     case "home":line(c,2,11,12,3,22,11);line(c,5,10,5,21,10,21,10,14,14,14,14,21,19,21,19,10);break;
     case "zoom":c.drawCircle(10,10,7,p);line(c,15,15,21,21);line(c,7,10,13,10);break;
     case "check":c.drawCircle(12,12,9,p);line(c,7,12,11,16,17,9);break;
     case "alert":c.drawCircle(12,12,9,p);line(c,12,7,12,13);c.drawPoint(12,17,p);break;
     case "document":c.drawRoundRect(2,5,22,19,2,2,p);line(c,6,10,12,10);line(c,6,15,18,15);break;
     default:line(c,3,8,3,3,8,3);line(c,16,3,21,3,21,8);line(c,3,16,3,21,8,21);line(c,16,21,21,21,21,16);line(c,5,12,19,12);
   }
   c.restore();
 }
 public void setAlpha(int a){p.setAlpha(a);}
 public void setColorFilter(ColorFilter f){p.setColorFilter(f);}
 public int getOpacity(){return PixelFormat.TRANSLUCENT;}
}
