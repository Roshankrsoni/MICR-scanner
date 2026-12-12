#include "../cpp/micr.hpp"
#include "../training/shapes.hpp"
#include <cassert>
#include <iostream>
#include <random>
int main(){
 std::mt19937 rng(9821);
 for(auto dims: {std::array<int,4>{1280,575,20,510},{708,310,14,270},{740,493,10,337}}){
   auto [w,h,size,top]=dims;
   std::vector<unsigned char> p(w*h,235);
   for(auto& c:p)c-=rng()%35;
   // Large distracting foreground, border and noisy paper.
   for(int y=h/2;y<h/2+30;y++)for(int x=20;x<w-20;x++)if(x%35<14)p[y*w+x]=45;
   for(int x=0;x<w;x++)p[(top+size+12)*w+x]=20;
   int x=w/8;
   std::string expected="07936 48125 002";
   for(char c:expected){
     if(c!=' ')for(int j=0;j<size;j++)for(int i=0;i<size*8/10;i++)
       if(shape[c-'0'][j*10/size]&(128>>(i*10/size)))
         p[(top+j-x/65)*w+x+i]=20+rng()%55;
     x+=size;
   }
   auto result=micr::scan(p.data(),w,h);
   std::cout<<w<<"x"<<h<<" "<<result.raw<<std::endl;
   assert(result.raw==expected);
 }
}
