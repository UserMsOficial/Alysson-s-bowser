bool newsBusy=false;
void getNews(){
 if(priv||recovery||newsBusy)return;
 newsBusy=true;
 thread([en=english]{
  using namespace updates;string xml;
  try{
   Internet session{WinHttpOpen(L"Aether Browser",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
   require(session.h);WinHttpSetTimeouts(session.h,4000,5000,5000,8000);
   Internet host{WinHttpConnect(session.h,L"feeds.bbci.co.uk",443,0)};require(host.h);
   Internet request{WinHttpOpenRequest(host.h,L"GET",en?L"/news/world/rss.xml":L"/portuguese/rss.xml",nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
   require(request.h);DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
   require(WinHttpSetOption(request.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy)));
   require(WinHttpSendRequest(request.h,nullptr,0,nullptr,0,0,0)&&WinHttpReceiveResponse(request.h,nullptr));
   DWORD code=0,size=sizeof(code);
   require(WinHttpQueryHeaders(request.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&size,nullptr)&&code==200);
   char buf[16384];DWORD n=0;
   do{require(WinHttpReadData(request.h,buf,sizeof(buf),&n)&&xml.size()+n<=1200000);xml.append(buf,n);}while(n);
   require(xml.find("<rss")!=string::npos&&xml.find("<!DOCTYPE")==string::npos);
  }catch(...){xml.clear();}
  defer([en,xml=std::move(xml)]{newsBusy=false;send({{"event","news"},{"xml",xml},{"en",en}});});
 }).detach();
}
