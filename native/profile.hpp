#include <wincrypt.h>
constexpr size_t PROFILE_LIMIT=16*1024*1024;
bool validState(const J& j){
 return j.is_object()&&j.contains("prefs")&&j.at("prefs").is_object()&&j.contains("history")&&j.at("history").is_array()&&j.contains("stars")&&j.at("stars").is_array();
}
bool sealedWrite(fs::path path,const string& data){
 if(data.size()>PROFILE_LIMIT)return false;
 DATA_BLOB plain{(DWORD)data.size(),(BYTE*)data.data()},cipher{};
 if(!CryptProtectData(&plain,L"Aether",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&cipher))return false;
 auto tmp=path;tmp+=L".tmp";DeleteFileW(tmp.c_str());
 HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 DWORD n=0;
 bool ok=file!=INVALID_HANDLE_VALUE&&WriteFile(file,cipher.pbData,cipher.cbData,&n,nullptr)&&n==cipher.cbData&&FlushFileBuffers(file);
 LocalFree(cipher.pbData);if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
 if(ok)ok=MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
 if(!ok)DeleteFileW(tmp.c_str());return ok;
}
J readState(fs::path path,bool allowLegacy=true,bool* legacy=nullptr){
 error_code ec;auto n=fs::file_size(path,ec);if(ec||!n||n>PROFILE_LIMIT+4096)return {};
 string data(n,'\0');ifstream f(path,ios::binary);if(!f.read(data.data(),n))return {};
 auto offset=data.find_first_not_of(" \t\n\r");
 bool clear=offset!=string::npos&&(data[offset]=='{'||data[offset]=='[');
 if(legacy)*legacy=clear;
 if(clear&&!allowLegacy)return {};
 if(!clear){
  DATA_BLOB cipher{DWORD(n),(BYTE*)data.data()},plain{};
  if(!CryptUnprotectData(&cipher,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&plain))return {};
  data.assign((char*)plain.pbData,plain.cbData);SecureZeroMemory(plain.pbData,plain.cbData);LocalFree(plain.pbData);
 }
 auto result=J::parse(data,nullptr,false);
 SecureZeroMemory(data.data(),data.size());return result;
}
// Each metadata file migrates independently. A failed decrypt must never
// replace an existing record with an empty data set.
set<fs::path> readOnlyRecords;
bool saveRecords(const fs::path& file,const J& value){
 if(priv||recovery||readOnlyRecords.contains(file))return false;
 if(!sealedWrite(file,dump(value))){trace("Falha ao proteger dados locais.");return false;}
 return true;
}
J loadRecords(const fs::path& file,bool array=false){
 if(priv||recovery)return {};
 error_code ec;if(!fs::exists(file,ec)&&!ec)return {};
 bool legacy=false;
 auto value=readState(file,true,&legacy);
 if(array?!value.is_array():!value.is_object()){
  readOnlyRecords.insert(file);trace("Arquivo protegido indisponível. Original preservado.");return {};
 }
 if(legacy&&!saveRecords(file,value))error(L"Não foi possível proteger os dados antigos. Verifique o espaço em disco.");
 return value;
}
bool readOnlyProfile=false,forgetHistory=false;
string snapshot;bool sealed=false;
void restoreProfile(){
 bool found=false;
 for(auto f:{L"state.json",L"state.bak"}){
  error_code ec;if(!fs::exists(base/f,ec))continue;
  found=true;auto j=readState(base/f);
  if(validState(j)){
   ifstream in(base/f,ios::binary);sealed=in.peek()==1;saved=move(j);snapshot=dump(saved);recovered=wstring(f)==L"state.bak";break;
  }
  trace("Perfil inválido. Tentando cópia.");
 }
 readOnlyProfile=found&&snapshot.empty();
 if(priv){saved={{"prefs",saved.value("prefs",J::object())}};snapshot.clear();return;}
 if(readOnlyProfile)error(L"Não foi possível abrir o perfil. Os arquivos serão preservados e esta sessão não será salva.");
 auto marker=base/L"session.open";unclean=fs::exists(marker);ofstream(marker)<<"1";
}
void commitProfile(){
 if(readOnlyProfile||!validState(saved))return;
 auto data=dump(saved);if(sealed&&data==snapshot&&!forgetHistory&&fs::exists(base/L"state.bak")&&!recovered)return;
 if(data.size()>PROFILE_LIMIT){toast("Perfil acima de 16 MB. Limpe parte do histórico.");return;}
 string prior=snapshot.empty()?data:snapshot;
 if(forgetHistory||prefs.value("clearExit",false)||prefs.value("noHistory",false)){
  auto j=J::parse(prior);for(auto k:{"session","history","workspace","icons"})j.erase(k);
  j["history"]=J::array();prior=dump(j);
 }
 if(!sealedWrite(base/L"state.bak",prior)||!sealedWrite(base/L"state.json",data)){toast("Não foi possível salvar o perfil.");return;}
 sealed=true;snapshot=move(data);forgetHistory=false;recovered=false;
}
