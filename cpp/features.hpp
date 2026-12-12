#pragma once
#include <algorithm>
#include <array>
namespace micr {
using Features=std::array<float,81>;
// Fractional area coverage preserves thin strokes on small scans.
template<class Pixel> Features features(int w,int h,Pixel ink){
 Features f{};
 f[80]=float(w)/h;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(ink(x,y)){
   for(int i=y*10/h;i<=(y*10+9)/h;i++)for(int j=x*8/w;j<=(x*8+7)/w;j++){
     int dy=std::min((i+1)*h,(y+1)*10)-std::max(i*h,y*10);
     int dx=std::min((j+1)*w,(x+1)*8)-std::max(j*w,x*8);
     f[i*8+j]+=float(dx*dy)/(w*h);
   }
 }
 return f;
}
}
