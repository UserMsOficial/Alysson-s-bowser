#include <winhttp.h>
#include <psapi.h>
#include <set>
#include <thread>
#include <bcrypt.h>
string incoming;
bool recovered=false,unclean=false;
bool writeJson(fs::path path,const J& data){
 auto tmp=path;tmp+=L".tmp";
 ofstream out(tmp,ios::binary);out<<dump(data);out.close();
 return out&&MoveFileEx(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
#include "profile.hpp"
void registerBrowser(){
 if(priv||recovery||!fs::exists(exe.parent_path()/L"AetherMaintenance.exe"))return;
 auto uninstall=L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\AetherBrowser";
 wchar_t installed[32768]{};DWORD n=sizeof installed;
 if(RegGetValueW(HKEY_CURRENT_USER,uninstall,L"InstallLocation",RRF_RT_REG_SZ,nullptr,installed,&n)==ERROR_SUCCESS&&!_wcsicmp(installed,exe.parent_path().c_str())){
  uint64_t bytes=0;error_code ec;
  for(auto name:{L"Aether.exe",L"AetherMaintenance.exe",L"WebView2Loader.dll",L"WebView2-LICENSE.txt",L"WebView2-NOTICE.txt",L"LICENSES.txt",L"Guia.txt",L"canal.json",L"Desinstalar.exe"}){
   auto size=fs::file_size(exe.parent_path()/name,ec);if(!ec)bytes+=size;
  }
  DWORD kb=DWORD((bytes+1023)/1024);
  RegSetKeyValueW(HKEY_CURRENT_USER,uninstall,L"EstimatedSize",REG_DWORD,&kb,sizeof kb);
  RegSetKeyValueW(HKEY_CURRENT_USER,uninstall,L"Publisher",REG_SZ,L"Aether Project",sizeof(L"Aether Project"));
 }
 auto put=[](wstring k,wstring n,wstring s){
  RegSetKeyValueW(HKEY_CURRENT_USER,k.c_str(),n.c_str(),REG_SZ,s.c_str(),DWORD((s.size()+1)*sizeof(wchar_t)));
 };
 wstring root=L"Software\\Clients\\StartMenuInternet\\AetherBrowser",cap=root+L"\\Capabilities",app=L"Software\\Classes\\AetherHTML";
 auto cmd=L"\""+exe.wstring()+L"\" \"%1\"";
 put(root,L"",brand);put(root+L"\\shell\\open\\command",L"",L"\""+exe.wstring()+L"\"");
 put(root+L"\\DefaultIcon",L"",exe.wstring()+L",0");
 put(cap,L"ApplicationName",brand);put(cap,L"ApplicationDescription",L"Navegador da Web • Beta 1.0");
 for(auto p:{L"http",L"https"})put(cap+L"\\URLAssociations",p,L"AetherHTML");
 put(app,L"",brand);put(app,L"FriendlyTypeName",brand);
 put(app+L"\\Application",L"ApplicationName",brand);
 put(app+L"\\Application",L"ApplicationIcon",exe.wstring()+L",0");
 put(L"Software\\Classes\\Applications\\Aether.exe",L"FriendlyAppName",brand);
 put(L"Software\\Classes\\Applications\\Aether.exe\\shell\\open\\command",L"",cmd);
 put(app,L"URL Protocol",L"");put(app+L"\\DefaultIcon",L"",exe.wstring()+L",0");
 put(app+L"\\shell\\open\\command",L"",cmd);put(L"Software\\RegisteredApplications",L"Aether Browser",cap);
 SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,nullptr,nullptr);
}
string domain(string url){
 if(!http(url))return {};
 auto w=wide(url);URL_COMPONENTS c{sizeof(c)};c.dwHostNameLength=-1;
 if(!WinHttpCrackUrl(w.c_str(),0,0,&c)||!c.dwHostNameLength)return {};
 string h=utf(wstring(c.lpszHostName,c.dwHostNameLength));
 for(auto&ch:h)if(ch>='A'&&ch<='Z')ch+=32;
 while(!h.empty()&&h.back()=='.')h.pop_back();
 return h;
}
bool matchesDomain(string host,const set<string>& rules){
 while(!host.empty()){
  if(rules.contains(host))return true;
  auto p=host.find('.');if(p==string::npos)break;host.erase(0,p+1);
 }
 return false;
}
set<string> extraRules,exceptions;
void rules(){
 auto parse=[](string s){set<string> r;istringstream in(s.substr(0,64000));while(in>>s){
  auto h=domain("https://"+s);if(h.size()>2&&h.find('.')!=string::npos)r.insert(h);
 }return r;};
 extraRules=parse(prefs.value("filters",""));exceptions=parse(prefs.value("allow",""));
}
#include "shield_rules.hpp"
int ads=0,trackers=0;
void shield(Ptr<View> v,weak_ptr<Tab> weak){
 static const set<string> adHosts={"doubleclick.net","googlesyndication.com","googleadservices.com","adservice.google.com","securepubads.g.doubleclick.net","ads.youtube.com","adnxs.com","amazon-adsystem.com","adsystem.com","adform.net","adsrvr.org","ads-twitter.com","advertising.com","pubmatic.com","openx.net","rubiconproject.com","smartadserver.com","taboola.com","outbrain.com","criteo.com","criteo.net","casalemedia.com","yieldmo.com","bidswitch.net","sharethrough.com","adroll.com","teads.tv","moatads.com","media.net","ad.doubleclick.net","zedo.com","ads.yahoo.com","ads.linkedin.com","adserver.com","mgid.com","adzerk.net","popads.net","propellerads.com","indexexchange.com","adsmoloco.com","adsafeprotected.com","doubleverify.com","adtech.de","undertone.com","revcontent.com","adcolony.com","unityads.unity3d.com"};
 static const set<string> metrics={"google-analytics.com","analytics.google.com","hotjar.com","hotjar.io","clarity.ms","bat.bing.com","scorecardresearch.com","pixel.facebook.com","analytics.tiktok.com","analytics.twitter.com","pixel.wp.com","quantserve.com","demdex.net","mathtag.com","bluekai.com","rlcdn.com","omtrdc.net","segment.io","api.segment.io","api.mixpanel.com","mouseflow.com","fullstory.com","luckyorange.com","snap.licdn.com","px.ads.linkedin.com","stats.g.doubleclick.net","mc.yandex.ru","pixel.quantserve.com","tracking.tradedoubler.com","beacon.krxd.net","stats.wp.com","static.ads-twitter.com","tr.snapchat.com"};
 EventRegistrationToken tok{};
 v->AddWebResourceRequestedFilter(L"http*://*/*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
 v->add_WebResourceRequested(CB(WebResourceRequestedEventHandler,[weak](View*,ICoreWebView2WebResourceRequestedEventArgs*a){
  auto t=weak.lock();if(!t||!prefs.value("shield",true)||matchesDomain(t->site,exceptions))return;
  Ptr<ICoreWebView2WebResourceRequest> req;a->get_Request(&req);if(!req)return;
  auto uri=READ(req,Uri),host=domain(uri);if(host.empty()||host==t->site)return;
  static const Domains easy(103),privacyList(104);
  bool ad=(prefs.value("easylist",true)&&easy.has(host))||matchesDomain(host,adHosts)||matchesDomain(host,extraRules);
  if(!ad&&!(prefs.value("easyprivacy",true)&&privacyList.has(host))&&!matchesDomain(host,metrics)&&!uri.starts_with("https://www.facebook.com/tr/")&&!uri.starts_with("https://www.facebook.com/tr?"))return;
  Ptr<ICoreWebView2WebResourceResponse> res;
  auto context=t->context?t->context:env;if(context&&SUCCEEDED(context->CreateWebResourceResponse(nullptr,403,L"Blocked by Aether",L"Cache-Control: no-store",&res))&&SUCCEEDED(a->put_Response(res.Get()))){
   if(ad)++ads;else ++trackers;++t->blocked;SetTimer(win,15,200,nullptr);
  }
 }),&tok);
}
#include "site_rules.hpp"
struct Usage{J rows=J::array();uint64_t bytes=0;};
Usage memorySnapshot(bool details){
 Usage result;set<DWORD> seen;set<ICoreWebView2Environment10*> contexts;
 auto add=[&](DWORD pid,int kind){
  if(!pid||!seen.insert(pid).second)return;
  PROCESS_MEMORY_COUNTERS mem{sizeof(mem)};HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ,FALSE,pid);
  if(!h)return;
  bool ok=GetProcessMemoryInfo(h,&mem,sizeof mem);CloseHandle(h);if(!ok)return;
  result.bytes+=mem.WorkingSetSize;
  if(details)result.rows.push_back({{"pid",pid},{"kind",kind},{"ram",mem.WorkingSetSize}});
 };
 auto collect=[&](ICoreWebView2Environment10* ctx){
  if(!ctx||!contexts.insert(ctx).second)return;
  Ptr<ICoreWebView2ProcessInfoCollection> all;
  if(FAILED(ctx->GetProcessInfos(&all))||!all)return;
  UINT n=0;all->get_Count(&n);for(UINT i=0;i<n;i++){
   Ptr<ICoreWebView2ProcessInfo> p;all->GetValueAtIndex(i,&p);if(!p)continue;
   INT32 id=0;COREWEBVIEW2_PROCESS_KIND k{};p->get_ProcessId(&id);p->get_Kind(&k);add(id,int(k));
  }
 };
 add(GetCurrentProcessId(),-1);collect(env.Get());if(shell)collect(shell->context.Get());
 for(auto& [id,t]:tabs)if(t)collect(t->context.Get());
 return result;
}
void tasks(){
 auto usage=memorySnapshot(true);MEMORYSTATUSEX ram{sizeof ram};GlobalMemoryStatusEx(&ram);
 int sleeping=0;for(auto&[id,t]:tabs)if(id>0&&t&&t->sleep)++sleeping;
 send({{"event","tasks"},{"list",usage.rows},{"bytes",usage.bytes},{"total",ram.ullTotalPhys},{"sleeping",sleeping},{"ads",ads},{"trackers",trackers}});
}
