#include "../cpp/micr.hpp"
#include "../cpp/fields.hpp"
#include "../training/shapes.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
int main(){
 const int w=708,h=310;
 std::vector<unsigned char> pixels(w*h,245);
 for(int y=0;y<250;y++)for(int x=0;x<w;x++)pixels[y*w+x]=205+y/7;
 for(int y:{65,115,165,225})for(int x=25;x<680;x++)pixels[y*w+x]=75;
 std::string digits="243 00005 123 123 456 7";
 int x=30;
 for(char c:digits){
   if(c!=' '){
     for(int j=0;j<14;j++)for(int i=0;i<11;i++)
       if(shape[c-'0'][j*10/14]&(128>>(i*10/14)))pixels[(270+j)*w+x+i]=12;
   }else{
     for(int i=0;i<12;i++)if(i%4<3)for(int j=0;j<5;j++)pixels[(275+j)*w+x+i]=20;
   }
   x+=14;
 }
 std::ofstream out("build/sample.pgm",std::ios::binary);
 out<<"P5\n"<<w<<" "<<h<<"\n255\n";
 out.write((char*)pixels.data(),pixels.size());
 auto r=micr::scan(pixels.data(),w,h);
 std::cout<<r.raw<<std::endl;
 assert(r.raw=="243D00005D123D123D456D7");
 assert(micr::fields(r.raw).find("123-456-7")!=std::string::npos);
}
