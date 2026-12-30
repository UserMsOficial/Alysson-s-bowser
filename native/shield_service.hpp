#include "filter_index.hpp"
#include <array>
namespace protection{
const char* listKeys[]={"easylist","easyprivacy","portuguese"};
const char* titles[]={"EasyList","EasyPrivacy","EasyList Portuguese"};
using Bundle=array<shared_ptr<const filters::Index>,3>;
Bundle current;
bool working=false;
bool enabled(string site){return !site.empty()&&prefs.value("shield",true)&&!matchesDomain(site,exceptions);}
void reset(Ref t){t->blocked=0;t->blockedHosts.clear();SetTimer(win,15,160,nullptr);}
void stats(){
 J data=J::array();
 for(int i=0;i<3;i++)if(current[i])data.push_back({{"key",listKeys[i]},{"version",current[i]->version},{"count",current[i]->count()}});
 send({{"event","filterStats"},{"lists",data},{"busy",working}});
}
shared_ptr<const filters::Index> parse(const string& data,int i){
 if(data.size()>10000000||!data.starts_with("[Adblock")||data.find(string("! Title: ")+titles[i]+"\n")==string::npos||data.find("! Licence: https://easylist.to/pages/licence.html")==string::npos||data.find('\0')!=string::npos)return {};
 auto result=make_shared<filters::Index>(data);
 if(result->version.size()!=12||result->count()<(i==2?100:10000))return {};
 return result;
}
void load(){
 for(int i=0;i<3;i++){
  auto text=resource(i==2?106:103+i);current[i]=parse(text,i);
  try{
   auto path=base/L"Shield"/listKeys[i];
   if(fs::file_size(path)>10000000)continue;
   ifstream f(path,ios::binary);string raw((istreambuf_iterator<char>(f)),{});
   auto next=parse(raw,i);if(next&&(!current[i]||next->version>=current[i]->version))current[i]=next;
  }catch(...){}
 }
}
int decide(const string& site,const string& h,string_view path,unsigned type){
 if(!enabled(site)||h.empty())return 0;
 if(matchesDomain(h,extraRules))return 1;
 // Protect video playback, manifests, sign-in and the channel page.
 if(filters::youtube(h))return filters::adEndpoint(h,path)?1:0;
 if(filters::suffix(h,"googlevideo.com"))return 0;
 if(h==site&&!prefs.value("rigorous",false))return 0;
 bool third=!filters::suffix(site,h)&&!filters::suffix(h,site);
 int result=0;
 for(int i=0;i<3;i++){
  if(!current[i]||!prefs.value(listKeys[i],true))continue;
  int match=current[i]->match(h,path,third,site,type);
  if(match==2)return -1;
  if(match==1)result=i==1?2:1;
 }
 if(!result&&third&&prefs.value("easylist",true)&&(filters::adEndpoint(h,path)||filters::suffix(h,"adnxs.com")||filters::suffix(h,"adsystem.com")||filters::suffix(h,"amazon-adsystem.com")))result=1;
 if(!result&&third&&prefs.value("easyprivacy",true)&&(filters::suffix(h,"google-analytics.com")||filters::suffix(h,"pixel.facebook.com")||filters::suffix(h,"clarity.ms")||filters::suffix(h,"hotjar.com")))result=2;
 return result;
}
void cosmetics(Ref t){
 auto h=t->site;if(!enabled(h)||!t->v||t->dead||!filters::validHost(h)||t->id<=0)return;
 string css;
 bool rigorous=prefs.value("rigorous",false);
 for(int i:{0,2})if(current[i]&&prefs.value(listKeys[i],true))current[i]->cosmetic(h,rigorous,css);
 static const string code=resource(107);
 auto js=code+"("+dump(h)+","+dump(css)+","+dump(prefs.value("cleanLinks",true))+","+dump(prefs.value("httpsFirst",true))+","+dump(filters::youtube(h))+");";
 t->v->ExecuteScript(wide(js).c_str(),nullptr);
}
void cookies(Ref t){
 if(!t||!t->v||t->dead||t->id< -1)return;
 bool block=priv||t->space==4||(enabled(t->site)&&(prefs.value("thirdCookies",true)||prefs.value("rigorous",false)));
 if(block==t->cookieRestriction)return;
 t->cookieRestriction=block;
 J args={{"enableThirdPartyCookieRestriction",block},{"disableThirdPartyCookieMetadata",block},{"disableThirdPartyCookieHeuristics",block}};
 auto hr=t->v->CallDevToolsProtocolMethod(L"Network.setCookieControls",wide(dump(args)).c_str(),CB(CallDevToolsProtocolMethodCompletedHandler,[t,block](HRESULT hr,LPCWSTR){
  if(FAILED(hr)&&block){t->cookieRestriction=false;trace("Shield: cookie controls unavailable");toast(english?"Cookie protection unavailable.":"Proteção de cookies indisponível.");}
 }));
 if(FAILED(hr)){t->cookieRestriction=false;trace("Shield: cookie controls failed");}
}
}
