// Render Windows file-type icons without opening untrusted downloaded files.
string encode64(const void* bytes,DWORD size){
 DWORD len=0,flags=CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF;
 if(!CryptBinaryToStringA((const BYTE*)bytes,size,flags,nullptr,&len))return {};
 string data(len,0);
 if(!CryptBinaryToStringA((const BYTE*)bytes,size,flags,data.data(),&len))return {};
 data.resize(len);return data;
}
string typeBitmap(const string& path){
 auto suffix=fs::path(wide(path)).extension().wstring();
 if(suffix.empty()||suffix.size()>14||suffix.find_first_not_of(L".abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")!=wstring::npos)return {};
 static map<wstring,string> cache;
 if(cache.count(suffix))return cache[suffix];
 if(cache.size()>=96)return {};
 SHFILEINFOW info{};
 if(!SHGetFileInfoW((L"file"+suffix).c_str(),FILE_ATTRIBUTE_NORMAL,&info,sizeof info,SHGFI_ICON|SHGFI_USEFILEATTRIBUTES|SHGFI_LARGEICON))return {};
 BITMAPV4HEADER h{};h.bV4Size=sizeof h;h.bV4Width=32;h.bV4Height=-32;h.bV4Planes=1;h.bV4BitCount=32;
 h.bV4V4Compression=BI_BITFIELDS;h.bV4RedMask=0xff0000;h.bV4GreenMask=0xff00;h.bV4BlueMask=255;h.bV4AlphaMask=0xff000000;h.bV4CSType=LCS_sRGB;
 HDC dc=CreateCompatibleDC(nullptr);void* bits=nullptr;
 auto img=CreateDIBSection(dc,(BITMAPINFO*)&h,DIB_RGB_COLORS,&bits,nullptr,0);
 string result;
 if(dc&&img&&bits){
  auto old=SelectObject(dc,img);memset(bits,0,4096);
  if(DrawIconEx(dc,0,0,info.hIcon,32,32,0,nullptr,DI_NORMAL)){
   GdiFlush();BITMAPFILEHEADER f{};f.bfType=0x4d42;f.bfOffBits=sizeof f+sizeof h;f.bfSize=f.bfOffBits+4096;
   string data((char*)&f,sizeof f);data.append((char*)&h,sizeof h);data.append((char*)bits,4096);result=encode64(data.data(),data.size());
  }
  SelectObject(dc,old);
 }
 if(img)DeleteObject(img);if(dc)DeleteDC(dc);DestroyIcon(info.hIcon);
 return cache[suffix]=result;
}
J identities=J::object();
void describe(J& row,fs::path dir){
 try{
  auto read=[](fs::path path,size_t max){
   if(GetFileAttributesW(path.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw runtime_error("path");
   auto n=fs::file_size(path);if(!n||n>max)throw runtime_error("size");
   string s(n,0);ifstream f(path,ios::binary);if(!f.read(s.data(),n))throw runtime_error("file");return s;
  };
  auto j=J::parse(read(dir/L"manifest.json",1048576),nullptr,true,true);
  row["version"]=j.value("version","");
  string desc=j.value("description","");
  if(desc.starts_with("__MSG_")&&desc.ends_with("__")&&desc.size()>8){
   string k=desc.substr(6,desc.size()-8);desc.clear();
   for(auto lang:english?vector<string>{"en","en_US"}:vector<string>{"pt_BR","pt","en","en_US"})try{
    auto d=J::parse(read(dir/"_locales"/lang/"messages.json",2097152),nullptr,true,true);
    desc=d.at(k).at("message");break;
   }catch(...){}
  }
  row["description"]=desc;
  J perms=J::object();
  for(auto k:{"permissions","optional_permissions","host_permissions","optional_host_permissions","content_scripts","externally_connectable","web_accessible_resources"})if(j.contains(k))perms[k]=j[k];
  row["permissions"]=perms.empty()?(english?"None declared":"Nenhuma declarada"):perms.dump(2);
  for(auto size:{"48","64","32","128","16"})if(j.contains("icons")&&j["icons"].contains(size)){
   auto name=j["icons"].at(size).get<string>();
   if(name.empty()||name[0]=='/'||name.find("..")!=string::npos||name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_/.-")!=string::npos||!name.ends_with(".png"))continue;
   auto file=dir;for(const auto& piece:fs::path(name)){file/=piece;if(GetFileAttributesW(file.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw runtime_error("icon");}
   auto png=read(file,98304);if(png.substr(1,3)=="PNG")row["png"]=encode64(png.data(),png.size());break;
  }
 }catch(...){}
}
void managedDetails(J& rows){
 error_code ec;auto parent=base/L"ManagedExtensions";
 for(fs::directory_iterator it(parent,ec),end;!ec&&it!=end;it.increment(ec)){
  auto dir=it->path();if(GetFileAttributesW(dir.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)continue;
  string id(32,0);ifstream f(dir/L"extension.id",ios::binary);if(!f.read(id.data(),32))continue;
  for(auto& row:rows)if(row["id"]==id)describe(row,dir/L"files");
 }
}
