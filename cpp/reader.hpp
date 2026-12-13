#pragma once
#include "micr.hpp"
#include "fields.hpp"
#include "cmc.hpp"
namespace micr {
inline std::string missingLine(){
 return R"({"raw":"","groups":[],"layout":null,"status":"unreadable","message":"No MICR code found"})";
}
// The digit classifier has no general-text rejection class. Require E-13B
// control marks plus a plausible run of digits before interpreting fields.
inline bool hasMicrLine(const std::string& line){
 int digits=0,unknown=0,marks=0,run=0,longest=0,groups=0;
 for(char c:line){
   if((c>='0'&&c<='9')||c=='?'){
     if(!run)++groups;
     longest=std::max(longest,++run);
     if(c=='?')++unknown;else ++digits;
   }else{
     run=0;
     if(c=='T'||c=='U'||c=='A'||c=='D')++marks;
   }
 }
 if(digits<5||longest<3||unknown*2>digits||marks==0)return false;
 if(marks>=2)return groups>=2||longest>=6;
 return digits>=9&&longest>=5&&groups>=2;
}
inline std::string readImage(const unsigned char* p,int w,int h,std::string hint){
 if(hint=="FR"||hint.empty()){
   auto line=cmc(p,w,h);
   if(hint=="FR")return line.empty()?missingLine():fields(line,"FR");
   if(!line.empty()){
     auto json=fields(line,"FR");
     if(json.find("bankZone")!=std::string::npos){
       json.replace(json.find("selected"),8,"inferred");return json;
     }
   }
 }
 auto best=scan(p,w,h);
 // Search overlapping strips without the bottom-half bias on uncropped photos.
 // Keep the live guide and successful lower-band scans on the fast path.
 if(p&&w>=60&&w<=4096&&h<=4096&&h>w/5&&!hasMicrLine(best.raw)){
   best={};
   int band=w/5;
   for(int y=0;;y=std::min(h-band,y+band/2)){
     auto candidate=scan(p+y*w,w,band);
     if(candidate.score>best.score&&hasMicrLine(candidate.raw))best=candidate;
     if(y==h-band)break;
   }
 }
 auto& line=best.raw;
 return hasMicrLine(line)?fields(line,hint):missingLine();
}
}
