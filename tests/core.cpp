#include "../cpp/micr.hpp"
#include <cassert>
#include <iostream>
int main(){
 using namespace micr;
 assert(scan(nullptr,0,0).raw.empty());
 for(int scale:{2,4,6}){
  int w=155*scale,h=14*scale;
  std::vector<unsigned char> image(w*h,220);
  assert(scan(image.data(),w,h).raw.empty());
  for(int n=0;n<14;n++) for(int i=0;i<9*scale;i++)for(int j=0;j<7*scale;j++)
    if(masks[n][i/scale*7+j/scale]=='1') image[(i+scale)*w+(n*11+2)*scale+j]=30;
  auto result=scan(image.data(),w,h);
  std::cout<<result.raw<<std::endl;assert(result.raw==alphabet);
 }
}
