#define UNICODE
#define _UNICODE
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commdlg.h>
#include <shlwapi.h>
#include <dwmapi.h>
#include <wrl/client.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <functional>
#include <map>
#include <mutex>
#include <deque>
#include <memory>
#include <string>
#include <nlohmann/json.hpp>
#include "WebView2.h"
#include <bits.h>
using namespace std;
namespace fs=std::filesystem;
using J=nlohmann::json;
template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
using View=ICoreWebView2;
using Ctrl=ICoreWebView2Controller;
using Env=ICoreWebView2Environment;
using Ext=ICoreWebView2BrowserExtension;
using Job=ICoreWebView2DownloadOperation;
using Opt=ICoreWebView2EnvironmentOptions;
using Opt6=ICoreWebView2EnvironmentOptions6;
const wchar_t* brand=L"Aether Browser";
HWND win;
fs::path base;
bool priv=false,closing=false,full=false;
Ptr<ICoreWebView2Environment10> env;
Ptr<ICoreWebView2Profile7> profile;
J prefs=J::object(),saved=J::object();
wstring wide(string s){int n=MultiByteToWideChar(CP_UTF8,0,s.data(),s.size(),0,0);wstring w(n,0);if(n)MultiByteToWideChar(CP_UTF8,0,s.data(),s.size(),w.data(),n);return w;}
string utf(wstring s){int n=WideCharToMultiByte(CP_UTF8,0,s.data(),s.size(),0,0,0,0);string t(n,0);if(n)WideCharToMultiByte(CP_UTF8,0,s.data(),s.size(),t.data(),n,0,0);return t;}
string take(wchar_t* p){string s=p?utf(p):"";CoTaskMemFree(p);return s;}
#define READ(obj,prop) ([&](){LPWSTR v_=nullptr;(obj)->get_##prop(&v_);return take(v_);}())
#define AS(obj,T) ([&](){Ptr<T> b_;if(obj)(obj)->QueryInterface(IID_##T,(void**)b_.GetAddressOf());return b_;}())
bool http(const string& u){
 if(u.empty()||u.size()>16384||(!u.starts_with("https://")&&!u.starts_with("http://")))return false;
 for(unsigned char c:u)if(c<=32||c==127||c=='\\'||c=='"')return false;
 auto w=wide(u);URL_COMPONENTS c{sizeof(c)};c.dwHostNameLength=c.dwUserNameLength=c.dwPasswordLength=-1;
 return WinHttpCrackUrl(w.c_str(),0,0,&c)&&c.dwHostNameLength&&!c.dwUserNameLength&&!c.dwPasswordLength;
}
bool locked=false;
void eco(bool force=false);
bool recovery=false,painted=false,warned=false;
fs::path logPath,exe;
ULONGLONG boot=GetTickCount64();
void trace(string text){
 if(logPath.empty()||priv)return;
 SYSTEMTIME t;GetLocalTime(&t);char line[128];
 snprintf(line,sizeof line,"%04d-%02d-%02d %02d:%02d:%02d.%03d [%lu +%llums] ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,GetCurrentProcessId(),GetTickCount64()-boot);
 error_code ec;if(auto n=fs::file_size(logPath,ec);!ec&&n>256*1024)
  MoveFileEx(logPath.c_str(),(logPath.parent_path()/L"logs-anteriores.txt").c_str(),MOVEFILE_REPLACE_EXISTING);
 ofstream f(logPath,ios::binary|ios::app);f<<line<<text<<"\r\n";
}
bool checked(string step,HRESULT hr){
 char code[24];snprintf(code,sizeof code,"0x%08lX",(unsigned long)hr);
 trace(string(step)+" HRESULT="+code);return SUCCEEDED(hr);
}
void startLog(){
 wchar_t p[32768];GetModuleFileName(nullptr,p,32768);exe=p;
 for(auto candidate:{exe.parent_path()/L"logs.txt",base/L"logs.txt"}){
  error_code ec;auto size=fs::file_size(candidate,ec);
  if(!ec&&size>256*1024)MoveFileEx(candidate.c_str(),(candidate.parent_path()/L"logs-anteriores.txt").c_str(),MOVEFILE_REPLACE_EXISTING);
  ofstream f(candidate,ios::binary|ios::app);if(!f)continue;
  logPath=candidate;break;
 }
 trace(string("=== Aether / inicializacao D1 / ")+(recovery?"recuperacao":priv?"privado":"normal")+" ===");
}
void openLog(){
 if(logPath.empty()){MessageBox(win,L"Não foi possível gravar o log. Verifique as permissões da pasta.",brand,MB_ICONWARNING);return;}
 auto arg=L"\""+logPath.wstring()+L"\"";
 ShellExecute(win,L"open",L"notepad.exe",arg.c_str(),nullptr,SW_SHOW);
}
void help(){
 if(warned||closing)return;
 warned=true;KillTimer(win,4);
 trace("Interface indisponivel. Exibindo diagnostico nativo.");
 if(recovery){openLog();return;}
 wstring msg=L"A interface não respondeu.\n\nSim — abrir uma janela de recuperação com barra de endereço simples.\nNão — abrir o arquivo de diagnóstico.\nCancelar — continuar aguardando.\n\nLog: "+logPath.wstring();
 int answer=MessageBox(win,msg.c_str(),brand,MB_ICONWARNING|MB_YESNOCANCEL);
 if(answer==IDYES)ShellExecute(win,L"open",exe.c_str(),L"--recovery",nullptr,SW_SHOWNORMAL);
 if(answer==IDNO)openLog();
}
void failed(string stage){
 trace("Falha: "+stage);if(win&&!closing)PostMessage(win,WM_APP+21,0,0);
}
void error(wstring msg){trace("Aviso nativo: "+utf(msg));MessageBoxW(win,msg.c_str(),brand,MB_ICONWARNING);}
// The window message is a wakeup only. Callback ownership stays in the process.
mutex actionLock;
deque<function<void()>> actions;
void defer(function<void()> f){
 lock_guard<mutex> guard(actionLock);
 actions.push_back(move(f));if(!PostMessage(win,WM_APP,0,0))actions.pop_back();
}
void runDeferred(){
 function<void()> f;
 {lock_guard<mutex> guard(actionLock);if(actions.empty())return;f=move(actions.front());actions.pop_front();}
 if(!closing)f();
}
template<class T,class M=decltype(&T::Invoke)> struct Handler;
template<class T,class...A>struct Handler<T,HRESULT(STDMETHODCALLTYPE T::*)(A...)>:T{
 LONG n=1;IID iid;function<void(A...)> fn;
 Handler(IID i,function<void(A...)> f):iid(i),fn(move(f)){}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i,void**p)override{*p=nullptr;if(i!=IID_IUnknown&&i!=iid)return E_NOINTERFACE;*p=this;AddRef();return S_OK;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&n);}
 ULONG STDMETHODCALLTYPE Release()override{auto v=InterlockedDecrement(&n);if(!v)delete this;return v;}
 HRESULT STDMETHODCALLTYPE Invoke(A...a)override{if(!closing)try{fn(a...);}catch(...){trace("Excecao no callback WebView2");return E_FAIL;}return S_OK;}
};
template<class T,class F>Ptr<T> callback(IID i,F f){Ptr<T> p;p.Attach(new Handler<T>(i,f));return p;}
#define CB(T,...) callback<ICoreWebView2##T>(IID_ICoreWebView2##T,__VA_ARGS__).Get()
struct Options:Opt,Opt6{
 LONG n=1;BOOL ext=true,sso=false;
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i,void**p)override{*p=nullptr;if(i==IID_IUnknown||i==IID_ICoreWebView2EnvironmentOptions)*p=(Opt*)this;else if(i==IID_ICoreWebView2EnvironmentOptions6)*p=(Opt6*)this;else return E_NOINTERFACE;AddRef();return S_OK;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&n);}
 ULONG STDMETHODCALLTYPE Release()override{auto v=InterlockedDecrement(&n);if(!v)delete this;return v;}
 #define PROP(N,D) wstring N=D; HRESULT STDMETHODCALLTYPE get_##N(LPWSTR* v)override{return SHStrDupW(N.c_str(),v);} HRESULT STDMETHODCALLTYPE put_##N(LPCWSTR v)override{N=v?v:L"";return S_OK;}
 PROP(AdditionalBrowserArguments,L"--force-webrtc-ip-handling-policy=default_public_interface_only")
 PROP(Language,L"pt-BR")
 PROP(TargetCompatibleBrowserVersion,L"120.0.0.0")
 HRESULT STDMETHODCALLTYPE get_AllowSingleSignOnUsingOSPrimaryAccount(BOOL*v)override{*v=sso;return S_OK;}
 HRESULT STDMETHODCALLTYPE put_AllowSingleSignOnUsingOSPrimaryAccount(BOOL v)override{sso=v;return S_OK;}
 HRESULT STDMETHODCALLTYPE get_AreBrowserExtensionsEnabled(BOOL*v)override{*v=ext;return S_OK;}
 HRESULT STDMETHODCALLTYPE put_AreBrowserExtensionsEnabled(BOOL v)override{ext=v;return S_OK;}
};
struct Tab{
 int id;HWND host=nullptr;Ptr<Ctrl> c;Ptr<View> v;bool retired=false,visible=false,loading=false,sleep=false,low=false,suspending=false,dead=false;ULONGLONG hidden=0,requested=0;Ptr<ICoreWebView2Environment10> context;int space=0;string pending,site,lastVisit;int blocked=0;map<string,int> blockedHosts;bool cookieRestriction=false;
 void close(){dead=true;if(c)c->Close();if(host&&host!=win)DestroyWindow(host);host=nullptr;v.Reset();c.Reset();}
};
using Ref=shared_ptr<Tab>;
map<int,Ref> tabs;
Ref shell;
map<string,Ptr<Ext>> exts;
struct ExtensionDownload{
 fs::path root,file;
 ~ExtensionDownload(){if(!root.empty()){error_code ec;fs::remove_all(root,ec);}}
};
void addExtFile(const fs::path& file,bool archive);
struct Transfer{shared_ptr<ExtensionDownload> package;Ptr<Job> op;LONGLONG prev=0;ULONGLONG time=0;string date,last,path,url;Ref owner;bool queued=false,temporary=false,store=false,ephemeral=false;string listing;ULONGLONG speed=0;};
vector<Transfer> jobs;
string dump(const J& j){return j.dump(-1,' ',false,J::error_handler_t::replace);}
void send(const J& j){if(shell&&shell->v&&!closing){auto hr=shell->v->PostWebMessageAsJson(wide(dump(j)).c_str());if(FAILED(hr)||j.value("event","")=="init")checked("Mensagem para interface",hr);}}
void toast(string text){send({{"event","toast"},{"text",text}});}
string resource(int n){auto r=FindResource(nullptr,MAKEINTRESOURCE(n),RT_RCDATA);if(!r)return {};auto p=(char*)LockResource(LoadResource(nullptr,r));return p?string(p,SizeofResource(nullptr,r)):string();}
#include "platform.hpp"
#include "aether.hpp"
#include "windows.hpp"
void save(){
 if(recovery||!painted||priv||!saved.is_object())return;
 if(prefs.value("clearExit",false)){
  for(auto k:{"history","session","workspace","icons"})saved[k]=J::array();
 }
 if(!saved.contains("stars"))return;
 commitProfile();
}
string stamp(){SYSTEMTIME t;GetLocalTime(&t);char b[40];snprintf(b,sizeof b,"%04d-%02d-%02d %02d:%02d:%02d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);return b;}
extern HWND inputBox;
void status(Ref t,bool visit=false){
 if(!t->v||t->dead||t->retired||t->id==0)return;
 BOOL back=0,next=0,mute=0;t->v->get_CanGoBack(&back);t->v->get_CanGoForward(&next);
 if(auto a=AS(t->v,ICoreWebView2_8))a->get_IsMuted(&mute);
 auto u=READ(t->v,Source);if(recovery&&GetFocus()!=inputBox&&http(u))SetWindowText(inputBox,wide(u).c_str());
 send({{"event","tab"},{"id",t->id},{"url",http(u)?u:""},{"title",READ(t->v,DocumentTitle)},{"loading",t->loading},{"visit",visit},{"back",bool(back)},{"next",bool(next)},{"mute",bool(mute)},{"sleep",t->sleep}});
}
void layout(Ref t,RECT r,bool show){
 if(!t||!t->host||!t->c)return;
 if(!show&&!t->visible&&t->hidden)return;
 if(show){
  int w=max(1L,r.right-r.left),h=max(1L,r.bottom-r.top);
  if(t!=shell)SetWindowPos(t->host,HWND_TOP,r.left,r.top,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
  t->c->put_Bounds({0,0,w,h});
  if(t->low){if(auto api=AS(t->v,ICoreWebView2_19))api->put_MemoryUsageTargetLevel(COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);t->low=false;}
  if(t->sleep){if(auto a=AS(t->v,ICoreWebView2_3))a->Resume();t->sleep=false;status(t);}
  t->hidden=0;
 }else{
  if(!t->hidden)t->hidden=GetTickCount64();
  if(t!=shell)ShowWindow(t->host,SW_HIDE);
 }
 t->visible=show;t->c->put_IsVisible(show);
}
int leftPx=0,splitId=0;
int active=0,topPx=0,sidePx=0;
#include "media.hpp"
#include "security.hpp"
void resize(){
 if(presenting&&(presenting->dead||presenting->retired||locked||presenting->id!=active||!tabs.count(active))){leaveMedia(true);return;}
 RECT r{};GetClientRect(win,&r);layout(shell,r,!IsIconic(win));
 int s=full?0:min((long)sidePx,r.right/2);
 for(auto&[id,t]:tabs){
  if(t==presenting)continue;
  bool side=id==-1;
  LONG left=full?0:leftPx,right=r.right-s,mid=(right+left)/2;
  bool split=!side&&!full&&!s&&active>0&&splitId!=active&&tabs.count(splitId)&&splitId>0;
  RECT b={side?right:split&&id==splitId?mid+2:left,full?0L:(LONG)topPx,side?r.right:split&&id==active?mid-2:right,r.bottom};
  layout(t,b,!locked&&!IsIconic(win)&&(side?s>0:(id>0&&(id==active||(split&&id==splitId)))));
 }
}
HWND inputBox,goBtn,backBtn,logBtn;
void simpleLayout(){
 if(!inputBox)return;
 RECT r{};GetClientRect(win,&r);int width=max(450L,r.right);
 MoveWindow(backBtn,6,6,72,32,TRUE);MoveWindow(inputBox,84,6,width-254,32,TRUE);
 MoveWindow(goBtn,width-164,6,56,32,TRUE);MoveWindow(logBtn,width-102,6,96,32,TRUE);
 active=1;topPx=44;resize();
}
void simpleGo(){
 if(!tabs.count(1)||!tabs[1]->v)return;
 wchar_t text[4096]{};GetWindowText(inputBox,text,4096);wstring query=text;if(query.empty())return;
 if(!http(utf(query))){
  if(query.find(L' ')==wstring::npos&&query.find(L'.')!=wstring::npos)query=L"https://"+query;
  else{
   string encoded;
   for(unsigned char c:utf(query)){char hex[4];snprintf(hex,sizeof hex,"%%%02X",c);encoded+=hex;}
   query=L"https://www.google.com/search?q="+wide(encoded);
  }
 }
 tabs[1]->v->Navigate(query.c_str());
}
void simpleUI(){
 auto control=[](LPCWSTR cls,LPCWSTR label,int id,DWORD style){
  HWND child=CreateWindowEx(0,cls,label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,1,1,win,(HMENU)(INT_PTR)id,GetModuleHandle(nullptr),nullptr);
  SendMessage(child,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);return child;
 };
 inputBox=control(L"EDIT",L"",700,WS_BORDER|ES_AUTOHSCROLL);
 backBtn=control(L"BUTTON",L"Voltar",701,0);
 goBtn=control(L"BUTTON",L"Ir",702,0);logBtn=control(L"BUTTON",L"Abrir log",703,0);
 SendMessage(inputBox,0x1501,TRUE,(LPARAM)L"Pesquisar no Google ou digitar endereço");
 simpleLayout();SetFocus(inputBox);
}
void fullscreen(){
 static WINDOWPLACEMENT old{sizeof(old)};full=!full;
 if(full){GetWindowPlacement(win,&old);MONITORINFO mi{sizeof(mi)};GetMonitorInfo(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);auto r=mi.rcMonitor;SetWindowLongPtr(win,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN);SetWindowPos(win,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);}
 else{SetWindowLongPtr(win,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE|WS_CLIPCHILDREN);SetWindowPlacement(win,&old);SetWindowPos(win,0,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);}
 resize();
}
void privacy(){
 if(!profile)return;
 profile->put_PreferredTrackingPreventionLevel(prefs.value("strict",false)?COREWEBVIEW2_TRACKING_PREVENTION_LEVEL_STRICT:COREWEBVIEW2_TRACKING_PREVENTION_LEVEL_BALANCED);
 auto folder=prefs.value("folder","");
 error_code ec; if(!folder.empty()&&fs::is_directory(wide(folder),ec))checked("Pasta de downloads",profile->put_DefaultDownloadFolderPath(wide(folder).c_str()));
 profile->put_IsGeneralAutofillEnabled(FALSE);
 profile->put_IsPasswordAutosaveEnabled(!priv&&prefs.value("passwords",false));
}
#include "crx3.hpp"
namespace store{void start(string);bool active();}
#include "transfers.hpp"
#include "details.hpp"
#include "downloads.hpp"
#include "persistent.hpp"
void extensions(){
 if(!profile||priv)return;
 profile->GetBrowserExtensions(CB(ProfileGetBrowserExtensionsCompletedHandler,[](HRESULT hr,ICoreWebView2BrowserExtensionList*l){
  if(!l||FAILED(hr)){toast("Extensões indisponíveis neste runtime.");return;}
  UINT n=0;l->get_Count(&n);exts.clear();J a=J::array();
  for(UINT i=0;i<n;i++){Ptr<Ext> e;l->GetValueAtIndex(i,&e);if(!e)continue;BOOL on=0;e->get_IsEnabled(&on);string id=READ(e,Id);exts[id]=e;J row=identities.contains(id)&&identities[id].is_object()?identities[id]:J::object();row["id"]=id;row["name"]=READ(e,Name);row["on"]=bool(on);a.push_back(move(row));}
  managedDetails(a);send({{"event","extensions"},{"items",a}});
 }));
}
wstring pick(bool folder){
 Ptr<IFileOpenDialog> d;if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&d))))return {};
 DWORD opt;d->GetOptions(&opt);d->SetOptions(opt|FOS_FORCEFILESYSTEM|(folder?FOS_PICKFOLDERS:0));
 COMDLG_FILTERSPEC f={L"Imagem",L"*.png;*.jpg;*.jpeg;*.webp"};if(!folder)d->SetFileTypes(1,&f);
 if(FAILED(d->Show(win)))return {};
 Ptr<IShellItem> item;d->GetResult(&item);LPWSTR path=nullptr;item->GetDisplayName(SIGDN_FILESYSPATH,&path);wstring result=path;CoTaskMemFree(path);return result;
}
#include "packages.hpp"
struct ImportFolder{
 fs::path root;
 bool keep=false;
 ~ImportFolder(){if(!keep&&!root.empty()){error_code ec;fs::remove_all(root,ec);}}
};
// Each owned directory contains extension files and a separate ID marker.
// Never remove folders supplied by the user or directories for other extensions.
void cleanManagedExtension(const string& id,const fs::path& except={}){
 if(id.size()!=32||id.find_first_not_of("abcdefghijklmnop")!=string::npos)return;
 error_code ec;
 auto store=base/L"ManagedExtensions";
 auto flags=GetFileAttributesW(store.c_str());
 if(flags==INVALID_FILE_ATTRIBUTES||(flags&FILE_ATTRIBUTE_REPARSE_POINT))return;
 for(fs::directory_iterator it(store,ec),end;!ec&&it!=end;it.increment(ec)){
  auto root=it->path();
  if(root==except)continue;
  auto attr=GetFileAttributesW(root.c_str());
  if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))continue;
  if(fs::file_size(root/L"extension.id",ec)!=32){ec.clear();continue;}
  ifstream f(root/L"extension.id",ios::binary);
  string marker(32,0);bool match=bool(f.read(marker.data(),32))&&marker==id;f.close();
  if(match){error_code removeError;fs::remove_all(root,removeError);if(removeError)trace("Falha ao limpar pasta de extensao");}
 }
}
wstring pickArchive(){
 Ptr<IFileOpenDialog> d;
 if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&d))))return {};
 COMDLG_FILTERSPEC spec{L"Extensões locais",L"*.crx;*.nex;*.zip"};
 d->SetFileTypes(1,&spec);d->SetTitle(L"Importar extensão do Chrome ou Opera");
 if(FAILED(d->Show(win)))return {};
 Ptr<IShellItem> item;PWSTR p=nullptr;
 if(FAILED(d->GetResult(&item))||FAILED(item->GetDisplayName(SIGDN_FILESYSPATH,&p)))return {};
 wstring path=p;CoTaskMemFree(p);return path;
}
void addExt(bool archive){
 auto file=archive?pickArchive():pick(true);
 if(!file.empty())addExtFile(fs::path(file),archive);
}
void offerExtension(fs::path,shared_ptr<ImportFolder>,string,bool=false);
void addExtFile(const fs::path& file,bool archive){
 if(file.empty()||!profile||priv||closing)return;
 auto temp=make_shared<ImportFolder>();fs::path path=file;
 try{
 if(archive){
  GUID guid{};if(FAILED(CoCreateGuid(&guid)))return;
  wchar_t str[64]{};StringFromGUID2(guid,str,64);
  auto store=base/L"ManagedExtensions";fs::create_directories(store);
  auto root=store/str;
  if(!fs::create_directory(root))throw runtime_error("extension root");
  temp->root=root;
  path=packages::unpack(file,root/L"files");
 }
 offerExtension(path,temp,{});
 }catch(...){toast("Não foi possível extrair a extensão.");}
}
set<string> installing;
bool duplicate(string name,string storeId){
 if(installing.contains(name)||(!storeId.empty()&&(installing.contains(storeId)||exts.contains(storeId))))return true;
 for(auto&[id,e]:exts){
  if(READ(e,Name)==name)return true;
  if(identities.contains(id)&&identities[id].is_object()&&
   ((!storeId.empty()&&identities[id].value("store","")==storeId)||(!name.empty()&&identities[id].value("title","")==name)))return true;
 }
 return false;
}
void offerExtension(fs::path path,shared_ptr<ImportFolder> temp,string storeId,bool builtin){
 if(!profile||priv||closing)return;
 try{
 if(path.wstring().starts_with(L"\\\\")||(GetFileAttributesW(path.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)||
   (GetFileAttributesW((path/L"manifest.json").c_str())&FILE_ATTRIBUTE_REPARSE_POINT))throw runtime_error("extension location");
 if(fs::file_size(path/L"manifest.json")>1048576)throw runtime_error("manifest");
 ifstream f(path/L"manifest.json");J j=J::parse(f,nullptr,false,true);
 if(!j.is_object()||j.value("manifest_version",0)!=3){toast("Esta edição aceita extensões Manifest V3.");return;}
 if(!builtin&&security::riskyExtension(j)){
  toast(english?"Installation blocked. The extension requests privileged access.":"Instalação bloqueada. A extensão exige acesso privilegiado.");return;
 }
 string title=j.value("name","Extensão");
 if(title.starts_with("__MSG_")&&title.ends_with("__")&&title.size()>8){
  for(auto lang:{"pt_BR","pt","en_US","en"}){
   ifstream loc(path/"_locales"/lang/"messages.json");if(!loc)continue;
   auto dict=J::parse(loc,nullptr,false,true);auto k=title.substr(6,title.size()-8);
   if(dict.contains(k)&&dict[k].is_object()){title=dict[k].value("message",title);break;}
  }
 }
 if(duplicate(title,storeId)){toast("Esta extensão já está instalada ou em instalação. Consulte Extensões.");return;}
 string msg=builtin?(english?"Aether Browser gallery":"Galeria do Aether Browser"):storeId.empty()?
 (english?"WARNING • Unverified local extension. It can read, change, or transmit private page data. Only proceed if you trust its source.":"ATENÇÃO • Extensão local sem verificação. Ela pode ler, modificar ou transmitir dados privados das páginas. Continue somente se confiar na origem."):
 (english?"Chrome Web Store • Verified ID: ":"Chrome Web Store • ID verificado: ")+storeId;
 if(!builtin&&storeId.empty()&&MessageBoxW(win,wide(msg).c_str(),brand,MB_ICONWARNING|MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
 msg+="\n\n"+title.substr(0,120);
 for(auto k:{"permissions","optional_permissions","host_permissions","optional_host_permissions","content_scripts","externally_connectable","web_accessible_resources","oauth2"})
  if(j.contains(k))msg+="\n\n"+string(k)+"\n"+j[k].dump(1,' ',true);
 auto details=wide(msg);
 for(size_t offset=0;offset<details.size();offset+=750){
  auto page=details.substr(offset,750)+(english?L"\n\nReview permissions • ":L"\n\nRevisar permissões • ")+to_wstring(offset/750+1)+L"/"+to_wstring((details.size()+749)/750);
  if(MessageBox(win,page.c_str(),brand,MB_OKCANCEL|MB_DEFBUTTON2|MB_ICONINFORMATION)!=IDOK)return;
 }
 if(MessageBox(win,english?L"This extension may read and modify pages. Install and enable?":L"A extensão poderá ler e alterar páginas. Instalar e ativar agora?",brand,MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)return;
 // WebView2 loads unpacked files in place; keep the files for the lifetime of
 // the installed extension. A failure/cancel before installation removes them.
 if(duplicate(title,storeId)){toast("Extensão já instalada.");return;}
 auto version=j.value("version","");
 installing.insert(title);if(!storeId.empty())installing.insert(storeId);
 temp->keep=true;
 auto hr=profile->AddBrowserExtension(path.c_str(),CB(ProfileAddBrowserExtensionCompletedHandler,[temp,title,storeId,version,builtin,path](HRESULT hr,Ext*e){
  installing.erase(title);installing.erase(storeId);
  if(FAILED(hr)||!e){temp->keep=false;checked("Instalar extensao",hr);toast("O WebView2 não aceitou a extensão.");extensions();return;}
  string id=READ(e,Id);exts[id]=e;
  identities[id]={{"title",title},{"store",storeId},{"version",version},{"builtin",builtin}};if(temp->root.empty())describe(identities[id],path);saveRecords(base/L"extensions.json",identities);
  if(!temp->root.empty()){
   ofstream marker(temp->root/L"extension.id",ios::binary);marker<<id;marker.close();
   if(marker)cleanManagedExtension(id,temp->root);
   else trace("Falha ao registrar pasta da extensao; arquivos mantidos");
  }
  // WebView2 enables newly installed extensions by default; verify actual state.
  BOOL on=FALSE;
  if(SUCCEEDED(e->get_IsEnabled(&on))&&on){toast("Extensão instalada e ativada. Recarregue as páginas abertas.");extensions();return;}
  Ptr<Ext> installed=e;
  auto enableHr=installed->Enable(TRUE,CB(BrowserExtensionEnableCompletedHandler,[installed](HRESULT enabled){
   if(FAILED(enabled))toast("Extensão importada, mas não foi possível ativá-la.");
   else toast("Extensão instalada e ativada. Recarregue as páginas abertas.");
   extensions();
  }));
  if(FAILED(enableHr)){toast("Extensão importada, mas a ativação não pôde ser iniciada.");extensions();}
 }));
 if(FAILED(hr)){installing.erase(title);installing.erase(storeId);temp->keep=false;checked("Iniciar instalacao de extensao",hr);toast("Não foi possível iniciar a instalação.");}
 }catch(...){toast("Pacote inválido ou não compatível. Confira o arquivo e o manifest.json.");}
}
void command(J);
void keyboard(Ref t){
 EventRegistrationToken token{};
 t->c->add_AcceleratorKeyPressed(CB(AcceleratorKeyPressedEventHandler,[id=t->id](Ctrl*,ICoreWebView2AcceleratorKeyPressedEventArgs*a){
  COREWEBVIEW2_KEY_EVENT_KIND kind;a->get_KeyEventKind(&kind);if(kind!=COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN&&kind!=COREWEBVIEW2_KEY_EVENT_KIND_SYSTEM_KEY_DOWN)return;
  UINT key;a->get_VirtualKey(&key);bool alt=GetKeyState(VK_MENU)<0,shift=GetKeyState(VK_SHIFT)<0,ctrl=!alt&&GetKeyState(VK_CONTROL)<0;
  if(locked)return;
  if(key==VK_F8){a->put_Handled(TRUE);defer(openLog);return;}
  if(recovery)return;
  if(presentation&&(key==VK_ESCAPE||key==VK_F11)){a->put_Handled(TRUE);defer([]{leaveMedia(true);});return;}
  if(key==VK_F11||(key==VK_ESCAPE&&full)||(ctrl&&(key==VK_TAB||key==VK_PRIOR||key==VK_NEXT||wcschr(L"LTWHDJB123456789",key)))||(ctrl&&shift&&(key=='N'||key=='A'))||(alt&&(key==VK_LEFT||key==VK_RIGHT))||key==VK_F5){
   a->put_Handled(TRUE);defer([=]{if(key==VK_F11||key==VK_ESCAPE)fullscreen();else send({{"event","key"},{"key",key},{"shift",shift}});});
  }
 }),&token);
}
#include <wincrypt.h>
void fetchIcon(Ref tab){
 if(tab->id<=0||!tab->v)return;
 auto api=AS(tab->v,ICoreWebView2_15);if(!api)return;
 string page=READ(tab->v,Source);weak_ptr<Tab> ref=tab;
 api->GetFavicon(COREWEBVIEW2_FAVICON_IMAGE_FORMAT_PNG,CB(GetFaviconCompletedHandler,[ref,page](HRESULT hr,IStream* stream){
  auto tab=ref.lock();if(!tab||tab->dead||!stream||FAILED(hr)||READ(tab->v,Source)!=page)return;
  vector<BYTE> png(65536);ULONG size=0;LARGE_INTEGER start{};stream->Seek(start,STREAM_SEEK_SET,nullptr);
  if(FAILED(stream->Read(png.data(),png.size(),&size))||size<8||size>=png.size())return;
  DWORD len=0,flags=CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF;
  if(!CryptBinaryToStringA(png.data(),size,flags,nullptr,&len))return;
  string icon(len,0);if(!CryptBinaryToStringA(png.data(),size,flags,icon.data(),&len))return;icon.resize(len);
  send({{"event","icon"},{"id",tab->id},{"page",page},{"png",icon}});
 }));
}

struct PopupRequest{
 Ptr<ICoreWebView2NewWindowRequestedEventArgs> args;
 Ptr<ICoreWebView2Deferral> wait;
 string url;
 ~PopupRequest(){if(wait)wait->Complete();}
};
using Context=Ptr<ICoreWebView2Environment10>;
decltype(&CreateCoreWebView2EnvironmentWithOptions) startContext=nullptr;
void create(int id,string url="",shared_ptr<PopupRequest> popup={},int space=0,Context parent={});
bool initWeb(Ref t){
 auto v=t->v;EventRegistrationToken token{};weak_ptr<Tab> weak=t;
 Ptr<ICoreWebView2Settings> st;
 if(FAILED(v->get_Settings(&st))||!st||FAILED(st->put_IsWebMessageEnabled(FALSE))||
    FAILED(st->put_AreHostObjectsAllowed(FALSE))||!security::protect(v.Get(),weak))return false;
 if(auto s=AS(st,ICoreWebView2Settings3))s->put_AreBrowserAcceleratorKeysEnabled(TRUE);
 if(t->space==0&&t->id>=0&&!profile){if(auto a=AS(v,ICoreWebView2_13)){Ptr<ICoreWebView2Profile> p;a->get_Profile(&p);profile=AS(p,ICoreWebView2Profile7);privacy();extensions();}}
 if(t->space!=0||t->id==-1){
  if(auto api=AS(v,ICoreWebView2_13)){Ptr<ICoreWebView2Profile> p;api->get_Profile(&p);
   if(auto settings=AS(p,ICoreWebView2Profile7)){
    settings->put_IsPasswordAutosaveEnabled(FALSE);settings->put_IsGeneralAutofillEnabled(FALSE);
    settings->put_PreferredTrackingPreventionLevel(prefs.value("strict",false)?COREWEBVIEW2_TRACKING_PREVENTION_LEVEL_STRICT:COREWEBVIEW2_TRACKING_PREVENTION_LEVEL_BALANCED);
   }}
 }
 if(auto api=AS(v,ICoreWebView2_15))api->add_FaviconChanged(CB(FaviconChangedEventHandler,[weak](View*,IUnknown*){if(auto tab=weak.lock())fetchIcon(tab);}),&token);
 if(auto security=AS(st,ICoreWebView2Settings8))security->put_IsReputationCheckingRequired(TRUE);
 shield(v,weak);if(prefs.value("limit",0)||prefs.value("upload",0))throttle(t);
 v->add_HistoryChanged(CB(HistoryChangedEventHandler,[weak](View*v,IUnknown*){
  auto t=weak.lock();if(!t||t->loading)return;auto u=READ(v,Source);
  bool changed=http(u)&&u!=t->lastVisit;if(changed){t->lastVisit=u;protection::reset(t);}status(t,changed);
 }),&token);
 auto navGuard=v->add_NavigationStarting(CB(NavigationStartingEventHandler,[weak](View*,ICoreWebView2NavigationStartingEventArgs*a){
  auto t=weak.lock();if(!t){a->put_Cancel(TRUE);return;}string u=READ(a,Uri);
  if(security::blockedTransport(u,t->space==4)){
   a->put_Cancel(TRUE);toast(english?"HTTP blocked. Use HTTPS.":"HTTP bloqueado. Use HTTPS.");return;
  }
  if(!http(u)&&u!="about:blank"&&!u.starts_with("blob:https://")&&!u.starts_with("blob:http://")){a->put_Cancel(TRUE);return;}
  if(t->id==-1&&u.find("https://chatgpt.com/")!=0&&u.find("https://auth.openai.com/")!=0&&u.find("https://auth0.openai.com/")!=0){a->put_Cancel(TRUE);if(http(u))send({{"event","popup"},{"url",u}});return;}
  auto site=domain(u);
  if(locked){a->put_Cancel(TRUE);return;}
  if(t->site!=site){purgeSite(t,site);t->site=site;}protection::reset(t);protection::cookies(t);
  if(!t->requested)t->requested=GetTickCount64();t->loading=true;status(t);
 }),&token);
 if(FAILED(navGuard))return false;
 v->add_NavigationCompleted(CB(NavigationCompletedEventHandler,[weak](View*,ICoreWebView2NavigationCompletedEventArgs*a){
  if(auto t=weak.lock()){BOOL ok=0;a->get_IsSuccess(&ok);t->loading=false;if(ok)t->lastVisit=READ(t->v,Source);status(t,ok);if(t->requested&&t->space!=4&&!priv&&!recovery)trace("Navegacao id="+to_string(t->id)+" ms="+to_string(GetTickCount64()-t->requested)+" sucesso="+to_string(ok));t->requested=0;}
 }),&token);
 v->add_SourceChanged(CB(SourceChangedEventHandler,[weak](View*,ICoreWebView2SourceChangedEventArgs*){if(auto t=weak.lock())status(t);}),&token);
 v->add_DocumentTitleChanged(CB(DocumentTitleChangedEventHandler,[weak](View*,IUnknown*){if(auto t=weak.lock())status(t);}),&token);
 v->add_NewWindowRequested(CB(NewWindowRequestedEventHandler,[weak](View*,ICoreWebView2NewWindowRequestedEventArgs*a){
  a->put_Handled(TRUE);
  BOOL user=FALSE;a->get_IsUserInitiated(&user);auto t=weak.lock();auto u=READ(a,Uri);
  if(locked||!user||!t||t->dead||t->retired)return;
  if(t->id<=0||recovery){if(http(u))send({{"event","popup"},{"url",u}});return;}
  if(!http(u)&&u!="about:blank"&&!u.empty()&&!u.starts_with("blob:https://")&&!u.starts_with("blob:http://"))return;
  auto request=make_shared<PopupRequest>();request->args=a;request->url=u;
  if(FAILED(a->GetDeferral(&request->wait))||!request->wait){toast("Não foi possível abrir a nova aba.");return;}
  // Hand WebView2 a fresh controller. Replaying just the URL loses POST data,
  // the original navigation context and blob references.
  defer([weak,request]{
   auto tab=weak.lock();if(closing||!tab||tab->dead||tab->retired)return;
   static int nextPopup=1000000000;
   create(++nextPopup,"",request,tab->space,tab->context);
  });
 }),&token);
 v->add_WindowCloseRequested(CB(WindowCloseRequestedEventHandler,[weak](View*,IUnknown*){if(auto t=weak.lock();t&&!t->retired)send({{"event","close"},{"id",t->id}});}),&token);
 v->add_ContainsFullScreenElementChanged(CB(ContainsFullScreenElementChangedEventHandler,[weak](View*v,IUnknown*){defer([weak]{syncMedia(weak);});}),&token);
 if(auto a=AS(v,ICoreWebView2_4))a->add_DownloadStarting(CB(DownloadStartingEventHandler,[weak](View*,ICoreWebView2DownloadStartingEventArgs*args){
  if(auto t=weak.lock();t&&!t->dead&&!t->retired)startDownload(t,args);else args->put_Cancel(TRUE);
 }),&token);
 if(auto a=AS(v,ICoreWebView2_8))a->put_IsMuted(FALSE);
 t->c->put_ZoomFactor(prefs.value("zoom",100)/100.);
 preconnect(t);
 if(!t->pending.empty())v->Navigate(wide(t->pending).c_str());
 return true;
}

void wallpaper(){
 string uri;fs::path file=base/L"wall";
 if(fs::exists(file)&&fs::file_size(file)<=8388608){
  ifstream f(file,ios::binary);string b((istreambuf_iterator<char>(f)),{});DWORD n=0;
  auto ptr=(BYTE*)b.data();DWORD flags=CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF;
  if(CryptBinaryToStringA(ptr,b.size(),flags,nullptr,&n)){string s(n,0);CryptBinaryToStringA(ptr,b.size(),flags,s.data(),&n);s.resize(n);uri="data:image/"+saved.value("format","png")+";base64,"+s;}
 }
 send({{"event","wall"},{"uri",uri}});
}
constexpr auto internalUrl="https://aether.invalid/index.html";
namespace updates{string digest(const string&);string hex(const string&);}
void initShell(){
 auto v=shell->v;Ptr<ICoreWebView2Settings> s;
 if(!checked("Configuracao da interface",v->get_Settings(&s))||!s){failed("Settings");return;}
 s->put_AreDevToolsEnabled(FALSE);s->put_AreDefaultContextMenusEnabled(FALSE);s->put_IsZoomControlEnabled(FALSE);s->put_IsStatusBarEnabled(FALSE);
 s->put_AreHostObjectsAllowed(FALSE);s->put_IsScriptEnabled(TRUE);s->put_IsWebMessageEnabled(TRUE);
 if(auto a=AS(s,ICoreWebView2Settings3))a->put_AreBrowserAcceleratorKeysEnabled(FALSE);
 EventRegistrationToken token{};
 v->add_NewWindowRequested(CB(NewWindowRequestedEventHandler,[](View*,ICoreWebView2NewWindowRequestedEventArgs*a){a->put_Handled(TRUE);}),&token);
 auto html=make_shared<string>(resource(101));
 trace("Recurso 101 bytes="+to_string(html->size()));
 if(updates::hex(updates::digest(*html+resource(103)+resource(104)+resource(106)+resource(107)))!=resource(105)){failed("Integridade dos recursos");return;}
 if(html->empty()){failed("HTML ausente");return;}
 HRESULT hr=v->add_NavigationStarting(CB(NavigationStartingEventHandler,[](View*,ICoreWebView2NavigationStartingEventArgs*a){
  if(READ(a,Uri)!=internalUrl){a->put_Cancel(TRUE);trace("Navegacao externa bloqueada na interface");}
  else trace("Inicio da navegacao interna");
 }),&token);
 if(!checked("Filtro de navegacao",hr)){failed("Filtro");return;}
 hr=v->add_WebResourceRequested(CB(WebResourceRequestedEventHandler,[html](View*,ICoreWebView2WebResourceRequestedEventArgs*a){
  Ptr<ICoreWebView2WebResourceRequest> req;a->get_Request(&req);
  if(!req||READ(req,Uri)!=internalUrl)return;
  Ptr<IStream> stream;stream.Attach(SHCreateMemStream((const BYTE*)html->data(),(UINT)html->size()));
  if(!stream){failed("Memoria para HTML");return;}
  Ptr<ICoreWebView2WebResourceResponse> res;
  auto hr=env->CreateWebResourceResponse(stream.Get(),200,L"OK",L"Content-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff",&res);
  if(!checked("Criar resposta local",hr)||!checked("Entregar HTML",a->put_Response(res.Get())))failed("Resposta HTML");
 }),&token);
 if(!checked("Evento de recurso",hr)||!checked("Registrar rota interna",v->AddWebResourceRequestedFilter(L"https://aether.invalid/*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL))){failed("Rota local");return;}
 v->add_NavigationCompleted(CB(NavigationCompletedEventHandler,[](View*,ICoreWebView2NavigationCompletedEventArgs*a){
  BOOL ok=FALSE;COREWEBVIEW2_WEB_ERROR_STATUS reason{};a->get_IsSuccess(&ok);a->get_WebErrorStatus(&reason);
  trace("Documento interno sucesso="+to_string(ok)+" erro="+to_string(reason));if(!ok)failed("Navegacao da interface");
 }),&token);
 hr=v->add_WebMessageReceived(CB(WebMessageReceivedEventHandler,[](View* view,ICoreWebView2WebMessageReceivedEventArgs*a){
  if(READ(view,Source)!=internalUrl||READ(a,Source)!=internalUrl){trace("Mensagem de origem inesperada recusada");return;}
  J data=J::parse(READ(a,WebMessageAsJson),nullptr,false);
  if(data.is_object()&&data.contains("cmd")&&data["cmd"].is_string())defer([data=move(data)]{
   if(shell&&shell->v&&READ(shell->v,Source)==internalUrl)command(data);
  });
 }),&token);
 if(!checked("Canal de mensagens",hr)){failed("Mensagens");return;}
 if(!checked("Navegar para interface",v->Navigate(wide(internalUrl).c_str())))failed("Navigate");
}
bool listRequested=false;
void create(int id,string url,shared_ptr<PopupRequest> popup,int space,Context parent){
 if(!space&&id>0&&!popup&&!recovery&&tabs.count(0)){
  auto t=tabs.at(0);tabs.erase(0);KillTimer(win,9);
  t->id=id;t->pending=url;t->requested=GetTickCount64();tabs[id]=t;
  if(t->v){
   trace("Navegacao com controlador preparado");
   resize();t->v->Navigate(wide(url).c_str());
   if(active==id&&!locked)t->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
  }
  return;
 }
 auto t=make_shared<Tab>();t->id=id;t->pending=url;if(id>0)t->requested=GetTickCount64();
 bool ui=id==-2;
 if(ui){shell=t;t->host=win;}
 else{tabs[id]=t;t->host=CreateWindowEx(0,L"STATIC",L"",WS_CHILD|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,0,0,1,1,win,nullptr,GetModuleHandle(nullptr),nullptr);}
 t->space=space;
 auto attach=[t,ui,popup,id](Context current){
 if(t->dead)return;
 if(!current){send({{"event","crash"},{"id",t->id}});return;}
 t->context=current;
 Ptr<ICoreWebView2ControllerOptions> opt;
 auto optResult=current->CreateCoreWebView2ControllerOptions(&opt);if(!checked("Opcoes controlador id="+to_string(id),optResult)||!opt){failed("Opcoes controlador");return;}
  const wchar_t* profiles[]={defaultProfile(),L"Personal",L"Work",L"Secondary",L"Isolated"};
 if(FAILED(opt->put_ProfileName(ui?L"Interface":t->id==-1?L"Assistant":priv?L"Private":profiles[t->space]))){failed("Perfil indisponível");return;}
 if((priv||recovery||t->space==4)&&FAILED(opt->put_IsInPrivateModeEnabled(TRUE))){failed("Modo privado");return;}
 auto hr=current->CreateCoreWebView2ControllerWithOptions(t->host,opt.Get(),CB(CreateCoreWebView2ControllerCompletedHandler,[t,ui,popup](HRESULT hr,Ctrl*c){
  if(t->dead){if(c)c->Close();return;}
  if(!checked("Controlador criado id="+to_string(t->id),hr)||!c){failed("Controlador");return;}
  t->c=c;if(!checked("Obter WebView2",c->get_CoreWebView2(&t->v))||!t->v){failed("CoreWebView2");return;}keyboard(t);
  EventRegistrationToken token{}; t->v->add_ProcessFailed(CB(ProcessFailedEventHandler,[w=weak_ptr<Tab>(t)](View*,ICoreWebView2ProcessFailedEventArgs*a){auto tab=w.lock();if(!tab||tab->dead)return;int id=tab->id;COREWEBVIEW2_PROCESS_FAILED_KIND k{};a->get_ProcessFailedKind(&k);trace("Processo WebView2 falhou id="+to_string(id)+" tipo="+to_string(k));if(id==-2||recovery)failed("Processo da interface");else if(id>0&&(k==COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED||k==COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED))send({{"event","crash"},{"id",id}});}),&token);
  resize();if(ui){RECT r{};GetClientRect(win,&r);trace("Janela "+to_string(r.right)+"x"+to_string(r.bottom));initShell();}else if(!initWeb(t)){
   t->close();tabs.erase(t->id);send({{"event","crash"},{"id",t->id}});
   toast(english?"Update WebView2 to browse safely.":"Atualize o WebView2 para navegar.");return;
  }
  if(popup){
   auto result=popup->args->put_NewWindow(t->v.Get());
   if(FAILED(result)){checked("Abertura de nova aba",result);t->close();tabs.erase(t->id);toast("Não foi possível abrir a nova aba.");return;}
   send({{"event","popup"},{"space",t->space},{"id",t->id},{"url",http(popup->url)?popup->url:""}});
   popup->wait->Complete();popup->wait.Reset();
  }
  if(recovery){painted=true;KillTimer(win,4);trace("Modo de recuperacao pronto");}
  resize();
  if(!ui&&t->id!=0&&active==t->id)c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
  if(t->id==0)SetTimer(win,9,60000,nullptr);
  if(listRequested&&profile){extensions();listRequested=false;}
 }));
 if(!checked("Solicitar controlador",hr))failed("Criar aba");
 };
 if(parent){attach(parent);return;}
 if(space!=4){attach(env);return;}
 // Dedicated user-data folder and browser process group. Never fall back to the primary profile.
 if(!startContext){attach({});return;}
 auto dir=base/L"Isolated"/(to_wstring(GetCurrentProcessId())+L"-"+to_wstring(GetTickCount64())+L"-"+to_wstring(id));
 auto options=new Options;options->ext=false;options->Language=english?L"en-US":L"pt-BR";
 auto hr=startContext(nullptr,dir.c_str(),options,CB(CreateCoreWebView2EnvironmentCompletedHandler,[attach](HRESULT result,Env* e){
  attach(AS(e,ICoreWebView2Environment10));
 }));
 options->Release();if(FAILED(hr))attach({});
}
int checkRuntime(){
 wchar_t path[MAX_PATH]{};GetModuleFileName(nullptr,path,MAX_PATH);
 HMODULE lib=LoadLibraryEx((fs::path(path).parent_path()/L"WebView2Loader.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!lib)return 2;
 auto check=(decltype(&GetAvailableCoreWebView2BrowserVersionString))GetProcAddress(lib,"GetAvailableCoreWebView2BrowserVersionString");
 LPWSTR version=nullptr;bool ok=check&&SUCCEEDED(check(nullptr,&version))&&version&&_wtoi(version)>=120;
 CoTaskMemFree(version);FreeLibrary(lib);return ok?0:1;
}
void importPrevious(){
 if(priv)return;
 auto path=base.parent_path()/L"Ryuu"/L"RyuuBrowser"/L"links.sqlite";
 if(!fs::exists(path)){toast("Perfil anterior não encontrado nesta conta.");return;}
 if(MessageBox(win,L"Copiar favoritos e histórico do navegador anterior? O perfil original será preservado.",brand,MB_YESNO)!=IDYES)return;
 auto lib=LoadLibraryEx(L"winsqlite3.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!lib){toast("SQLite do Windows indisponível.");return;}
 auto open=(int(*)(const char*,void**,int,const char*))GetProcAddress(lib,"sqlite3_open_v2");
 auto exec=(int(*)(void*,const char*,int(*)(void*,int,char**,char**),void*,char**))GetProcAddress(lib,"sqlite3_exec");
 auto close=(int(*)(void*))GetProcAddress(lib,"sqlite3_close");
 void* db=nullptr;J rows=J::array();int result=-1;
 if(open&&exec&&close&&!open(utf(path.wstring()).c_str(),&db,1,nullptr)){
 result=exec(db,"SELECT kind,url,title,strftime('%s',stamp,'utc') FROM links ORDER BY rowid DESC LIMIT 5000",[](void* data,int n,char**col,char**)->int{
 if(n==4&&col[0]&&col[1]&&http(col[1]))static_cast<J*>(data)->push_back({{"kind",col[0]},{"url",col[1]},{"title",col[2]?col[2]:""},{"date",col[3]?atoll(col[3])*1000:0}});return 0;},&rows,nullptr);
 }
 if(db&&close)close(db);FreeLibrary(lib);
 if(!result)send({{"event","import"},{"items",rows}});else toast("Não foi possível ler o perfil anterior.");
}

#include "update.hpp"
#include "migration.hpp"
#include "catalog.hpp"
#include "news.hpp"
#include "store.hpp"
#include "extension_updates.hpp"
#include "filter_updates.hpp"
void command(J m){
 string cmd=m.value("cmd",""),u=m.value("url","");int id=m.value("id",0);
 auto t=tabs.count(id)?tabs.at(id):Ref{};
 if(exiting)return;
 if(locked&&cmd!="applyUpdate"&&cmd!="exit"&&cmd!="log"&&cmd!="checkUpdate"&&cmd!="save"&&cmd!="cancelForUpdate")return;
 if(cmd=="cancelForUpdate"){for(auto&j:jobs){BOOL can=0;State s{};j.op->get_CanResume(&can);j.op->get_State(&s);if(can||s==COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS)j.op->Cancel();}return;}
 if(cmd=="forget"){forgetHistory=true;return;}
 if(cmd=="lists"){protection::stats();return;}
 if(cmd=="refreshLists"){protection::refresh(true);return;}
 if(cmd=="news"){getNews();return;}
 if(cmd=="builtin"&&!priv){catalogInstall(m.value("index",-1));return;}
 if(cmd=="background"){background::control(m);return;}
 if(cmd=="counters"){send({{"event","tasks"},{"ads",ads},{"trackers",trackers}});return;}
 if(cmd=="tasks"){tasks();return;}
 if(cmd=="optimize"){eco(true);tasks();return;}
 if(cmd=="defaults"||cmd=="dns"){ShellExecute(win,L"open",cmd=="dns"?L"ms-settings:network-status":L"ms-settings:defaultapps",nullptr,nullptr,SW_SHOW);return;}
 if(cmd=="installStore"&&!priv&&t&&t->space==0&&id>0&&active==id&&t->v&&!t->dead&&!t->retired){store::start(READ(t->v,Source));return;}
 if(cmd=="channel"){updates::configure();return;}
 if(cmd=="checkUpdate"){updates::check();return;}
 if(cmd=="applyUpdate"){updates::check(true);return;}
 if(cmd=="exit"){PostMessage(win,WM_CLOSE,0,0);return;}
 if(cmd=="warm"){
  if(!priv&&!recovery&&(prefs.value("warm",true)||prefs.value("connect",false))&&!tabs.count(0))create(0);
  return;
 }
 if(cmd=="folder"){
  auto path=pick(true);if(path.empty())return;
  prefs["folder"]=utf(path);privacy();send({{"event","folder"},{"path",utf(path)}});return;
 }
 if(cmd=="import"){importPrevious();return;}
 if(cmd=="log"){openLog();return;}
 if(cmd=="jsError"){trace("Erro JS linha="+to_string(m.value("line",0))+" coluna="+to_string(m.value("col",0))+" tipo="+to_string(m.value("kind",0)));return;}
 if(cmd=="painted"){if(!painted){painted=true;KillTimer(win,4);updates::ready();if(startAction)shellAction(startAction);trace("OK: interface renderizada "+to_string(m.value("width",0))+"x"+to_string(m.value("height",0)));}return;}
 if(cmd=="ready"){
  trace("JS pronto. Enviando configuracao");
  J out=saved;if(priv){out=J::object();out["prefs"]=prefs;}
  send({{"event","init"},{"data",out},{"priv",priv},{"english",english},{"osEnglish",PRIMARYLANGID(GetUserDefaultUILanguage())!=LANG_PORTUGUESE},{"arch",architecture},{"recovered",recovered},{"unclean",unclean},{"incoming",incoming}});wallpaper();
 }else if(cmd=="save"&&!priv&&m["data"].is_object()){
  auto fmt=saved.value("format","png");
  if(m.value("scrub",false))forgetHistory=true;
  saved=m["data"];saved["format"]=fmt;SetTimer(win,2,700,nullptr);
 }else if(cmd=="settings"){
  int oldZoom=prefs.value("zoom",100),up=prefs.value("upload",0);auto rate=prefs.value("limit",0);
  auto& next=m.at("prefs");
  bool changedRules=prefs.value("filters","")!=next.value("filters","")||prefs.value("allow","")!=next.value("allow","");
  bool changedPrivacy=prefs.value("strict",false)!=next.value("strict",false)||prefs.value("passwords",false)!=next.value("passwords",false)||prefs.value("folder","")!=next.value("folder","");
  prefs=next;bool previousLang=english;setLocale();if(previousLang!=english)jumpList();if(up!=prefs.value("upload",0)||rate!=prefs.value("limit",0))for(auto&[i,a]:tabs)throttle(a);if(changedRules)rules();if(changedPrivacy)privacy();for(auto&[id,tab]:tabs)protection::cookies(tab);
  reportBlocked();
  if(oldZoom!=prefs.value("zoom",100))
  for(auto&[k,a]:tabs)if(a->c&&k>=0)a->c->put_ZoomFactor(prefs.value("zoom",100)/100.);
 }else if(cmd=="layout"){
  splitId=m.value("split",0);leftPx=clamp(m.value("left",0),0,500);active=m.at("active");topPx=m.at("top");sidePx=m.at("side");resize();
 }else if(cmd=="focus")shell->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
 else if(cmd=="go"&&id>0&&http(u)){
  int space=priv?0:clamp(m.value("space",0),0,4);
  if(t&&space!=t->space){
   if(pendingDownload(t)){toast(english?"Finish the active download first.":"Conclua o download antes de mudar a identidade.");return;}
   purgeSite(t);t->close();tabs.erase(id);t.reset();
  }
  if(!t)create(id,u,{},space);
  else if(t->v){t->requested=GetTickCount64();t->v->Navigate(wide(u).c_str());t->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);}
  else t->pending=u;
 }else if(cmd=="chat"){
  if(m.value("on",false)){if(!tabs.count(-1))create(-1,"https://chatgpt.com/");}
  else if(tabs.count(-1)){tabs[-1]->close();tabs.erase(-1);}
 }else if(cmd=="close"&&t&&id>0){
  purgeSite(t);
  if(pendingDownload(t)){
   t->retired=true;layout(t,{},false);
   if(auto a=AS(t->v,ICoreWebView2_8))a->put_IsMuted(TRUE);
  }else t->close();
  tabs.erase(id);
 }
 else if(cmd=="fullscreen")fullscreen();
 else if(cmd=="private"){
  wchar_t path[MAX_PATH];GetModuleFileName(nullptr,path,MAX_PATH);ShellExecute(win,L"open",path,L"--private",nullptr,SW_SHOWNORMAL);
 }else if(cmd=="wall"&&!priv){
  auto path=pick(false);if(path.empty())return;
  if(fs::file_size(path)>8388608){toast("Escolha uma imagem de até 8 MB.");return;}
  auto ext=fs::path(path).extension().wstring();CharLowerBuffW(ext.data(),ext.size());
  if(ext!=L".png"&&ext!=L".jpg"&&ext!=L".jpeg"&&ext!=L".webp")return;
  fs::copy_file(path,base/L"wall",fs::copy_options::overwrite_existing);
  saved["format"]=ext==L".webp"?"webp":ext==L".png"?"png":"jpeg";save();wallpaper();
 }else if(cmd=="resetwall"&&!priv){fs::remove(base/L"wall");wallpaper();}
 else if(cmd=="eraseJobs"){previous.clear();for(auto&j:jobs)if(j.last!="Baixando"&&j.last!="Na fila"&&j.last!="Pausado")j.temporary=true;downloads();persistTransfers();}
 else if(cmd=="job"&&(id<0||m.value("act","")=="hash"||m.value("act","")=="open"))fileAction(id,m.value("act",""));
 else if(cmd=="jobs")downloads();
 else if(cmd=="job"&&id>=0&&id<(int)jobs.size()){
  auto op=jobs[id].op;auto act=m.value("act","");
  HRESULT hr=S_OK;
  if(act=="pause"||act=="resume"||act=="cancel")jobs[id].queued=false;
  if(act=="pause")hr=op->Pause();if(act=="resume")hr=op->Resume();if(act=="cancel")hr=op->Cancel();
  if(FAILED(hr)){checked("Controle de download",hr);toast("A transferência não permite esta ação.");}
  if(act=="extension"&&!priv&&!jobs[id].listing.empty())store::start(jobs[id].listing);
  if(act=="folder"){auto path=fs::path(wide(READ(op,ResultFilePath))).parent_path();ShellExecute(win,L"open",path.c_str(),nullptr,nullptr,SW_SHOW);}
  downloads();
 }else if(cmd=="profile"){if(!profile&&!tabs.count(0))create(0);
 }else if(cmd=="extensions"&&!priv){if(!profile){listRequested=true;if(!tabs.count(0))create(0);}else extensions();}
 else if(cmd=="add"&&!priv){if(profile)addExt(m.value("archive",false));else toast("Aguarde a inicialização do perfil e tente novamente.");}
 else if(cmd=="ext"&&!priv){
  auto key=m.value("key","");if(!exts.count(key))return;
  if(m.value("remove",false)){
   auto hr=exts[key]->Remove(CB(BrowserExtensionRemoveCompletedHandler,[key](HRESULT result){
    if(SUCCEEDED(result)){exts.erase(key);identities.erase(key);saveRecords(base/L"extensions.json",identities);cleanManagedExtension(key);toast("Extensão removida.");}
    else toast("Não foi possível remover a extensão.");
    extensions();
   }));
   if(FAILED(hr))toast("Não foi possível iniciar a remoção.");
  }
  else if(FAILED(exts[key]->Enable(m.value("on",false),CB(BrowserExtensionEnableCompletedHandler,[](HRESULT hr){if(FAILED(hr))toast("Falha ao alterar a extensão.");extensions();}))))toast("Falha ao alterar a extensão.");
 }else if(cmd=="clear"){
  if(!profile){if(!tabs.count(0))create(0);toast("Preparando perfil. Clique novamente para limpar.");return;}
  string kind=m.value("kind","all");
  auto kinds=kind=="passwords"?COREWEBVIEW2_BROWSING_DATA_KINDS_PASSWORD_AUTOSAVE:kind=="cache"?COREWEBVIEW2_BROWSING_DATA_KINDS_DISK_CACHE:kind=="sites"?COREWEBVIEW2_BROWSING_DATA_KINDS_ALL_SITE:kind=="permissions"?COREWEBVIEW2_BROWSING_DATA_KINDS_SETTINGS:(COREWEBVIEW2_BROWSING_DATA_KINDS)(COREWEBVIEW2_BROWSING_DATA_KINDS_ALL_SITE|COREWEBVIEW2_BROWSING_DATA_KINDS_DISK_CACHE);
  if(MessageBox(win,kind=="passwords"?L"Excluir todas as senhas salvas?":kind=="cache"?L"Limpar o cache de imagens e arquivos?":kind=="permissions"?L"Redefinir as configurações e permissões dos sites?":L"Excluir os dados dos sites? Algumas contas serão desconectadas.",brand,MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
  profile->ClearBrowsingData(kinds,CB(ClearBrowsingDataCompletedHandler,[](HRESULT hr){toast(SUCCEEDED(hr)?"Limpeza concluída.":"Não foi possível limpar os dados.");}));
 }else if(cmd=="copy"){
  auto str=wide(u);if(OpenClipboard(win)){EmptyClipboard();SIZE_T n=(str.size()+1)*2;HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,n);if(mem){auto p=GlobalLock(mem);if(p){memcpy(p,str.c_str(),n);GlobalUnlock(mem);if(!SetClipboardData(CF_UNICODETEXT,mem))GlobalFree(mem);}}CloseClipboard();}
 }else if(t&&t->v){
  if(cmd=="back")t->v->GoBack();if(cmd=="next")t->v->GoForward();if(cmd=="reload")t->v->Reload();if(cmd=="stop")t->v->Stop();
  if(cmd=="mute"){if(auto a=AS(t->v,ICoreWebView2_8))a->put_IsMuted(m.value("on",false));status(t);}
  if(cmd=="zoom"){double z=1;t->c->get_ZoomFactor(&z);double by=m.value("by",0.);t->c->put_ZoomFactor(by?clamp(z+by,.25,4.):1);}
  if(cmd=="print"){if(auto a=AS(t->v,ICoreWebView2_16))a->ShowPrintUI(COREWEBVIEW2_PRINT_DIALOG_KIND_BROWSER);}
 }
}
void eco(bool force){
 MEMORYSTATUSEX ram{sizeof(ram)};GlobalMemoryStatusEx(&ram);
 SYSTEM_POWER_STATUS power{};QUERY_USER_NOTIFICATION_STATE mode{};
 bool saving=prefs.value("battery",true)&&GetSystemPowerStatus(&power)&&power.ACLineStatus==0;
 bool game=prefs.value("game",true)&&SUCCEEDED(SHQueryUserNotificationState(&mode))&&mode==QUNS_RUNNING_D3D_FULL_SCREEN;
 int target=clamp(prefs.value("ramMB",0),0,65536);
 bool pressure=target>0&&memorySnapshot(false).bytes>=1024ULL*1024*target;
 auto timeout=pressure||game||ram.dwMemoryLoad>=85?15000ULL:saving?60000ULL:60000ULL*prefs.value("minutes",5);
 for(auto&[id,t]:tabs){
  if(id<=0||!t->v||t->visible||t->loading||!t->hidden||pendingDownload(t))continue;
  auto a=AS(t->v,ICoreWebView2_3);if(!a)continue;
  if(!force&&!prefs.value("eco",true)&&!target){
   if(t->low){if(auto api=AS(t->v,ICoreWebView2_19))api->put_MemoryUsageTargetLevel(COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);t->low=false;}if(t->sleep){a->Resume();t->sleep=false;status(t);}continue;}
  if(t->suspending||t->sleep||(!force&&((!pressure&&!prefs.value("eco",true))||GetTickCount64()-t->hidden<timeout)))continue;
  BOOL audio=FALSE;if(auto b=AS(t->v,ICoreWebView2_8))b->get_IsDocumentPlayingAudio(&audio);
  if(audio){t->hidden=GetTickCount64();continue;}
  if(!t->low)if(auto api=AS(t->v,ICoreWebView2_19))t->low=SUCCEEDED(api->put_MemoryUsageTargetLevel(COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_LOW));
  t->suspending=true;
  if(FAILED(a->TrySuspend(CB(TrySuspendCompletedHandler,[t](HRESULT hr,BOOL ok){
   t->suspending=false;
   if(t->dead||FAILED(hr)||!ok)return;
   if(t->visible){if(auto a=AS(t->v,ICoreWebView2_3))a->Resume();}
   else{t->sleep=true;status(t);}
  }))))t->suspending=false;
 }
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){

 if(msg==taskMessage){shellAction(int(w));return 0;}
 switch(msg){
 case WM_COPYDATA:{
  auto d=reinterpret_cast<COPYDATASTRUCT*>(l);
  if(locked||!d||d->dwData!=0xAE10||!d->lpData||d->cbData>16384)return FALSE;
  string url(static_cast<char*>(d->lpData),d->cbData);if(!http(url)||url.find('\0')!=string::npos)return FALSE;
  if(painted)send({{"event","popup"},{"url",url}});else incoming=url;return TRUE;
 }
 case WM_APP+21:help();return 0;
 case WM_COMMAND:if(recovery){if(LOWORD(w)==703)openLog();if(LOWORD(w)==702)simpleGo();if(LOWORD(w)==701&&tabs.count(1)&&tabs[1]->v)tabs[1]->v->GoBack();}break;
 case WM_APP:{try{runDeferred();}catch(...){trace("Falha ao tratar comando interno");toast("Não foi possível completar esta ação.");}return 0;}
 case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize={740,500};return 0;
 case WM_SIZE:if(recovery)simpleLayout();else if(shell)resize();return 0;
 case WM_MOVE:if(shell&&shell->c)shell->c->NotifyParentWindowPositionChanged();for(auto&[id,t]:tabs)if(t->c)t->c->NotifyParentWindowPositionChanged();break;
 case WM_DPICHANGED:{RECT r=*(RECT*)l;SetWindowPos(h,0,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;}
 case WM_TIMER:if(w==21){SetTimer(win,21,21600000,nullptr);protection::refresh(false);}if(w==15){KillTimer(h,15);reportBlocked();}if(w==16&&exiting){KillTimer(h,16);trace("Tempo limite ao limpar cookies.");drained=true;PostMessage(h,WM_CLOSE,0,0);}if(w==12)background::poll();if(w==10){NOTIFYICONDATAW n{sizeof n};n.hWnd=h;n.uID=10;Shell_NotifyIconW(NIM_DELETE,&n);KillTimer(h,10);}if(w==9){KillTimer(win,9);if(tabs.count(0)){tabs.at(0)->close();tabs.erase(0);}}if(w==7){SetTimer(win,7,21600000,nullptr);updates::check(false,true);}if(w==4&&!painted){trace("Tempo limite de 15 segundos sem confirmacao visual");help();}if(w==1){eco();store::refresh();}if(w==2){KillTimer(h,2);save();}if(w==3)downloads();return 0;
 case WM_CLOSE:{
  if(!exiting){
  for(auto&j:jobs){COREWEBVIEW2_DOWNLOAD_STATE s{};j.op->get_State(&s);if(s==COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS){if(MessageBox(h,L"Cancelar os downloads ativos e sair?",brand,MB_YESNO|MB_DEFBUTTON2)!=IDYES)return 0;break;}}
  exiting=true;EnableWindow(win,FALSE);
  for(auto&[id,t]:tabs)purgeSite(t);
  if(pendingPurge){SetTimer(win,16,10000,nullptr);return 0;}
  drained=true;}
  if(!drained)return 0;
  trace("Encerrando janela");closing=true;leaveMedia(false);background::manager.Reset();save();persistTransfers();if(!priv&&!recovery&&painted)DeleteFileW((base/L"session.open").c_str());for(auto&[id,t]:tabs)t->close();tabs.clear();for(auto&j:jobs)if(j.owner&&!j.owner->dead)j.owner->close();if(shell)shell->close();jobs.clear();exts.clear();profile.Reset();env.Reset();DestroyWindow(h);return 0;
 }
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProc(h,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR arg,int){
 if(wstring(arg).starts_with(L"--apply ")||wstring(arg).starts_with(L"--protected ")){OleInitialize(nullptr);auto result=updates::maintain(arg,wstring(arg).starts_with(L"--protected "));OleUninitialize();return result;}
 if(wstring(arg)==L"--check")return checkRuntime();
 recovery=wstring(arg)==L"--recovery";priv=wstring(arg)==L"--private";
 int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(argv&&argc==2&&http(utf(argv[1]))&&wcslen(argv[1])<8192)incoming=utf(argv[1]);if(argv)LocalFree(argv);
 startAction=wstring(arg)==L"--import"?5:wstring(arg)==L"--news"?3:wstring(arg)==L"--timeline"?4:wstring(arg)==L"--newtab"?1:0;
 HANDLE lock=CreateMutex(nullptr,FALSE,recovery?L"Local\\AetherRecoveryWin":priv?L"Local\\AetherPrivateWin":L"Local\\AetherMainWin");
 if(GetLastError()==ERROR_ALREADY_EXISTS){auto h=FindWindow(recovery?L"AetherRecovery":priv?L"AetherPrivate":L"AetherMain",nullptr);if(h){if(startAction)PostMessage(h,taskMessage,startAction,0);if(!incoming.empty()){COPYDATASTRUCT d{0xAE10,(DWORD)incoming.size(),incoming.data()};SendMessageTimeoutW(h,WM_COPYDATA,0,(LPARAM)&d,SMTO_ABORTIFHUNG,3000,nullptr);}if(IsIconic(h))ShowWindow(h,SW_RESTORE);SetForegroundWindow(h);}return 0;}
 HRESULT oleResult=OleInitialize(nullptr);SetCurrentProcessExplicitAppUserModelID(appId);
 PWSTR folder=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&folder)))return 1;
 base=dataRoot(folder);CoTaskMemFree(folder);
 error_code ec;fs::create_directories(base,ec);if(ec){error(L"Não foi possível abrir a pasta do perfil.");return 1;}
 startLog();updates::init();if(!priv&&!recovery&&migrateInstall())return 0;if((priv||recovery)&&updates::knownUpdate()){MessageBoxW(nullptr,L"Abra a janela principal para concluir a atualização.",brand,MB_OK);return 0;}checked("Inicializar COM",oleResult);if(FAILED(oleResult)){openLog();return 1;}
 if(!recovery){restoreProfile();loadTransfers();registerBrowser();auto j=loadRecords(base/L"extensions.json");if(j.is_object())identities=move(j);}
 if(saved.contains("prefs")&&saved["prefs"].is_object())prefs=saved["prefs"];
 setLocale();try{store::applyPending();}catch(...){trace("Atualização de extensões indisponível.");}rules();WNDCLASS wc{};wc.hInstance=instance;wc.lpfnWndProc=proc;wc.lpszClassName=recovery?L"AetherRecovery":priv?L"AetherPrivate":L"AetherMain";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(instance,MAKEINTRESOURCE(1));wc.hbrBackground=CreateSolidBrush(RGB(17,20,29));RegisterClass(&wc);
 win=CreateWindow(wc.lpszClassName,recovery?L"Aether Browser • Recuperação privada • F8 abre o log":priv?(english?L"Aether Browser   •   Private":L"Aether Browser   •   Privado"):brand,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,0,1220,810,0,0,instance,0);
 jumpList();background::load();BOOL dark=TRUE;DwmSetWindowAttribute(win,20,&dark,sizeof(dark));ShowWindow(win,SW_SHOWMAXIMIZED);if(recovery)simpleUI();SetTimer(win,4,15000,nullptr);trace("Janela criada");
 wchar_t path[MAX_PATH];GetModuleFileName(nullptr,path,MAX_PATH);
 auto dll=LoadLibraryEx((fs::path(path).parent_path()/L"WebView2Loader.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 auto start=(decltype(&CreateCoreWebView2EnvironmentWithOptions))GetProcAddress(dll,"CreateCoreWebView2EnvironmentWithOptions");
 startContext=start;if(!start){error(L"WebView2Loader.dll ausente. Reinstale o navegador.");return 1;}
 auto version=(decltype(&GetAvailableCoreWebView2BrowserVersionString))GetProcAddress(dll,"GetAvailableCoreWebView2BrowserVersionString");
 LPWSTR ver=nullptr;if(version&&SUCCEEDED(version(nullptr,&ver)))trace("Runtime WebView2 "+take(ver));
 if(!recovery){protection::load();if(!priv)SetTimer(win,21,20000,nullptr);}
 auto opts=new Options;if(priv)opts->ext=false;if(!priv&&!prefs.value("rtc",true))opts->AdditionalBrowserArguments=L"";opts->Language=english?L"en-US":L"pt-BR";if(recovery){opts->ext=false;opts->AdditionalBrowserArguments=L"--disable-gpu";}
 auto hr=start(nullptr,(base/(recovery?L"RecoveryData":priv?L"PrivateData":L"WebData")).c_str(),opts,CB(CreateCoreWebView2EnvironmentCompletedHandler,[](HRESULT hr,Env*e){
  checked("Ambiente WebView2 criado",hr);env=AS(e,ICoreWebView2Environment10);if(!env){failed("Ambiente WebView2 indisponivel");return;}create(recovery?1:-2);
 }));opts->Release();
 if(!checked("Solicitar ambiente WebView2",hr))failed("Inicio do WebView2");
 SetTimer(win,1,30000,nullptr);MSG m;while(GetMessage(&m,nullptr,0,0)>0){if(m.message==WM_KEYDOWN&&m.wParam==VK_F8){openLog();continue;}if(recovery&&m.hwnd==inputBox&&m.message==WM_KEYDOWN&&m.wParam==VK_RETURN){simpleGo();continue;}TranslateMessage(&m);DispatchMessage(&m);}
 OleUninitialize();CloseHandle(lock);return 0;
}
