// Signed Web Store packages only. Leave local and disabled extensions untouched.
namespace store {
bool validId(const string& s){return s.size()==32&&s.find_first_not_of("abcdefghijklmnop")==string::npos;}
vector<int> parts(string s){
 vector<int> v;istringstream in(s);while(getline(in,s,'.')){
  if(s.empty()||s.size()>5||s.find_first_not_of("0123456789")!=string::npos||stoi(s)>65535||v.size()==4)throw runtime_error("version");
  v.push_back(stoi(s));
 }
 v.resize(4);return v;
}
bool compatible(J before,J after){
 if(security::riskyExtension(after)||after.value("manifest_version",0)!=3||parts(after.at("version"))<=parts(before.at("version")))return false;
 for(auto k:{"permissions","optional_permissions","optional_host_permissions","host_permissions","externally_connectable","content_scripts","key","oauth2","web_accessible_resources","chrome_url_overrides","devtools_page","sandbox","content_security_policy"})
  if(before[k]!=after[k])return false;
 return true;
}
void applyPending(){
 auto parent=base/L"ManagedExtensions";if(priv||recovery||!fs::is_directory(parent)||(GetFileAttributesW(parent.c_str())&FILE_ATTRIBUTE_REPARSE_POINT))return;
 for(auto&item:fs::directory_iterator(parent))try{
  auto root=item.path();if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)continue;
  auto files=root/L"files",backup=root/L"previous",staged=root/L"next.crx";
  if(!fs::exists(files)&&fs::exists(backup))fs::rename(backup,files);
  if(!fs::exists(staged)||!prefs.value("extUpdates",false))continue;
  auto id=readSmall(root/L"extension.id",32);string storeId=identities.at(id).at("store");
  if(!validId(storeId)||!validId(id))continue;
  auto bytes=readSmall(staged,128*1024*1024);fs::remove(staged);
  crx3::verify(bytes,storeId,checkSignature);
  auto path=uniquePath(root);ImportFolder temp{path};auto unpack=packages::unpackBytes(bytes,path);
  auto current=J::parse(readSmall(files/L"manifest.json",1048576),nullptr,true,true);
  auto newer=J::parse(readSmall(unpack/L"manifest.json",1048576),nullptr,true,true);
  if(!compatible(current,newer)){trace("Extensão sem atualização compatível.");continue;}
  fs::remove_all(backup);fs::rename(files,backup);
  try{fs::rename(unpack,files);}catch(...){fs::rename(backup,files);throw;}
  identities[id]["version"]=newer.at("version");saveRecords(base/L"extensions.json",identities);
  fs::remove_all(backup);trace("Extensão atualizada após validação.");
 }catch(...){trace("Falha na atualização de extensão. Confira a versão instalada.");}
}
void refresh(){
 if(priv||recovery||!profile||!prefs.value("extUpdates",false)||running)return;
 auto parent=base/L"ManagedExtensions";error_code ec;
 if(GetFileAttributesW(parent.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)return;
 for(fs::directory_iterator i(parent,ec),end;!ec&&i!=end;i.increment(ec))try{
  auto root=i->path();if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)continue;
  auto id=readSmall(root/L"extension.id",32);if(!exts.count(id)||!identities.contains(id))continue;
  BOOL on=FALSE;exts.at(id)->get_IsEnabled(&on);string sid=identities.at(id).at("store");
  if(!on||!validId(sid)||fs::exists(root/L"next.crx"))continue;
  auto checked=root/L"checked";if(fs::exists(checked)&&fs::file_time_type::clock::now()-fs::last_write_time(checked)<chrono::hours(24))continue;
  ofstream(checked)<<"1";running=true;
  thread([sid,root,id]{
   bool updated=false;
   try{
    auto bytes=fetch(sid);crx3::verify(bytes,sid,checkSignature);
    auto path=uniquePath(fs::temp_directory_path());ImportFolder temp{path};
    auto dir=packages::unpackBytes(bytes,path);
    auto old=J::parse(readSmall(root/L"files"/L"manifest.json",1048576),nullptr,true,true);
    auto newer=J::parse(readSmall(dir/L"manifest.json",1048576),nullptr,true,true);
    if(compatible(old,newer)&&readSmall(root/L"extension.id",32)==id){
     ofstream out(root/L"next.tmp",ios::binary);out<<bytes;out.close();
     if(out){fs::rename(root/L"next.tmp",root/L"next.crx");updated=true;}
    }
   }catch(...){}
   defer([updated]{running=false;if(updated)toast("Extensão verificada. A atualização será aplicada na próxima abertura.");});
  }).detach();break;
 }catch(...){}
}
}
