#include "packages.hpp"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
 if(argc!=2)return 1;
 namespace fs=std::filesystem;
 auto root=fs::path(argv[1]);
 for(auto file:{"ok.zip","ok.crx","ok.nex","wrapper.zip","bad.zip","trunc.crx"}){
 bool ok=false;
 try{auto dir=packages::unpack(root/file,root/(std::string(file)+"-extracted"));ok=fs::is_regular_file(dir/"manifest.json");}catch(...){}
 std::cout<<file<<" "<<(ok?"imported":"rejected")<<std::endl;
 assert(ok==(std::string(file).starts_with("ok")||std::string(file).starts_with("wrapper")));
 }
}
