// Only compiled as a separate console target inside the isolated test build.
#include "main.cpp"
#include <iostream>
bool runtimeTest(const fs::path& folder){
 using namespace updates;
 if(checkRuntime()!=0){cout<<"No compatible WebView2 on runner; activation untested"<<endl;return false;}
 require(SUCCEEDED(OleInitialize(nullptr)));
 auto path=fs::absolute("WebView2Loader.dll");
 auto dll=LoadLibraryEx(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 auto start=(decltype(&CreateCoreWebView2EnvironmentWithOptions))GetProcAddress(dll,"CreateCoreWebView2EnvironmentWithOptions");
 require(start!=nullptr);
 win=CreateWindowW(L"STATIC",L"Isolated extension check",WS_OVERLAPPEDWINDOW,0,0,640,480,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
 require(win);
 Ptr<Ctrl> ctrl;bool ok=false;
 auto status=[](HRESULT hr){if(FAILED(hr)){cerr<<"WebView2 HRESULT "<<std::hex<<hr<<endl;PostQuitMessage(1);return false;}return true;};
 auto opts=new Options;
 auto result=start(nullptr,(folder.parent_path()/L"profile").c_str(),opts,CB(CreateCoreWebView2EnvironmentCompletedHandler,[&](HRESULT hr,Env* e){
  if(!status(hr))return;
  env=AS(e,ICoreWebView2Environment10);
  if(!env){PostQuitMessage(1);return;}
  status(env->CreateCoreWebView2Controller(win,CB(CreateCoreWebView2ControllerCompletedHandler,[&](HRESULT hr,Ctrl* cc){
   if(!status(hr))return;
   ctrl=cc;Ptr<View> view;ctrl->get_CoreWebView2(&view);
   auto v=AS(view,ICoreWebView2_13);Ptr<ICoreWebView2Profile> p;
   if(!v||!status(v->get_Profile(&p))){PostQuitMessage(1);return;}
   profile=AS(p,ICoreWebView2Profile7);if(!profile){PostQuitMessage(1);return;}
   status(profile->AddBrowserExtension(folder.c_str(),CB(ProfileAddBrowserExtensionCompletedHandler,[&](HRESULT h,Ext* item){
    if(!status(h)||!item)return;
    BOOL enabled=FALSE;item->get_IsEnabled(&enabled);
    cout<<"Extension installed. Enabled="<<enabled<<endl;
    if(!enabled){PostQuitMessage(1);return;}
    status(item->Remove(CB(BrowserExtensionRemoveCompletedHandler,[&](HRESULT code){ok=SUCCEEDED(code);PostQuitMessage(ok?0:1);})));
   })));
  })));
 }));
 opts->Release();require(SUCCEEDED(result));SetTimer(win,912,60000,nullptr);
 MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){if(msg.message==WM_TIMER&&msg.wParam==912)break;TranslateMessage(&msg);DispatchMessageW(&msg);}
 if(ctrl)ctrl->Close();profile.Reset();ctrl.Reset();env.Reset();DestroyWindow(win);OleUninitialize();
 return ok;
}
int main(int argc,char** argv){
 using namespace updates;
 try{
  if(argc==2){
   string id="gighmmpiobklfepjocnamgkkbiglidom";
   auto crx=readSmall(argv[1],128*1024*1024);
   crx3::verify(crx,id,store::checkSignature);
   cout<<"Windows CNG Chrome Web Store signature OK"<<endl;
   auto dir=uniquePath(fs::temp_directory_path());require(fs::create_directory(dir));ImportFolder cleanup{dir};
   auto folder=packages::unpackBytes(crx,dir/"files");string().swap(crx);
   if(checkRuntime()==0){require(runtimeTest(folder));cout<<"WebView2 install, activation and removal OK"<<endl;}else cout<<"WebView2 absent; install test skipped"<<endl;
   return 0;
  }
  auto dir=fs::absolute(L"Simulacao");
  auto cfg=readChannel("canal.json");pin(cfg);
  auto meta=readSmall(dir/"update.json",65536),sig=readSmall(dir/"update.sig",512);
  verify(cfg,meta,sig);
  auto info=J::parse(meta);require(info.at("repo")==official&&info.at("build")==10103);
  auto bytes=readSmall(dir/"Alysson.exe",64*1024*1024);
  string hash=info.at("appSha256");require(hex(digest(bytes))==hash);
  auto testDir=uniquePath(fs::temp_directory_path());require(fs::create_directory(testDir));
  ImportFolder temp{testDir};
  auto target=testDir/"Alysson.exe";
  fs::copy_file("Alysson.exe",target);fs::copy_file("WebView2Loader.dll",testDir/"WebView2Loader.dll");
  auto old=readSmall(target,64*1024*1024);require(old!=bytes);
  TempFile backup;bool caught=false;
  try{replaceApp(target,old,hash,backup);}catch(...){caught=true;}
  require(caught&&readSmall(target,64*1024*1024)==old);
  require(replaceApp(target,bytes,hash,backup));
  require(readSmall(backup.path,64*1024*1024)==old&&readSmall(target,64*1024*1024)==bytes);
  cout<<"Windows: signature, rejection, backup and replacement 10102 -> 10103 OK"<<endl;
  STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
  wstring cmd=L"\""+target.wstring()+L"\" --check";
  require(CreateProcessW(target.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,testDir.c_str(),&si,&pi));
  DWORD code=999;require(WaitForSingleObject(pi.hProcess,30000)==WAIT_OBJECT_0&&GetExitCodeProcess(pi.hProcess,&code));
  CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
  cout<<"New executable started. WebView2 check returned "<<code<<endl;
  require(code==0||code==1);
  return 0;
 }catch(...){cerr<<"Windows validation failed"<<endl;return 1;}
}
