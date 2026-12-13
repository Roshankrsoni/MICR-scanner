#pragma once
#include <string>
#include <vector>
namespace micr {
inline bool aba(const std::string& s){
 if(s.size()!=9||s=="000000000")return false;
 int sum=0, factor[]={3,7,1};
 for(int i=0;i<9;i++){
   if(s[i]<'0'||s[i]>'9')return false;
   sum+=(s[i]-'0')*factor[i%3];
 }
 return sum%10==0;
}
// The decoder's alphabet is restricted to numeric ASCII, controls and '?'.
inline std::string fields(std::string raw,std::string hint=""){
 std::vector<std::string> g;
 std::string cur;
 for(char& c:raw){
   if(std::string("0123456789?TADU ").find(c)==std::string::npos)c='?';
   if((c>='0'&&c<='9')||c=='?')cur+=c;
   else if(!cur.empty()){g.push_back(cur);cur.clear();}
 }
 if(!cur.empty())g.push_back(cur);
 std::string status=raw.empty()?"unreadable":"review";
 std::string country,values,groups="[";
 auto add=[&](std::string name,std::string value){
   if(value.empty())return;
   values+=",\""+name+"\":\""+value+"\"";
 };
 for(auto& v:g){if(groups.size()>1)groups+=",";groups+="\""+v+"\"";}
 groups+="]";
 if(raw.find('?')!=std::string::npos||g.size()<2)status=raw.empty()?"unreadable":"partial";
 if(raw.size()>2&&raw.back()=='A'&&raw.find('A')!=raw.size()-1&&!g.empty()){
   add("amountField",g.back());g.pop_back();
 }
 const size_t n=g.size();
 if(hint=="FR"||hint=="AU"||hint=="IL"||hint=="KW"||hint=="AE"){
   country=hint;
   if(n)status="partial";
   if(hint=="FR"&&n==3&&g[0].size()==7&&g[1].size()==12&&g[2].size()==12){
     add("chequeNumber",g[0]);add("bankZone",g[1]);add("accountZone",g[2]);
   }else if(hint=="AU"&&n>=3){
     bool split=n>=4&&g[1].size()==3&&g[2].size()==3;
     if(split||g[1].size()==6){
       add("chequeNumber",g[0]);add("bsb",split?g[1]+g[2]:g[1]);
       add("accountNumber",g[split?3:2]);
       if(n>(split?4:3))add("transactionCode",g[split?4:3]);
     }
   }else if(hint=="IL"&&n==4&&g[1].size()==2&&g[2].size()==3){
     add("chequeNumber",g[0]);add("bankCode",g[1]);add("branchCode",g[2]);add("accountNumber",g[3]);
   }else if((hint=="KW"||hint=="AE")&&n==3&&g[0].size()<=8&&g[1].size()>=3&&g[2].size()>=6){
     add("chequeNumber",g[0]);add("sortCode",g[1]);add("accountNumber",g[2]);
   }
 }else if(n>=3&&g[0].size()>=3&&g[0].size()<=6&&g[1].size()==5&&g[2].size()==3){
   country="CA";
   add("chequeNumber",g[0]);add("branchNumber",g[1]);add("institutionNumber",g[2]);
   add("transitNumber",g[1]+"-"+g[2]);
   std::string account;
   for(size_t i=3;i<n;i++){if(i>3)account+="-";account+=g[i];}
   add("accountNumber",account);
   if(account.empty())status="partial";
 }else if(n>=3&&n<=5&&g[0].size()==6&&g[1].size()==9&&
          (g[2].size()==2||g[2].size()==3||((g[2].size()==6||g[2].size()==7)&&n>=4&&g[3].size()<=3))&&
          raw.find("T"+g[1]+"T")==std::string::npos){
   country="IN";add("chequeNumber",g[0]);add("micrCode",g[1]);
   add("cityCode",g[1].substr(0,3));add("bankCode",g[1].substr(3,3));add("branchCode",g[1].substr(6));
   size_t transaction=g[2].size()>3?3:2;
   if(transaction==3)add("accountField",g[2]);
   add("transactionCode",g[transaction]);
   if(n>transaction+1&&g[transaction+1].size()==13)add("amountFieldINRPaise",g[transaction+1]);
 }else if(n){
   int idx=-1;
   for(size_t i=0;i<n&&i<2;i++){
     if(g[i].size()==9&&raw.find("T"+g[i]+"T")!=std::string::npos){idx=int(i);break;}
   }
   if(idx<0&&n==3&&g[0].size()==9&&raw.rfind(g[0]+"T",0)==0&&g[2].size()<=6){
     idx=0;status="partial";
   }
   if(idx<0&&aba(g[0]))idx=0;
   if(idx<0&&n>=3&&aba(g[1])&&g[0].size()<=8)idx=1;
   if(idx>=0){
     country="US";add("routingNumber",g[idx]);
     bool valid=aba(g[idx]);
     values+=std::string(",\"routingChecksumValid\":")+(valid?"true":"false");
     // Some US banks print the serial first, then a spaced on-us account.
     // Require a trailing on-us marker and no earlier on-us separator.
     bool serialFirst=idx==0&&n>=3&&g[1].size()>=3&&g[1].size()<=6&&
       raw.back()=='U'&&raw.find('U')==raw.size()-1&&raw.find("T"+g[0]+"T")!=std::string::npos;
     if(serialFirst){
       std::string account;
       for(size_t i=2;i<n;i++)account+=g[i];
       if(account.size()>g[1].size()){
         add("chequeNumber",g[1]);add("accountNumber",account);
       }else status="partial";
     }else{
       if(idx==1)add("chequeNumber",g[0]);
       if(n>size_t(idx+1))add("accountNumber",g[idx+1]);
       else status="partial";
       if(idx==0&&n==3)add("chequeNumber",g[2]);
       if(n>3)status="partial";
     }
     if(!valid)status="partial";
   }
 }
 if(!hint.empty()&&country!=hint){
   country=hint;values.clear();if(!raw.empty())status="partial";
 }
 if(country.empty()&&!raw.empty())status="partial";
 if(!country.empty()){
   std::string type=country=="US"?"USA":country=="CA"?"CAN":country=="IN"?"IND":country=="AU"?"AUS":country=="IL"?"ISR":country=="KW"?"KWT":country=="AE"?"UAE":"FRA";
   add("checkType",type+"Check");
   add("layoutSource",hint.empty()?"inferred":"selected");
 }
 return "{\"raw\":\""+raw+"\",\"groups\":"+groups+",\"status\":\""+status+
    "\",\"layout\":"+(country.empty()?"null":"\""+country+"\"")+values+"}";
}
}
