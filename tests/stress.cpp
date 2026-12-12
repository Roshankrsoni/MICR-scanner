#include "micr.hpp"
#include <fstream>
#include <iostream>
#include <random>
#include <chrono>
int main(int argc,char**argv){
 if(argc<2)return 1;
 int digits[7]={},full[7]={},total=0;
 std::mt19937 rng(61317);
 double elapsed=0;
 for(int i=1;i<argc;i++){
   std::string name=argv[i],label;
   std::ifstream data(name,std::ios::binary);
   int w,h;if(!(data>>w>>h))return 2;
   data.get();std::vector<unsigned char> line(w*h);
   if(!data.read((char*)line.data(),w*h))return 3;
   auto base=name.substr(name.find_last_of('/')+1);
   std::ifstream gt("training/"+std::string(name.find("unseen/")==std::string::npos?"benchmark":"unseen")+"/"+base.substr(0,base.find('.'))+".txt");
   if(!std::getline(gt,label))return 4;
   std::string expected,number;
   for(char c:label)if(c!=' '){
     expected+=c>='A'?"TAUD"[c-'A']:c;
     if(c<'A')number+=c;
   }
   int W=w+120,H=std::max(280,W*2/5);
   total++;
   for(int kind=0;kind<7;kind++){
     double skew=kind==1?.083:kind==4?-.067:0;
     std::vector<unsigned char> pixels(W*H,233);
     for(int y=H/2;y<H;y++)for(int x=0;x<W;x++){
       int u=x-60,v=y-H*4/5+h/2-int(skew*(x-W/2));
       auto get=[&](int a,int b){return a>=0&&a<w&&b>=0&&b<h?int(line[b*w+a]):255;};
       int g=get(u,v);
       if(kind>=3)g=(4*g+get(u+1,v)+get(u-1,v)+get(u,v+1)+get(u,v-1))/8;
       if(kind==2||kind==4)g=55+115*x/W+g*79/255;
       int noise=kind==4?int(rng()%25)-12:0;
       pixels[y*W+x]=std::clamp(g+noise,0,255);
     }
     // Smaller print, true rotation and competing printed shapes.
     if(kind>=5){
       double a=kind==5?.057:-.095,scale=kind==5?.65:.48;
       double cs=cos(a)/scale,sn=sin(a)/scale;
       auto at=[&](int u,int v){return u>=0&&u<w&&v>=0&&v<h?int(line[v*w+u]):255;};
       for(int y=H/2;y<H;y++)for(int x=0;x<W;x++){
         double u=(x-W/2)*cs+(y-H*4/5)*sn+w*.5;
         double v=-(x-W/2)*sn+(y-H*4/5)*cs+h*.5;
         int l=int(floor(u)),t=int(floor(v));
         double f=u-l,g=v-t;
         double shade=(at(l,t)*(1-f)+at(l+1,t)*f)*(1-g)+(at(l,t+1)*(1-f)+at(l+1,t+1)*f)*g;
         int value=25+int(shade*.74)+int(rng()%19)-9;
         if(y==H*92/100)value=50;
         if(y>=H*56/100&&y<H*56/100+22&&x>W/6&&x<W/2&&x%16<11&&
             (x%16<3||y%7<3))value=35;
         pixels[y*W+x]=value;
       }
     }
     auto start=std::chrono::steady_clock::now();
     auto out=micr::scan(pixels.data(),W,H);
     elapsed+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
     std::string raw,num;
     for(char c:out.raw)if(c!=' '){raw+=c;if(c<'A')num+=c;}
     full[kind]+=raw==expected;digits[kind]+=num==number;
     if(raw!=expected&&std::getenv("DETAIL"))std::cerr<<base<<" "<<kind<<" "<<expected<<" "<<raw<<"\n";
   }
 }
 for(int k=0;k<7;k++)std::cout<<k<<" digits "<<digits[k]<<"/"<<total<<" controls "<<full[k]<<"/"<<total<<"\n";
 std::cout<<"Mean ms "<<elapsed/(7*total)<<"\n";
}
