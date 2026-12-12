#include "shapes.hpp"
#include <fstream>
#include <string>
#include "../cpp/features.hpp"
#include <random>
#include <cmath>
#include <cstdio>
#include "../cpp/legacy.hpp"
using namespace micr;
int main(){
 std::vector<unsigned char> pixels[20];int widths[20],heights[20];
 for(int d=0;d<20;d++){
   std::ifstream in("build/bench/"+std::to_string(d)+".glyph",std::ios::binary);
   if(!(in>>widths[d]>>heights[d]))return 2;
   in.get();pixels[d].resize(widths[d]*heights[d]);
   if(!in.read((char*)pixels[d].data(),pixels[d].size()))return 3;
 }
 std::mt19937 rng(541);
 float weights[10][82]={};
 // Online multinomial logistic regression on 1,200,000 augmented draws.
 for(int step=0;step<1200000;step++){
   int digit=rng()%10, h=9+rng()%34;
   bool font=rng()%8!=0, old=rng()%3==0;
   int face=digit+10*(rng()%2);
   int cols=font?widths[face]:old?7:8,rows=font?heights[face]:old?9:10;
   int cutoff=75+rng()%105;
   auto bit=[&](int x,int y){
     if(font)return pixels[face][y*cols+x]<cutoff;
     return old?masks[digit][y*7+x]=='1':bool(shape[digit][y]&(128>>x));
   };
   int l=font?0:cols,r=font?cols-1:0; if(!font)
   for(int y=0;y<rows;y++)for(int x=0;x<cols;x++)if(bit(x,y)){
     l=std::min(l,x);r=std::max(r,x);
   }
   int style=rng()%6,thickness=1+rng()%3;
   double tilt=(int(rng()%19)-9)*.01;
   int w=std::max(4,int(h*(r-l+1.)/rows*(.86+(rng()%33)*.01)));
   double shear=(int(rng()%13)-6)*.01;
   double off=(rng()%100)*.01;
   auto f=features(w,h,[&](int x,int y){
     int u=std::clamp(int((x+off+shear*(y-h*.5))*(r-l+1)/w),0,r-l);
     int v=std::clamp(int((y+1-off+tilt*(x-w*.5))*rows/h),0,rows-1);
     bool value=bit(l+u,v);
     if(font&&style<2)value=value||bit(std::max(0,u-thickness),v)||bit(u,std::max(0,v-thickness));
     if(font&&style==2)value=value&&bit(std::min(cols-1,u+1),v)&&bit(u,std::min(rows-1,v+1));
     return (rng()%100<2)?!value:value;
   });
   float score[10]={},sum=0;
   for(int d=0;d<10;d++){
     float z=weights[d][81];
     for(int i=0;i<81;i++)z+=weights[d][i]*f[i];
     sum+=score[d]=std::exp(z);
   }
   for(int d=0;d<10;d++){
     float grad=(float(d==digit)-score[d]/sum)*.045f/(1+step/65000.f);
     for(int i=0;i<81;i++)weights[d][i]+=grad*f[i];
     weights[d][81]+=grad;
   }
 }
 puts("#pragma once\nnamespace micr {\nconstexpr float weights[10][82]={");
 for(auto& row:weights){printf("{");for(float v:row)printf("%.7ff,",v);puts("},");}
 puts("};\n}");
}
