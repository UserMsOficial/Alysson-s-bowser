string scopeFor(string host,const string& key){
 if(!prefs.contains("sites")||!prefs.at("sites").is_object())return {};
 const auto& sites=prefs.at("sites");
 while(!host.empty()){
  if(sites.contains(host)&&sites.at(host).is_object()&&sites.at(host).contains(key))return sites.at(host).value(key,false)?host:"";
  auto pos=host.find('.');if(pos==string::npos)break;host.erase(0,pos+1);
 }
 return {};
}
int pendingPurge=0;
bool exiting=false,drained=false;
void endPurge(){
 if(--pendingPurge==0&&exiting){drained=true;PostMessage(win,WM_CLOSE,0,0);}
}
void purgeSite(Ref t,string next=""){
 if(!t->v||t->site.empty()||priv)return;
 auto scope=scopeFor(t->site,"cookies");
 if(scope.empty()||scope==scopeFor(next,"cookies"))return;
 if(!exiting)for(auto&[id,other]:tabs)if(other!=t&&scopeFor(other->site,"cookies")==scope)return;
 auto api=AS(t->v,ICoreWebView2_2);Ptr<ICoreWebView2CookieManager> cookies;
 if(!api||FAILED(api->get_CookieManager(&cookies))||!cookies)return;
 ++pendingPurge;
 auto hr=cookies->GetCookies(L"",CB(GetCookiesCompletedHandler,[scope,cookies](HRESULT hr,ICoreWebView2CookieList* list){
  struct Done{~Done(){endPurge();}} done;
  if(FAILED(hr)||!list){trace("Falha ao listar cookies.");return;}
  UINT n=0;list->get_Count(&n);
  for(UINT i=0;i<n;i++){
   Ptr<ICoreWebView2Cookie> c;if(FAILED(list->GetValueAtIndex(i,&c))||!c)continue;
   auto h=READ(c,Domain);if(h.starts_with("."))h.erase(0,1);
   if(scopeFor(h,"cookies")==scope&&FAILED(cookies->DeleteCookie(c.Get())))trace("Falha ao excluir cookie.");
  }
 }));
 if(FAILED(hr)){trace("GetCookies indisponível.");endPurge();}
}
