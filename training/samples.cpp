#include "../cpp/micr.hpp"
#include "../cpp/fields.hpp"
#include <fstream>
#include <iostream>
int main(){
 for(auto sample:std::vector<std::pair<std::string,std::string>>{
     {"CA","U243U T00005D123T 123D456D7U"},
     {"US","T021000021T 00341234U 1088"},
     {"IN","U013456U 600028013T 000032U 10"}}){
   int w=1080,h=470,x=55;
   std::vector<unsigned char> px(w*h,245);
   for(int y=0;y<365;y++)for(int a=0;a<w;a++)px[y*w+a]=205+y/10;
   for(int y:{90,155,225,315})for(int a=30;a<1020;a++)px[y*w+a]=80;
   for(char c:sample.second){
     if(c!=' '){
       int width,height;
       std::ifstream in(std::string("build/bench/")+c+".glyph",std::ios::binary);
       if(!(in>>width>>height))return 2;
       in.get();
       for(int j=0;j<height;j++)for(int i=0;i<width;i++){
         int v=in.get();
         if(i%4==2&&j%4==2)px[(400+j/4)*w+x+i/4]=v;
       }
     }
     x+=25;
   }
   std::ofstream out("build/"+sample.first+".pgm",std::ios::binary);
   out<<"P5\n"<<w<<" "<<h<<"\n255\n";
   out.write((char*)px.data(),px.size());
   auto r=micr::scan(px.data(),w,h);
   auto json=micr::fields(r.raw);
   std::cout<<json<<"\n";
   if(json.find("\"layout\":\""+sample.first+"\"")==std::string::npos)return 1;
 }
}
