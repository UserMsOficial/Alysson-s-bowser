// Only compiled as a separate console target inside the isolated test build.
#include "main.cpp"
#include <iostream>
int main(int argc,char** argv){
 using namespace updates;
 try{
  if(argc==2){
   string id="gighmmpiobklfepjocnamgkkbiglidom";
   auto crx=readSmall(argv[1],128*1024*1024);
   crx3::verify(crx,id,store::checkSignature);
   cout<<"Windows CNG Chrome Web Store signature OK"<<endl;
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
