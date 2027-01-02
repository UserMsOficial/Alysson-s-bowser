namespace protection {
string fetchList(int i){
 using namespace updates;
 Internet session{WinHttpOpen(L"Aether Browser Shield",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
 require(session.h);WinHttpSetTimeouts(session.h,5000,5000,8000,15000);
 Internet host{WinHttpConnect(session.h,i==2?L"easylist-downloads.adblockplus.org":L"easylist.to",443,0)};require(host.h);
 const wchar_t* paths[]={L"/easylist/easylist.txt",L"/easylist/easyprivacy.txt",L"/easylistportuguese.txt"};
 Internet req{WinHttpOpenRequest(host.h,L"GET",paths[i],nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
 require(req.h);
 DWORD noRedirect=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
 require(WinHttpSetOption(req.h,WINHTTP_OPTION_REDIRECT_POLICY,&noRedirect,sizeof(noRedirect)));
 require(WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)&&WinHttpReceiveResponse(req.h,nullptr));
 DWORD status=0,n=sizeof(status);
 require(WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&n,nullptr)&&status==200);
 string raw;char buf[32768];
 do{require(WinHttpReadData(req.h,buf,sizeof buf,&n)&&raw.size()+n<=10000000);raw.append(buf,n);}while(n);
 raw.erase(remove(raw.begin(),raw.end(),'\r'),raw.end());return raw;
}
void refresh(bool manual){
 if(loading||priv||recovery||working||(!manual&&(!prefs.value("shield",true)||!prefs.value("autoLists",true))))return;
 auto dir=base/L"Shield";error_code ec;
 auto stamp=fs::last_write_time(dir/L"checked",ec);
 if(!manual&&!ec&&fs::file_time_type::clock::now()-stamp<chrono::hours(24))return;
 working=true;stats();
 thread([dir,manual,next=current]()mutable{
  int ok=0;
  for(int i=0;i<3;i++)try{
   auto text=fetchList(i);if(next[i]&&versionOf(text)==next[i]->version){++ok;continue;}auto fresh=parse(text,i);
   if(!fresh||next[i]&&fresh->version<next[i]->version)continue;
   if(!next[i]||fresh->version!=next[i]->version){
    fs::create_directories(dir);
    auto tmp=dir/L"download.tmp";DeleteFileW(tmp.c_str());
    if(!updates::writeNew(tmp,text)||!MoveFileExW(tmp.c_str(),(dir/listKeys[i]).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))continue;
    next[i]=fresh;
   }
   ++ok;
  }catch(...){}
  if(ok==3)try{fs::create_directories(dir);ofstream(dir/L"checked")<<"OK";}catch(...){}
  defer([next,ok,manual]{current=next;working=false;stats();if(manual)toast(ok==3?(english?"Lists up to date.":"Listas atualizadas."):(english?"Some lists could not refresh. Previous rules kept.":"Falha em algumas listas. Regras anteriores mantidas."));});
 }).detach();
}
}
