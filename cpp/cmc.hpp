#pragma once
#include <algorithm>
#include <string>
#include <vector>
namespace micr {
// Seven vertical strokes encode a character through six narrow/wide intervals.
inline std::string cmc(const unsigned char* p,int w,int h){
 if(!p||w<220||h<12||w>4096||h>4096)return {};
 int start=0;
 for(int threshold:{115,175}){
   std::vector<int> rows(h);
   for(int y=start;y<h;y++)for(int x=0;x<w;x++)rows[y]+=p[y*w+x]<threshold;
   for(int y=start;y<h;){
     if(rows[y]<w/18||rows[y]>w*.7){y++;continue;}
     int top=y++;
     while(y<h&&rows[y]>=w/18&&rows[y]<w*.7)y++;
     int height=y-top;
     if(height<12||height>w/7)continue;
     std::vector<int> bars;
     bool last=false;
     for(int x=0;x<w;x++){
       int count=0;
       for(int j=top;j<y;j++)count+=p[j*w+x]<threshold;
       bool dark=count>height*.12;
       if(dark&&!last)bars.push_back(x);
       last=dark;
     }
     if(bars.size()<49)continue;
     std::string line;
     int digits=0;
     for(size_t j=0;j+6<bars.size();){
       // Skip a short delimiter without shifting the following character.
       size_t end=j+1;
       while(end<bars.size()&&end<j+7&&bars[end]-bars[end-1]<height*.235)end++;
       if(end<j+7){
         if(!line.empty()&&line.back()!=' ')line+=' ';
         j=end;continue;
       }
       int span=bars[j+6]-bars[j];
       if(span<height*.46||span>height*.94){j++;continue;}
       int code=0;
       for(int k=0;k<6;k++)code=2*code+(5*(bars[j+k+1]-bars[j+k])>=span);
       int patterns[]={17,34,24,40,36,6,10,48,18,20};
       char token=' ';
       for(int k=0;k<10;k++)if(code==patterns[k])token='0'+k;
       if(token!=' '){line+=token;digits++;}
       else if(!line.empty()&&line.back()!=' ')line+=' ';
       j+=7;
       if(j<bars.size()&&bars[j]-bars[j-1]>height*.65&&!line.empty()&&line.back()!=' ')line+=' ';
     }
     if(!line.empty()&&line.back()==' ')line.pop_back();
     if(digits>=15&&digits<=40&&digits*7>=int(bars.size())*.74)return line;
   }
 }
 return {};
}
}
