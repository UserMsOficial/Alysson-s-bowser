#include "filter_index.hpp"
#include <fstream>
#include <cassert>
#include <iostream>
using namespace filters;
int main(){
 Index scoped("||ads.test^\n@@||ads.test/banner$domain=news.test\n||cdn.test^$script,third-party\n");
 assert(scoped.match("ads.test","/banner",true,"news.test",2)==2);
 assert(scoped.match("ads.test","/banner",true,"www.youtube.com",2)==1);
 assert(scoped.match("ads.test","/different",true,"news.test",2)==1);
 assert(scoped.match("cdn.test","/file",true,"news.test",2)==0&&scoped.match("cdn.test","/file",true,"news.test",1)==1);
 Index sample("||ads.example.org^\n@@||ok.ads.example.org^\n||cdn.test/banners/\n||tracker.example^$third-party\nexample.org##.commercial\n##.bad{}\n##.allowed\nexample.org#@#.allowed\n");
 assert(sample.match("sub.ads.example.org","/",true)==1&&sample.match("ok.ads.example.org","/",true)==2);
 assert(!sample.match("notads.example.org","/",true)&&!sample.match("tracker.example","/",false));
 assert(sample.match("cdn.test","/banners/img",true)==1&&!sample.match("cdn.test","/article",true));
 string css;sample.cosmetic("www.example.org",true,css);assert(css==",.commercial");
 assert(!adEndpoint("www.youtube.com","/youtubei/v1/player?x")&&adEndpoint("www.youtube.com","/pagead/adview")&&!adEndpoint("evil-youtube.com","/pagead/adview"));
 for(string name:{"easylist","easyprivacy","portuguese"}){
  ifstream f("build/"+name);string raw((istreambuf_iterator<char>(f)),{});Index ix(raw);
  cout<<name<<" "<<ix.version<<" "<<ix.count()<<" keys"<<endl;
  assert(ix.count()>(name=="portuguese"?100:10000)&&!ix.version.empty());
 }
}
