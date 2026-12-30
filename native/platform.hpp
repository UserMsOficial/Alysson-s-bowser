constexpr auto appId=L"Aether.Browser";
#if defined(__aarch64__) || defined(_M_ARM64)
constexpr auto architecture="ARM64";
#else
constexpr auto architecture="x64";
#endif
bool english=false;
wstring registryValue(const wchar_t* key,const wchar_t* field){
 wchar_t value[32768]{};DWORD n=sizeof(value);
 return RegGetValueW(HKEY_CURRENT_USER,key,field,RRF_RT_REG_SZ,nullptr,value,&n)==ERROR_SUCCESS?value:L"";
}
void setLocale(){
 auto lang=prefs.value("language","system");
 bool pt=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_PORTUGUESE;
 auto chosen=registryValue(L"Software\\AetherBrowser",L"Language");
 if(!prefs.contains("language")&&(chosen==L"en"||chosen==L"pt"))prefs["language"]=lang=utf(chosen);
 english=lang=="en"||(lang=="system"&&!pt);
}
// Preserve absolute paths to managed extensions, site storage and the existing WebView profile.
fs::path dataRoot(fs::path local){
 error_code ec;auto prior=local/L"AlyssonBrowser",current=local/L"AetherBrowser";
 if(fs::is_directory(prior/L"WebData",ec)&&!fs::is_directory(current/L"WebData",ec))return prior;
 return current;
}
const wchar_t* defaultProfile(){return base.filename()==L"AlyssonBrowser"?L"Alysson":L"Aether";}
