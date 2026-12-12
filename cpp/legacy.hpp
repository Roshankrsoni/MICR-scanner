#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
namespace micr {
// Original 7x9 prototypes. Use T A D U as internal control tokens.
constexpr char alphabet[]="0123456789TADU";
constexpr const char* masks[]={
"0111110""1100011""1100011""1100011""1100011""1100011""1100011""1100011""0111110",
"0011100""0111100""0001100""0001100""0001100""0001100""0001100""0001100""0111110",
"0111110""1100011""0000011""0000011""0111110""1100000""1100000""1100000""1111111",
"1111110""0000011""0000011""0000011""0011110""0000011""0000011""0000011""1111110",
"1100011""1100011""1100011""1100011""1111111""0000011""0000011""0000011""0000011",
"1111111""1100000""1100000""1100000""1111110""0000011""0000011""0000011""1111110",
"0111110""1100000""1100000""1100000""1111110""1100011""1100011""1100011""0111110",
"1111111""0000011""0000011""0000011""0000110""0001100""0001100""0001100""0001100",
"0111110""1100011""1100011""1100011""0111110""1100011""1100011""1100011""0111110",
"0111110""1100011""1100011""1100011""0111111""0000011""0000011""0000011""0111110",
"0000111""0000111""1100111""1100000""1100000""1100000""1100111""0000111""0000111",
"0001100""0001100""1101100""1101100""1101100""0001100""0001111""0001111""0001111",
"0000000""0000000""0000000""1101101""1101101""1101101""0000000""0000000""0000000",
"1100011""1100011""1100011""1100011""1100011""1100011""1100011""1100011""1111111"};
struct Result {std::string raw; double score=0;};
inline Result legacyScan(const unsigned char* pixels,int w,int h){
 if(!pixels||w<50||h<10||w>4096||h>4096) return {};
 // Local mean threshold using an integral image.
 int stride=w+1, radius=std::clamp(h/3,8,64);
 std::vector<unsigned> sums(stride*(h+1)); std::vector<int> rows(h);
 std::vector<unsigned char> ink(w*h);
 for(int y=0;y<h;y++){
   int acc=0;
   for(int x=0;x<w;x++){
     acc+=pixels[y*w+x];
     sums[(y+1)*stride+x+1]=sums[y*stride+x+1]+acc;
   }
 }
 for(int y=0;y<h;y++) for(int x=0;x<w;x++){
   int a=std::max(0,x-radius),b=std::min(w,x+radius+1);
   int c=std::max(0,y-radius),d=std::min(h,y+radius+1);
   int total=(int)(sums[d*stride+b]-sums[d*stride+a]-sums[c*stride+b]+sums[c*stride+a]);
   rows[y]+=ink[y*w+x]=(pixels[y*w+x]+22)*(b-a)*(d-c)<total;
 }
 int top=0,bottom=0;
 for(int y=0;y<h;){
   if(rows[y]<std::max(2,w/65)){y++;continue;}
   int start=y;
   while(y<h&&rows[y]>=std::max(2,w/65)) y++;
   if(y-start>bottom-top){top=start;bottom=y;}
 }
 int height=bottom-top;
 if(height<9)return {};
 std::vector<int> cols(w);
 for(int y=top;y<bottom;y++)for(int x=0;x<w;x++)cols[x]+=ink[y*w+x];
 Result out;
 double worst=1;
 for(int x=0;x<w;){
   int cutoff=std::max(1,height/10);
   if(cols[x]<cutoff){x++;continue;}
   int left=x,right=x;
   while(x<w&&x-right<=height/4){
     if(cols[x]>=cutoff)right=x+1;
     x++;
   }
   x=right;
   int width=right-left;
   if(width<height/7)continue;
   if(width>height*1.35){out.raw+='?';worst=0;continue;}
   int hits[63]={},counts[63]={};
   for(int i=0;i<height;i++)for(int j=0;j<width;j++){
     int k=i*9/height*7+j*7/width;
     hits[k]+=ink[(top+i)*w+left+j];counts[k]++;
   }
   double best=2,second=2;char token='?';
   for(int t=0;t<14;t++){
     double error=0;
     for(int k=0;k<63;k++){
       double diff=double(hits[k])/std::max(1,counts[k])-(masks[t][k]-'0');
       error+=diff*diff;
     }
     error/=63;
     if(error<best){second=best;best=error;token=alphabet[t];}
     else second=std::min(second,error);
   }
   if(best>.24||second-best<.012)token='?';
   out.raw+=token;
   worst=std::min(worst,token=='?'?0.:1-best);
 }
 if(out.raw.size()<3||out.raw.size()>90)return {};
 out.score=worst;
 return out;
}
}
