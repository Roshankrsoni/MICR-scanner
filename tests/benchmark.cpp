#include "../cpp/micr.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
 int controls=0,total=0,exact=0,correct=0,chars=0;
 bool small=argc>1&&std::string(argv[1])=="--small";
 for(int i=small?2:1;i<argc;i++){
   std::string path=argv[i],gt;
   auto n=path.substr(path.find_last_of('/')+1);
   std::ifstream label("training/benchmark/"+n.substr(0,n.find('.'))+".txt");std::getline(label,gt);
   std::ifstream in(path,std::ios::binary);
   int w,h;if(!(in>>w>>h)||gt.empty())return 2;
   in.get();std::vector<unsigned char> px(w*h);in.read((char*)px.data(),w*h);
   if(!in)return 3;
   if(small){
     int width=w/2,height=h/2;
     std::vector<unsigned char> scaled(width*height);
     for(int y=0;y<height;y++)for(int x=0;x<width;x++){
       int a=y*2*w+2*x;
       scaled[y*width+x]=(px[a]+px[a+1]+px[a+w]+px[a+w+1])/4;
     }
     px.swap(scaled);w=width;h=height;
   }
   auto result=micr::scan(px.data(),w,h);
   std::string actual,expected;
   for(char c:gt)if(c>='0'&&c<='9')expected+=c;
   for(char c:result.raw)if((c>='0'&&c<='9')||c=='?')actual+=c;
   std::string truth,found;for(char c:gt)if(c!=32)truth+=(c>=65&&c<=68)?"TAUD"[c-65]:c;for(char c:result.raw)if(c!=32)found+=c;controls+=truth==found;if(truth!=found)std::cout<<n<<" "<<truth<<" "<<result.raw<<"\n";
   if(actual==expected)exact++;
   else std::cout<<n<<" "<<gt<<" -> "<<result.raw<<"\n";
   total++;chars+=expected.size();
   for(size_t k=0;k<std::min(actual.size(),expected.size());k++)correct+=actual[k]==expected[k];
 }
 std::cout<<"With controls "<<controls<<"\nExact digit sequences "<<exact<<"/"<<total<<", matching positions "<<correct<<"/"<<chars<<"\n";
}
