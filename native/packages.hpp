#pragma once
#include "miniz/miniz.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <cstdint>
#include <cstring>
namespace packages {
namespace fs=std::filesystem;
using std::string;
void test(bool ok){if(!ok)throw std::runtime_error("invalid package");}
uint32_t word(const string& s,size_t offset){
 test(s.size()>=offset+4);
 auto p=reinterpret_cast<const unsigned char*>(s.data()+offset);
 return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
}
size_t payload(const string& data){
 if(data.starts_with("PK\x03\x04"))return 0;
 test(data.starts_with("Cr24")||data.starts_with("NEX!"));
 auto version=word(data,4);size_t off=0;
 if(version==3)off=12ULL+word(data,8);
 if(version==2)off=16ULL+word(data,8)+word(data,12);
 test(off>12&&off+4<=data.size()&&data.compare(off,4,"PK\x03\x04")==0);
 return off;
}
struct Zip{
 mz_zip_archive z{};
 ~Zip(){if(z.m_pState)mz_zip_reader_end(&z);}
};
void safeName(string part){
 test(!part.empty()&&part.size()<=240&&part.back()!=' '&&part.back()!='.');
 test(part.find_first_of("\\:*?\"<>|")==string::npos);
 for(unsigned char c:part)test(c>=32);
 auto base=part.substr(0,part.find('.'));
 for(char& c:base)if(c>='a'&&c<='z')c-=32;
 while(!base.empty()&&base.back()==' ')base.pop_back();
 test(base!="CON"&&base!="PRN"&&base!="AUX"&&base!="NUL"&&base!="CONIN$"&&base!="CONOUT$");
 test(!((base.starts_with("COM")||base.starts_with("LPT"))&&base.size()>=4&&base.size()<=5));
}
fs::path unpackBytes(const string& bytes,const fs::path& root){
 test(bytes.size()>4&&bytes.size()<=128*1024*1024);
 auto off=payload(bytes);Zip a;auto z=&a.z;
 test(mz_zip_reader_init_mem(z,bytes.data()+off,bytes.size()-off,0));
 auto n=mz_zip_reader_get_num_files(z);test(n>0&&n<=6000);
 uint64_t total=0;
 test(fs::create_directory(root));
 try{
 for(unsigned i=0;i<n;++i){
  mz_zip_archive_file_stat st{};test(mz_zip_reader_file_stat(z,i,&st));
  string name=st.m_filename;
  test(!name.empty()&&name.size()<768&&name.size()+1==mz_zip_reader_get_filename(z,i,nullptr,0));
  test(!st.m_is_encrypted&&st.m_is_supported&&((st.m_external_attr>>16)&0170000)!=0120000);
  test(st.m_uncomp_size<=32*1024*1024);total+=st.m_uncomp_size;test(total<=512*1024*1024);
  if(name.back()=='/')name.pop_back();
  fs::path path=root;size_t start=0;
  for(;;){
   auto sep=name.find('/',start);auto part=name.substr(start,sep-start);safeName(part);
   path/=fs::u8path(part);if(sep==string::npos)break;start=sep+1;
  }
  if(st.m_is_directory||name.starts_with("_metadata/"))continue;
  fs::create_directories(path.parent_path());test(!fs::exists(path));
  std::vector<unsigned char> data(std::max<size_t>(1,st.m_uncomp_size));
  test(mz_zip_reader_extract_to_mem(z,i,data.data(),st.m_uncomp_size,0));
  std::ofstream f(path,std::ios::binary);f.write((char*)data.data(),st.m_uncomp_size);f.close();test(bool(f));
 }
 auto manifest=[](const fs::path& p){return fs::is_regular_file(p/"manifest.json")&&fs::file_size(p/"manifest.json")<1024*1024;};
 if(manifest(root))return root;
 fs::path match;
 for(auto& sub:fs::directory_iterator(root))if(sub.is_directory()&&manifest(sub.path())){test(match.empty());match=sub.path();}
 test(!match.empty());return match;
 }catch(...){std::error_code ec;fs::remove_all(root,ec);throw;}
}
fs::path unpack(const fs::path& file,const fs::path& root){
 auto sz=fs::file_size(file);test(sz>4&&sz<=128*1024*1024);
 std::ifstream in(file,std::ios::binary);string bytes(sz,0);test(bool(in.read(bytes.data(),sz)));
 return unpackBytes(bytes,root);
}
}
