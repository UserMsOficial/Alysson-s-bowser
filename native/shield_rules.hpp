#include "shield_service.hpp"
void reportBlocked(){
 for(auto&[id,t]:tabs)if(t->visible&&id>0)
  send({{"event","shield"},{"id",id},{"count",t->blocked},{"domains",t->blockedHosts},{"host",t->site}});
}
void preconnect(Ref tab){
 if(priv||recovery||tab->id!=0||!tab->v||!prefs.value("connect",false)||!saved.contains("history"))return;
 map<string,int> count;int n=0;
 for(auto&row:saved["history"]){
  if(++n>150)break;if(!row.is_object()||!row["url"].is_string())continue;
  string url=row["url"];if(!url.starts_with("https://"))continue;
  auto h=domain(url);if(h.find('.')!=h.npos&&h.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-")==h.npos)++count[h];
 }
 vector<pair<int,string>> rank;for(auto&[h,c]:count)if(c>1)rank.emplace_back(c,h);
 sort(rank.rbegin(),rank.rend());J origins=J::array();
 for(auto&[c,h]:rank){origins.push_back("https://"+h);if(origins.size()==2)break;}
 if(origins.empty())return;
 auto js=wide("if(location.href==='about:blank')for(const origin of "+dump(origins)+"){let l=document.createElement('link');l.rel='preconnect';l.href=origin;document.head.append(l)}");
 tab->v->ExecuteScript(js.c_str(),nullptr);
}
