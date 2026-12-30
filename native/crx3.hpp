#pragma once
#include "packages.hpp"
#include <string_view>
namespace crx3 {
using namespace std;
using packages::test;
string listing(string_view url){
 constexpr string_view prefix="https://chromewebstore.google.com/detail/";
 if(!url.starts_with(prefix))return {};
 url=url.substr(prefix.size());url=url.substr(0,url.find_first_of("?#"));
 if(url.ends_with('/'))url.remove_suffix(1);
 auto id=url.substr(url.rfind('/')+1);
 return id.size()==32&&id.find_first_not_of("abcdefghijklmnop")==id.npos?string(id):"";
}
uint32_t var(string_view& s){
 uint32_t n=0;
 for(int i=0;i<=28;i+=7){
  test(!s.empty());unsigned char b=s.front();s.remove_prefix(1);
  test(i<28||b<16);n|=uint32_t(b&127)<<i;if(b<128)return n;
 }
 throw runtime_error("varint");
}
template<class F>void fields(string_view s,F f){
 while(!s.empty()){
  auto tag=var(s);test((tag&7)==2&&tag>7);
  auto n=var(s);test(n<=s.size());f(tag>>3,s.substr(0,n));s.remove_prefix(n);
 }
}
// Require a valid Chrome Web Store RSA proof over both the requested ID and ZIP.
template<class Verify>void verify(const string& bytes,const string& requested,Verify check){
 test(bytes.starts_with("Cr24")&&packages::word(bytes,4)==3);
 auto offset=packages::payload(bytes);test(offset<=1024*1024);
 string_view body(bytes),header;
 vector<pair<string_view,string_view>> proofs;
 fields(body.substr(12,offset-12),[&](auto tag,auto val){
  if(tag==10000){test(header.empty());header=val;}
  if(tag==2){
   string_view key,sig;fields(val,[&](auto k,auto v){if(k==1)key=v;if(k==2)sig=v;});
   test(proofs.size()<16);proofs.emplace_back(key,sig);
  }
 });
 string id;
 fields(header,[&](auto k,auto v){if(k==1){test(v.size()==16&&id.empty());for(unsigned char c:v){id+='a'+(c>>4);id+='a'+(c&15);}}});
 test(id==requested&&id.size()==32);
 string prefix("CRX3 SignedData\0",16);
 for(int i=0;i<4;i++)prefix+=char(header.size()>>(8*i));
 prefix+=header;
 for(auto [key,sig]:proofs)if(check(key,sig,prefix,body.substr(offset)))return;
 throw runtime_error("signature");
}
constexpr auto storePin="b5e4096227b83f82101fc2aa49f2a251accde3d98471464dd17d1819b43786b0";
}
