// Native boundaries. Do not use host-only comparisons for permission grants.
namespace security {
string origin(const string& url){
 if(!http(url)||!url.starts_with("https://"))return {};
 auto authority=url.substr(8,url.find_first_of("/?#",8)-8);
 if(authority.empty()||authority.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-[]")!=string::npos)return {};
 for(auto& ch:authority)if(ch>='A'&&ch<='Z')ch+=32;
 if(authority.ends_with(":443"))authority.resize(authority.size()-4);
 return "https://"+authority;
}
bool sameSecureOrigin(const string& page,const string& requester){
 auto top=origin(page);return !top.empty()&&top==origin(requester);
}
bool blockedTransport(string url,bool isolated){
 if(!isolated&&!prefs.value("httpsOnly",false))return false;
 if(url.starts_with("blob:"))url.erase(0,5);
 return url.starts_with("http://");
}
const char* permissionName(COREWEBVIEW2_PERMISSION_KIND k){
 switch(k){
 case COREWEBVIEW2_PERMISSION_KIND_CAMERA:return english?"camera":"a câmera";
 case COREWEBVIEW2_PERMISSION_KIND_MICROPHONE:return english?"microphone":"o microfone";
 case COREWEBVIEW2_PERMISSION_KIND_NOTIFICATIONS:return english?"notifications":"as notificações";
 case COREWEBVIEW2_PERMISSION_KIND_GEOLOCATION:return english?"location":"a localização";
 case COREWEBVIEW2_PERMISSION_KIND_CLIPBOARD_READ:return english?"clipboard":"a área de transferência";
 case COREWEBVIEW2_PERMISSION_KIND_FILE_READ_WRITE:return english?"file access":"os arquivos selecionados";
 case COREWEBVIEW2_PERMISSION_KIND_LOCAL_NETWORK:return english?"local network":"a rede local";
 case COREWEBVIEW2_PERMISSION_KIND_LOOPBACK_NETWORK:return english?"local services":"os serviços locais";
 case COREWEBVIEW2_PERMISSION_KIND_OTHER_SENSORS:return english?"sensors":"os sensores";
 case COREWEBVIEW2_PERMISSION_KIND_MIDI_SYSTEM_EXCLUSIVE_MESSAGES:return english?"MIDI devices":"os dispositivos MIDI";
 case COREWEBVIEW2_PERMISSION_KIND_MULTIPLE_AUTOMATIC_DOWNLOADS:return english?"multiple downloads":"os downloads múltiplos";
 case COREWEBVIEW2_PERMISSION_KIND_LOCAL_FONTS:return english?"local fonts":"as fontes locais";
 case COREWEBVIEW2_PERMISSION_KIND_WINDOW_MANAGEMENT:return english?"window management":"o gerenciamento de janelas";
 default:return nullptr;
 }
}
struct Decision {
 Ptr<ICoreWebView2PermissionRequestedEventArgs> args;
 Ptr<ICoreWebView2Deferral> wait;
 ~Decision(){if(wait)wait->Complete();}
};
void permission(weak_ptr<Tab> weak,View* view,ICoreWebView2PermissionRequestedEventArgs* args){
 COREWEBVIEW2_PERMISSION_KIND kind{};
 if(FAILED(args->get_PermissionKind(&kind))){args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);return;}
 auto name=permissionName(kind);if(!name)return;
 auto policy=AS(args,ICoreWebView2PermissionRequestedEventArgs3);
 bool temporary=policy&&SUCCEEDED(policy->put_SavesInProfile(FALSE));
 args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
 auto tab=weak.lock();if(!temporary||!tab||tab->dead||tab->retired||tab->id!=active||tab->id<=0||locked||exiting)return;
 auto source=READ(args,Uri),page=READ(view,Source);
 if(!sameSecureOrigin(page,source))return;
 const char* key=kind==COREWEBVIEW2_PERMISSION_KIND_CAMERA?"camera":kind==COREWEBVIEW2_PERMISSION_KIND_MICROPHONE?"mic":
  kind==COREWEBVIEW2_PERMISSION_KIND_GEOLOCATION?"location":kind==COREWEBVIEW2_PERMISSION_KIND_NOTIFICATIONS?"notifications":
  kind==COREWEBVIEW2_PERMISSION_KIND_CLIPBOARD_READ?"clipboard":nullptr;
 if(key&&(prefs.value(key,false)||!scopeFor(domain(source),key).empty()))return;
 BOOL user=FALSE;args->get_IsUserInitiated(&user);
 if(!user&&(kind==COREWEBVIEW2_PERMISSION_KIND_CLIPBOARD_READ||kind==COREWEBVIEW2_PERMISSION_KIND_NOTIFICATIONS||
  kind==COREWEBVIEW2_PERMISSION_KIND_FILE_READ_WRITE||kind==COREWEBVIEW2_PERMISSION_KIND_MULTIPLE_AUTOMATIC_DOWNLOADS))return;
 static bool asking=false;
 if(asking)return;
 auto request=make_shared<Decision>();request->args=args;
 if(FAILED(args->GetDeferral(&request->wait))||!request->wait)return;
 defer([weak,request,page,name]{
  auto valid=[&]{
   auto t=weak.lock();return t&&!t->dead&&!t->retired&&t->v&&t->id==active&&
     !locked&&!exiting&&!closing&&t->visible&&READ(t->v,Source)==page&&GetForegroundWindow()==win;
  };
  if(asking||!valid())return;
  auto text=origin(page)+"\n\n"+(english?"Allow access to ":"Permitir acesso a ")+name+(english?" this time?":" desta vez?");
  asking=true;
  auto answer=MessageBoxW(win,wide(text).c_str(),brand,MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2);
  asking=false;
  if(answer==IDYES&&valid())request->args->put_State(COREWEBVIEW2_PERMISSION_STATE_ALLOW);
 });
}
bool protect(View* view,weak_ptr<Tab> tab){
 EventRegistrationToken token{};
 auto api=AS(view,ICoreWebView2_14);
 if(!api||FAILED(api->add_ServerCertificateErrorDetected(CB(ServerCertificateErrorDetectedEventHandler,[](View*,ICoreWebView2ServerCertificateErrorDetectedEventArgs* args){
  args->put_Action(COREWEBVIEW2_SERVER_CERTIFICATE_ERROR_ACTION_CANCEL);
 }),&token)))return false;
 return SUCCEEDED(view->add_PermissionRequested(CB(PermissionRequestedEventHandler,[tab](View* v,ICoreWebView2PermissionRequestedEventArgs* a){
  permission(tab,v,a);
 }),&token));
}
bool riskyExtension(const J& manifest){
 for(auto k:{"permissions","optional_permissions"})if(manifest.contains(k)){
  if(!manifest[k].is_array())return true;
  for(auto& perm:manifest[k])if(perm=="debugger"||perm=="nativeMessaging"||perm=="proxy"||perm=="management")return true;
 }
 return false;
}
}
