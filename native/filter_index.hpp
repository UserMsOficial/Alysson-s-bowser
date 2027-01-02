#pragma once
#include "suffix.hpp"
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
struct Scoped{
 string prefix;vector<string> sites;
 bool third=false,first=false,sub=false,exact=false;unsigned types=0,exceptTypes=0;
 bool pathMatches(string_view path)const{
  if(prefix.empty())return true;
  path=path.substr(0,4096);
  size_t pos=0,start=0;
  for(;;){
   auto star=prefix.find('*',start);
   auto segment=string_view(prefix).substr(start,star-start);
   auto hit=start?path.find(segment,pos):path.starts_with(segment)?0:path.npos;
   if(hit==path.npos)return false;
   if(star==prefix.npos)return !exact||(start?path.substr(pos).ends_with(segment):path.size()==segment.size());
   pos=hit+segment.size();start=star+1;
  }
 }
 bool matches(string_view site,string_view path,bool remote,unsigned type)const{
  if((third&&!remote)||(first&&remote)||(exceptTypes&type)||(types&&!(type&types))||!pathMatches(path))return false;
  bool positive=false,hit=false;
  for(auto& s:sites){
   if(s[0]=='~'){if(suffix(site,string_view(s).substr(1)))return false;}
   else{positive=true;if(suffix(site,s))hit=true;}
  }
  return !positive||hit;
 }
};
struct Index{
 map<string,vector<pair<bool,Scoped>>,less<>> scoped;
 vector<string> hosts,external,allow;
 map<string,vector<string>,less<>> paths,hide;
 set<string> excluded;
 string version;
 size_t count()const{return hosts.size()+external.size()+paths.size()+hide.size()+scoped.size();}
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
   bool exception=s.starts_with("@@");if(exception)s.erase(0,2);
   if(s.starts_with("||"))s.erase(0,2);
   else if(s.starts_with("|http*://"))s.erase(0,9);
   else continue;
   bool sub=s.starts_with("*.");if(sub)s.erase(0,2);
   auto end=s.find_first_of("^/$");if(end==s.npos)continue;
   auto h=lower(s.substr(0,end));if(!validHost(h))continue;
   auto rule=s.substr(end);
   if(!sub&&exception&&rule=="^"){allow.push_back(h);continue;}
   if(sub||exception||rule.find_first_of("*|")!=rule.npos||rule.find('$')!=rule.npos&&rule!="^$third-party"&&rule!="^$3p"){
    auto opt=rule.find('$');auto pre=rule.substr(0,opt);
    Scoped spec;spec.sub=sub;if(pre.ends_with("|")){spec.exact=true;pre.pop_back();}
    if(pre!="^"&&(pre.empty()||pre[0]!='/'||pre.find_first_of("^|")!=pre.npos))continue;
    if(pre!="^")spec.prefix=pre;
    bool supported=true;
    if(opt!=rule.npos){
     istringstream options(rule.substr(opt+1));string part;
     while(getline(options,part,',')){
      if(part=="third-party"||part=="3p")spec.third=true;
      else if(part=="~third-party"||part=="~3p"||part=="1p")spec.first=true;
      else if(part=="~script")spec.exceptTypes|=1;
      else if(part=="~image")spec.exceptTypes|=2;
      else if(part=="~stylesheet")spec.exceptTypes|=8;
      else if(part=="script")spec.types|=1;
      else if(part=="image")spec.types|=2;
      else if(part=="xmlhttprequest"||part=="xhr")spec.types|=4;
      else if(part=="stylesheet")spec.types|=8;
      else if(part=="media")spec.types|=16;
      else if(part=="subdocument")spec.types|=32;
      else if(part.starts_with("domain=")){
       istringstream input(part.substr(7));string site;
       while(getline(input,site,'|')){
        if(site.empty()||!validHost(site[0]=='~'?site.substr(1):site)){supported=false;break;}
        spec.sites.push_back(site);
       }
       if(spec.sites.empty())supported=false;
      }else supported=false;
     }
    }
    if(supported&&scoped[h].size()<512)scoped[h].emplace_back(exception,move(spec));
    continue;
   }
   if(rule=="^")hosts.push_back(h);
   else if(rule=="^$third-party"||rule=="^$3p")external.push_back(h);
   else if(rule.size()>4&&rule.front()=='/'&&rule.find_first_of("*^$|?#")==rule.npos&&paths[h].size()<512)paths[h].push_back(lower(rule));
  }
  for(auto v:{&hosts,&allow,&external}){sort(v->begin(),v->end());v->erase(unique(v->begin(),v->end()),v->end());}
 }
 // 2 = exception, 1 = match, 0 = no match. No full-list traversal.
 int match(string_view host,string_view path,bool third,string_view site={},unsigned type=0)const{
  auto original=host;bool found=false;
  while(!host.empty()){
   auto scopedRules=scoped.find(host);
   if(scopedRules!=scoped.end())for(auto& [except,rule]:scopedRules->second)if((!rule.sub||original!=host)&&rule.matches(site,path,third,type)){if(except)return 2;found=true;}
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
