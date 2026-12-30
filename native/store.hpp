#include "crx3.hpp"
namespace store {
using namespace updates;
bool running=false;
bool active(){return running;}
bool checkSignature(string_view key,string_view sig,string_view pre,string_view data){
 if(hex(digest(string(key)))!=crx3::storePin||sig.size()!=256)return false;
 CERT_PUBLIC_KEY_INFO* info=nullptr;DWORD n=0;
 if(!CryptDecodeObjectEx(X509_ASN_ENCODING,X509_PUBLIC_KEY_INFO,(BYTE*)key.data(),DWORD(key.size()),CRYPT_DECODE_ALLOC_FLAG,nullptr,&info,&n))return false;
 BCRYPT_KEY_HANDLE pub=nullptr;
 auto imported=CryptImportPublicKeyInfoEx2(X509_ASN_ENCODING,info,0,nullptr,&pub);LocalFree(info);
 if(!imported)return false;
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE h=nullptr;
 BYTE hash[32];BCRYPT_PKCS1_PADDING_INFO pad{BCRYPT_SHA256_ALGORITHM};
 bool ok=!BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)
   &&!BCryptCreateHash(alg,&h,nullptr,0,nullptr,0,0)
   &&!BCryptHashData(h,(PUCHAR)pre.data(),DWORD(pre.size()),0)
   &&!BCryptHashData(h,(PUCHAR)data.data(),DWORD(data.size()),0)
   &&!BCryptFinishHash(h,hash,32,0)
   &&!BCryptVerifySignature(pub,&pad,hash,32,(PUCHAR)sig.data(),DWORD(sig.size()),BCRYPT_PAD_PKCS1);
 if(h)BCryptDestroyHash(h);
 if(alg)BCryptCloseAlgorithmProvider(alg,0);
 BCryptDestroyKey(pub);return ok;
}
string fetch(const string& id){
 require(id.size()==32&&id.find_first_not_of("abcdefghijklmnop")==string::npos);
 Internet session{WinHttpOpen(L"AetherBrowser",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
 require(session.h);WinHttpSetTimeouts(session.h,10000,10000,12000,30000);
 wstring host=L"clients2.google.com",path=wide("/service/update2/crx?response=redirect&prodversion=145.0.0.0&acceptformat=crx3&x=id%3D"+id+"%26uc");
 for(int pass=0;pass<4;++pass){
  Internet server{WinHttpConnect(session.h,host.c_str(),INTERNET_DEFAULT_HTTPS_PORT,0)};require(server.h);
  Internet req{WinHttpOpenRequest(server.h,L"GET",path.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};require(req.h);
  DWORD off=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES;
  require(WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&off,sizeof(off)));
  require(WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)&&WinHttpReceiveResponse(req.h,nullptr));
  DWORD status=0,n=sizeof status;
  require(WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&n,nullptr));
  if(status==301||status==302||status==303||status==307||status==308){
   wchar_t buf[8192]{};n=sizeof buf;
   require(WinHttpQueryHeaders(req.h,WINHTTP_QUERY_LOCATION,nullptr,buf,&n,nullptr));
   wstring url(buf);auto i=url.find('/',8);require(url.starts_with(L"https://")&&i!=wstring::npos);
   host=url.substr(8,i-8);path=url.substr(i);
   require(host==L"clients2.googleusercontent.com"||host==L"clients2.google.com"||host==L"dl.google.com");
   continue;
  }
  require(status==200);
  constexpr DWORD limit=128*1024*1024;
  string data;DWORD size=0;n=sizeof size;
  if(WinHttpQueryHeaders(req.h,WINHTTP_QUERY_CONTENT_LENGTH|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&size,&n,nullptr)){
   require(size<=limit);data.reserve(size);
  }
  char buf[32768];
  do{require(WinHttpReadData(req.h,buf,sizeof buf,&n)&&data.size()+n<=limit);data.append(buf,n);}while(n);
  require(!size||data.size()==size);return data;
 }
 throw runtime_error("redirect");
}
void state(bool active,string message){
 running=active;send({{"event","store"},{"busy",active},{"message",message}});toast(message);
}
void start(string page){
 auto id=crx3::listing(page);
 if(priv||recovery||!profile||running||id.empty())return;
 if(duplicate("",id)){toast("Esta extensão já está instalada ou em instalação.");return;}
 state(true,"Baixando extensão da Chrome Web Store…");
 thread([id]{
  string why="A loja não entregou o pacote. Tente novamente mais tarde.";
  try{
   auto bytes=fetch(id);
   why="A assinatura ou o identificador da extensão não confere.";
   crx3::verify(bytes,id,checkSignature);
   why="Falha ao extrair a extensão. Verifique o espaço em disco.";
   auto temp=make_shared<ImportFolder>();
   auto parent=base/L"ManagedExtensions";fs::create_directories(parent);
   auto dir=uniquePath(parent);require(fs::create_directory(dir));temp->root=dir;
   auto path=packages::unpackBytes(bytes,dir/L"files");require(path==dir/L"files");
   string().swap(bytes);
   defer([temp,path,id]{
    if(closing)return;
    state(false,"Pacote verificado. Confira as permissões.");
    offerExtension(path,temp,id);
   });
  }catch(...){defer([why]{if(!closing){trace(why);state(false,why);}});}
 }).detach();
}
}
