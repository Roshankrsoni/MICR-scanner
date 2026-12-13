#pragma once
#include "legacy.hpp"
#include "weights.hpp"
#include "features.hpp"
namespace micr {
struct Glyph {
 int x,y,w,h;
 char token;
 float margin;
};
inline Glyph classify(int x,int y,int w,int h,const Features& f){
 float best=-1e6,second=best;char token='?';
 for(int d=0;d<10;d++){
   float z=weights[d][81];
   for(int i=0;i<81;i++)z+=weights[d][i]*f[i];
   if(z>best){second=best;best=z;token='0'+d;}
   else second=std::max(second,z);
 }
 float margin=best-second;
 // A 2 and a 5 have opposite open sides above and below their centre bar.
 // Use the shape only when both openings and all three horizontal bars agree.
 if(h>=18&&margin<3.5f && (token=='2'||token=='3'||token=='5'||token=='6'||token=='8'||token=='9')){
   auto side=[&](int y,int x){
     float peak=0;
     for(int k=x;k<x+3;k++)peak=std::max(peak,(f[y*8+k]+f[(y+1)*8+k])*.5f);
     return peak;
   };
   auto bar=[&](int y){
     float coverage=0;
     for(int k=2;k<=5;k++)coverage+=std::max(f[y*8+k],f[(y+1)*8+k]);
     return coverage/4;
   };
   float upper=side(2,0)-side(2,5),lower=side(6,0)-side(6,5);
   if(std::min({bar(0),bar(4),bar(8)})>.48f && upper*lower<0 &&
      std::min(std::abs(upper),std::abs(lower))>.52f){
     token=upper>0?'5':'2';
     margin=std::max(margin,2.f);
   }
 }
 return {x,y,w,h,margin<1.35f?'?':token,margin};
}
// Controls are disconnected marks. Look for their vertical strokes between digits.
inline char symbol(const std::vector<unsigned char>& ink,int w,int h,int l,int r,const Glyph& ref){
 struct Stroke {int left,right,top,bottom;};
 std::vector<Stroke> bars;
 int size=ref.h;
 for(int x=std::max(0,l);x<std::min(w,r);x++){
   int top=h,bottom=-1,n=0;
   for(int y=std::max(0,ref.y-size/4);y<std::min(h,ref.y+size+size/4);y++){
     if(ink[y*w+x]){top=std::min(top,y);bottom=y;n++;}
   }
   if(n<std::max(2,size/5))continue;
   if(bars.empty()||bars.back().right!=x)bars.push_back({x,x+1,top,bottom});
   else {auto& a=bars.back();a.right++;a.top=std::min(a.top,top);a.bottom=std::max(a.bottom,bottom);}
 }
 // Annotation lines extend below the glyph baseline. Exclude them before
 // grouping strokes, so a guide cannot turn a transit pair into an amount.
 bars.erase(std::remove_if(bars.begin(),bars.end(),[&](const Stroke& s){
   return size>=18&&s.bottom>ref.y+size+std::max(2,size/8) && s.top>ref.y+size/4;
 }),bars.end());
 for(size_t i=0;i+1<bars.size();i++){
   auto a=bars[i],b=bars[i+1];
   if(b.right-a.left>size*1.05||a.right-a.left>size*.42)continue;
   if(b.bottom-b.top>size*.75&&a.bottom-a.top<size*.85){
     int holes=0;
     for(int y=b.top;y<=b.bottom;y++)holes+=!ink[y*w+(b.left+b.right-1)/2];
     if(holes>size*(size<18?.13:.065))return 'T';
   }
   if(i+2==bars.size())continue;
   auto c=bars[i+2];
   if(c.right-a.left>size*1.1||c.right-a.left<size*.45)continue;
   if(a.top-c.top>size*.30)return 'A';
   if(a.bottom-c.bottom>size*.14)return 'U';
   if(std::max({a.bottom,b.bottom,c.bottom})-std::min({a.top,b.top,c.top})<size*.63)return 'D';
 }
 return 0;
}
inline std::string combine(const std::vector<Glyph>& row,const std::vector<unsigned char>& ink,int w,int h){
 std::string result;
 int end=0,last=-1;
 Glyph prior{};
 for(auto g:row){
   int gap=g.x-end;
   if(gap>g.h*.70){
     int split=end;
     if(end&&gap>2.4*g.h){
       split=end+gap/2;
       char prev=symbol(ink,w,h,end,std::min(split,end+2*g.h),prior);
       if(prev)result+=prev;else if(gap<=4*g.h)split=end;
     }
     char s=symbol(ink,w,h,std::max(split,g.x-2*g.h),g.x,g);
     if(s)result+=s;
     else if(end&&g.x+g.w/2-last>g.h*1.66)result+=' ';
   }
   prior=g;result+=g.token;end=g.x+g.w;last=g.x+g.w/2;
 }
 if(!row.empty()){
   auto g=row.back();
   char s=symbol(ink,w,h,end,end+2*g.h,g);
   if(s)result+=s;
 }
 return result;
}
// Rolling box mean uses O(width) working space for non-uniform exposure.
inline void adaptive(const unsigned char* p,int w,int h,int start,std::vector<unsigned char>& ink){
 const int radius=std::clamp(w/48,12,38);
 std::vector<int> vertical(w);
 auto update=[&](int y,int sign){
   if(y>=start&&y<h)for(int x=0;x<w;x++)vertical[x]+=sign*p[y*w+x];
 };
 for(int y=start;y<start+radius;y++)update(y,1);
 for(int y=start;y<h;y++){
   update(y+radius,1);update(y-radius-1,-1);
   int rows=std::min(h,y+radius+1)-std::max(start,y-radius);
   int sum=0;
   for(int x=0;x<std::min(radius,w);x++)sum+=vertical[x];
   for(int x=0;x<w;x++){
     if(x+radius<w)sum+=vertical[x+radius];
     if(x>radius)sum-=vertical[x-radius-1];
     int n=rows*(std::min(w,x+radius+1)-std::max(0,x-radius));
     ink[y*w+x]=(p[y*w+x]+28)*n<sum;
   }
 }
}
struct Geometry {double slope=0,center=0;int height=0;};
// Trace individual ink components. Never join adjacent characters by gap alone.
inline Result detect(const unsigned char* p,int w,int h,int threshold,Geometry* geometry=nullptr){
 int start=h>w/5?h/2:0;
 std::vector<unsigned char> ink(w*h);
 if(threshold==0)adaptive(p,w,h,start,ink);
 else for(int i=start*w;i<w*h;i++)ink[i]=p[i]<threshold;
 std::vector<int> q;
 std::vector<Glyph> glyphs;
 for(int i=start*w;i<w*h;i++){
   if(ink[i]!=1)continue;
   q.clear();q.push_back(i);ink[i]=2;
   int l=w,r=0,t=h,b=0;
   for(size_t k=0;k<q.size();k++){
     int x=q[k]%w,y=q[k]/w;
     l=std::min(l,x);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);
     for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
       int j=q[k]+dy*w+dx;
       if(x+dx>=0&&x+dx<w&&j>=start*w&&j<w*h&&ink[j]==1){
         ink[j]=2;q.push_back(j);
       }
     }
   }
   int gw=r-l+1,gh=b-t+1;
   if(gh<std::max(7,w/200)||gh>std::max(w/6,h*3/4)||gw<gh*.35||gw>gh*1.16||
      q.size()<gw*gh*.16||q.size()>gw*gh*.95)continue;
   auto f=features(gw,gh,[&](int a,int c){return ink[(t+c)*w+l+a]!=0;});
   glyphs.push_back(classify(l,t,gw,gh,f));
   if(glyphs.size()>1400)return {};
 }
 std::sort(glyphs.begin(),glyphs.end(),[](auto a,auto b){return a.x<b.x;});
 Result best;
 std::vector<Glyph> chosen,row;
 for(auto anchor:glyphs){
   // Estimate the baseline from distant, similarly sized glyphs.
   double slopes[12]={0.,-.02,.02,-.04,.04};
   int used=5;
   for(auto it=glyphs.rbegin();it!=glyphs.rend()&&used<12;it++){
     const int dx=it->x-anchor.x;
     if(dx<anchor.h*3||std::abs(it->h-anchor.h)>.2*anchor.h)continue;
     double m=double(it->y-anchor.y)/dx;
     if(std::abs(m)>.16)continue;
     bool fresh=true;
     for(int j=0;j<used;j++)if(std::abs(slopes[j]-m)<.004)fresh=false;
     if(fresh)slopes[used++]=m;
   }
   for(int index=0;index<used;index++){
     double slope=slopes[index];
     row.clear();
     int last=-1,near=0;
     double quality=0;
     for(auto g:glyphs){
       if(std::abs(g.h-anchor.h)>.25*anchor.h||
          std::abs(g.y-anchor.y-(g.x-anchor.x)*slope)>anchor.h*.32)continue;
       int center=g.x+g.w/2;
       if(last>=0){
         double gap=double(center-last)/anchor.h;
         if(gap<.49)continue;
         if(gap<1.66)near++;
       }
       last=center;row.push_back(g);

       quality+=std::min(1.f,g.margin/5.f);
     }
     if(row.empty()||row.size()>100)continue;
     // Repetitive horizontal print and border patterns can resemble a line of digits.
     int changes=0;
     for(size_t j=1;j<row.size();j++)changes+=row[j].token!=row[j-1].token;
     double rank=(quality+near*.5)*(row.size()>=5&&changes<=1?.32:1.)+double(anchor.y)/h*6;
     if(rank>best.score){chosen=row;best.score=rank;}
   }
 }
 if(geometry&&chosen.size()>=4){
   double sx=0,sy=0,sxx=0,sxy=0,sh=0;
   for(auto g:chosen){
     double x=g.x+g.w*.5-w*.5,y=g.y+g.h*.5;
     sx+=x;sy+=y;sxx+=x*x;sxy+=x*y;sh+=g.h;
   }
   double n=chosen.size(),m=(sxy-sx*sy/n)/std::max(1.,sxx-sx*sx/n);
   *geometry={m,(sy-m*sx)/n,int(sh/n+.5)};
 }
 // A transit mark has a short left stem and two stacked blocks.
 // Only release a stem to the gap decoder when the blocks are present.
 if(chosen.size()>=5){
   std::vector<int> heights;
   for(auto g:chosen)heights.push_back(g.h);
   std::sort(heights.begin(),heights.end());
   int size=heights[heights.size()/2];
   chosen.erase(std::remove_if(chosen.begin(),chosen.end(),[&](Glyph g){
     if(g.token!='1'||g.h>size*.83||g.w>size*.39)return false;
     Glyph ref=g;
     ref.y-=(size-g.h)/2;ref.h=size;
     return symbol(ink,w,h,g.x,g.x+size,ref)=='T';
   }),chosen.end());
 }
 best.raw=combine(chosen,ink,w,h);
 return best;
}
inline Result passes(const unsigned char* p,int w,int h,Geometry* location){
 if(!p||w<12||h<7||w>4096||h>4096)return {};
 Result best;
 int bestHeight=0;
 for(int threshold:{105,155,195,0,135}){
   if(threshold==135&&(best.raw.find('?')==std::string::npos||bestHeight<18||!location))break;
   Geometry box;auto candidate=detect(p,w,h,threshold,&box);
   // Prefer intact control marks when digit evidence is comparable.
   for(char c:candidate.raw){
     if(c>='A'&&c<='Z')candidate.score+=.30;
     if(location&&box.height>=18&&c=='?')candidate.score-=.16;
   }
   // Retain a clear field break when two passes otherwise tie.
   if(location&&box.height>=18&&candidate.raw.find(' ')!=std::string::npos)
     candidate.score+=.08*std::min<int>(3,std::count(candidate.raw.begin(),candidate.raw.end(),' '));
   if(candidate.score>best.score){best=candidate;bestHeight=box.height;if(location)*location=box;}
 }
 return best;
}
inline Result scan(const unsigned char* p,int w,int h){
 Geometry box;
 Result best=passes(p,w,h,&box);
 if(!p||w<12||h<7||w>4096||h>4096)return {};
 // Rectify only the narrow band. An extra pass is useful for tilted, small text.
 if(box.height>=7&&box.height<=90&&std::abs(box.slope)>.025&&std::abs(box.slope)<.18){
   const int scale=box.height<20&&w<=2048?2:1;
   const int W=w*scale,H=box.height*2*scale;
   std::vector<unsigned char> crop(W*H,255);
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){
     const double v=double(y-H/2)/scale;
     const double a=double(x)/scale-box.slope*v;
     const double b=box.center+box.slope*(double(x)/scale-w*.5)+v;
     if(a<0||a>=w-1||b<0||b>=h-1)continue;
     int u=int(a),j=int(b),k=j*w+u;
     double f=a-u,g=b-j;
     crop[y*W+x]=static_cast<unsigned char>((1-g)*((1-f)*p[k]+f*p[k+1])+g*((1-f)*p[k+w]+f*p[k+w+1]));
   }
   auto corrected=passes(crop.data(),W,H,nullptr);
   auto quality=[](const std::string& s){
     double q=0;
     for(char c:s)if(c!=' ')q+=c=='?'?-.5:c>='A'?1.2:1.;
     return q;
   };
   if(!corrected.raw.empty()&&quality(corrected.raw)>=quality(best.raw))best=corrected;
 }
 // Narrow crops can also contain old-style control symbols.
 if(h<w/8){
   auto old=legacyScan(p,w,h);
   if(old.score>.85)return old;
 }
 return best;
}
}
