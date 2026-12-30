#pragma once
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <set>
#include <sstream>
namespace filters {
using namespace std;
inline bool validHost(string_view h){
 return h.size()>3&&h.size()<=253&&h.find('.')!=h.npos&&h.front()!='.'&&h.back()!='.'&&h.find("..")==h.npos&&h.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-")==h.npos;
}
inline bool suffix(string_view host,string_view name){
 return host==name||(host.size()>name.size()&&host.ends_with(name)&&host[host.size()-name.size()-1]=='.');
}
inline bool simple(string_view selector){
 return selector.size()>2&&selector.size()<100&&(selector.front()=='.'||selector.front()=='#')&&selector.substr(1).find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==selector.npos;
}
inline string lower(string s){for(char& c:s)if(c>='A'&&c<='Z')c+=32;return s;}
struct Index{
 vector<string> hosts,external,allow;
 map<string,vector<string>,less<>> paths,hide;
 set<string> excluded;
 string version;
 size_t count()const{return hosts.size()+external.size()+paths.size()+hide.size();}
 explicit Index(const string& raw){
  istringstream in(raw);string s;int lines=0;
  while(getline(in,s)){
   if(++lines>300000)throw runtime_error("large list");
   if(!s.empty()&&s.back()=='\r')s.pop_back();
   if(s.starts_with("! Version: ")&&s.size()<=32&&s.substr(11).find_first_not_of("0123456789")==s.npos)version=s.substr(11);
   if(s.empty()||s.size()>600||s[0]=='!'||s[0]=='[')continue;
   auto unhide=s.find("#@#");if(unhide!=s.npos){excluded.insert(s.substr(unhide+3));continue;}
   auto mark=s.find("##");
   if(mark!=s.npos){
    auto selector=s.substr(mark+2);if(!simple(selector))continue;
    if(!mark){if(hide[""].size()<4096)hide[""].push_back(selector);continue;}
    istringstream sites(s.substr(0,mark));string h;
    while(getline(sites,h,','))if(validHost(h)&&hide[h].size()<512)hide[h].push_back(selector);
    continue;
   }
   bool exception=s.starts_with("@@||");if(!exception&&!s.starts_with("||"))continue;
   s.erase(0,exception?4:2);
   auto end=s.find_first_of("^/$");if(end==s.npos)continue;
   auto h=lower(s.substr(0,end));if(!validHost(h))continue;
   auto rule=s.substr(end);
   if(exception){allow.push_back(h);continue;}
   if(rule=="^")hosts.push_back(h);
   else if(rule=="^$third-party"||rule=="^$3p")external.push_back(h);
   else if(rule.size()>4&&rule.front()=='/'&&rule.find_first_of("*^$|?#")==rule.npos&&paths[h].size()<512)paths[h].push_back(lower(rule));
  }
  for(auto v:{&hosts,&allow,&external}){sort(v->begin(),v->end());v->erase(unique(v->begin(),v->end()),v->end());}
 }
 // 2 = exception, 1 = match, 0 = no match. No full-list traversal.
 int match(string_view host,string_view path,bool third)const{
  bool found=false;
  while(!host.empty()){
   if(binary_search(allow.begin(),allow.end(),host))return 2;
   if(binary_search(hosts.begin(),hosts.end(),host)||(third&&binary_search(external.begin(),external.end(),host)))found=true;
   auto it=paths.find(host);
   if(it!=paths.end()){auto p=lower(string(path.substr(0,4096)));for(auto& prefix:it->second)if(p.starts_with(prefix)){found=true;break;}}
   auto dot=host.find('.');if(dot==host.npos)break;host.remove_prefix(dot+1);
  }
  return found;
 }
 void cosmetic(string_view host,bool generic,string& out)const{
  for(;;){
   auto it=hide.find(host);
   if(it!=hide.end())for(auto& selector:it->second){
    if(out.size()>48000)return;
    if(!excluded.contains(selector))out+=","+selector;
   }
   if(host.empty())break;
   auto dot=host.find('.');if(dot==host.npos){if(!generic)break;host={};}else host.remove_prefix(dot+1);
  }
 }
};
inline bool youtube(string_view host){return suffix(host,"youtube.com")||suffix(host,"youtube-nocookie.com");}
inline bool adEndpoint(string_view host,string_view path){
 if(youtube(host))return path.starts_with("/pagead/")||path.starts_with("/api/stats/ads")||path.starts_with("/get_midroll_info")||path.starts_with("/ptracking?")||path.starts_with("/youtubei/v1/player/ad_break");
 return suffix(host,"doubleclick.net")||suffix(host,"googlesyndication.com")||suffix(host,"googleadservices.com");
}
}
