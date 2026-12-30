#include "crx3.hpp"
#include <openssl/evp.h>
#include <openssl/x509.h>
#include <cassert>
#include <iostream>
using namespace std;
bool check(string_view key,string_view sig,string_view prefix,string_view zip){
 unsigned char hash[32];unsigned n=0;EVP_Digest(key.data(),key.size(),hash,&n,EVP_sha256(),nullptr);
 string hex;for(auto b:hash){char h[3];snprintf(h,3,"%02x",b);hex+=h;}
 if(hex!=crx3::storePin)return false;
 auto p=(const unsigned char*)key.data();auto k=d2i_PUBKEY(nullptr,&p,key.size());auto c=EVP_MD_CTX_new();
 bool ok=k&&EVP_DigestVerifyInit(c,nullptr,EVP_sha256(),nullptr,k)==1&&EVP_DigestVerifyUpdate(c,prefix.data(),prefix.size())==1&&EVP_DigestVerifyUpdate(c,zip.data(),zip.size())==1&&EVP_DigestVerifyFinal(c,(const unsigned char*)sig.data(),sig.size())==1;
 EVP_MD_CTX_free(c);EVP_PKEY_free(k);return ok;
}
int main(int argc,char** argv){
 assert(argc==3);
 string id="gighmmpiobklfepjocnamgkkbiglidom";
 assert(crx3::listing("https://chromewebstore.google.com/detail/adblock/"+id+"?hl=pt")==id);
 assert(crx3::listing("https://chromewebstore.google.com.example/detail/"+id).empty());
 ifstream in(argv[1],ios::binary);string data((istreambuf_iterator<char>(in)),{});
 crx3::verify(data,id,check);
 auto rejects=[&](string expected){try{crx3::verify(data,expected,check);return false;}catch(...){return true;}};
 assert(rejects(string(32,'a')));data.back()^=1;assert(rejects(id));data.back()^=1;
 cerr<<"Signature, ID, tamper checks OK\n";
 auto root=packages::unpackBytes(data,argv[2]);
 assert(!filesystem::exists(root/"_metadata")&&filesystem::exists(root/"manifest.json"));
 cerr<<"Extraction OK\n";
}
