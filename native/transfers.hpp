J previous=J::array(),records=J::array();
void loadTransfers(){
 if(priv||recovery)return;
 auto data=loadRecords(base/L"downloads.json",true);
 if(!data.is_array())return;
 for(auto&r:data){
  if(!r.is_object()||!r["path"].is_string()||!r["state"].is_string()||!r["url"].is_string())continue;
  r["id"]=-1-(int)previous.size();r["can"]=false;
  if(r["state"]=="Baixando"||r["state"]=="Pausado"||r["state"]=="Na fila"){
   r["state"]="Interrompido";r["rate"]=0;r["detail"]="Sessão encerrada";
  }
  previous.push_back(r);
 }
}
void persistTransfers(){
 if(priv||recovery)return;
 J out=previous;
 for(auto r:records){
  if(r["extension"]==true||r["temporary"]==true||r.value("ephemeral",false))continue;
  string url=r["url"];auto end=url.find_first_of("?#");
  if(end!=string::npos||url.find('@')!=string::npos){url="";r["url"]=url;}
  out.push_back(r);
 }
 if(out.size()>500)out.erase(out.begin(),out.end()-500);
 saveRecords(base/L"downloads.json",out);
}
void notifyFile(){
 if(priv||!prefs.value("notify",true)||GetForegroundWindow()==win)return;
 NOTIFYICONDATAW n{sizeof n};n.hWnd=win;n.uID=10;n.uFlags=NIF_ICON|NIF_TIP;
 n.hIcon=LoadIcon(GetModuleHandle(nullptr),MAKEINTRESOURCE(1));wcscpy(n.szTip,brand);
 Shell_NotifyIconW(NIM_ADD,&n);n.uFlags=NIF_INFO;n.dwInfoFlags=NIIF_INFO;wcscpy(n.szInfoTitle,brand);wcscpy(n.szInfo,english?L"Download complete. Open Downloads to view the file.":L"Download concluído. Abra Downloads para ver o arquivo.");
 Shell_NotifyIconW(NIM_MODIFY,&n);SetTimer(win,10,15000,nullptr);
}
fs::path category(fs::path p){
 auto ext=p.extension().wstring();CharLowerBuffW(ext.data(),ext.size());
 static const map<wstring,wstring> types={{L".pdf",L"Documentos"},{L".txt",L"Documentos"},{L".docx",L"Documentos"},{L".xlsx",L"Documentos"},{L".jpg",L"Imagens"},{L".webp",L"Imagens"},{L".jpeg",L"Imagens"},{L".png",L"Imagens"},{L".mp4",L"Vídeos"},{L".webm",L"Vídeos"},{L".mp3",L"Música"},{L".wav",L"Música"},{L".zip",L"Compactados"},{L".7z",L"Compactados"},{L".rar",L"Compactados"},{L".exe",L"Aplicativos"},{L".msi",L"Aplicativos"}};
 if(!types.count(ext)||!p.is_absolute())return p;
 auto dir=p.parent_path()/types.at(ext);error_code ec;fs::create_directories(dir,ec);
 if(ec||GetFileAttributesW(dir.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)return p;
 return dir/p.filename();
}
void fileAction(int id,string action){
 auto &list=id<0?previous:records;
 size_t index=id<0?size_t(-1LL-id):size_t(id);if(index>=list.size())return;
 auto r=list[index];if(r["extension"]==true||r["temporary"]==true||r["state"]=="Bloqueado")return;
 fs::path path=wide(r.value("path",""));error_code ec;
 if(!path.is_absolute()||path.wstring().starts_with(L"\\\\")||!fs::is_regular_file(path,ec))return toast("Arquivo indisponível.");
 if(action=="folder"){ShellExecuteW(win,L"explore",path.parent_path().c_str(),nullptr,nullptr,SW_SHOW);return;}
 if(r["state"]!="Concluído")return;
 if(action=="open"){
  if(MessageBoxW(win,(L"Abrir o arquivo com o Windows?\n\n"+path.wstring()+L"\n\nContinue somente se confiar na origem.").c_str(),brand,MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)==IDYES)
   if((INT_PTR)ShellExecuteW(win,L"open",path.c_str(),nullptr,nullptr,SW_SHOW)<=32)toast("O Windows não abriu o arquivo.");
 }else if(action=="hash"){
  toast("Calculando SHA-256…");
  thread([path]{
   BCRYPT_ALG_HANDLE alg{};BCRYPT_HASH_HANDLE hash{};unsigned char bytes[32],buf[65536];ifstream in(path,ios::binary);
   bool ok=in&&BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0&&BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0;
   while(ok&&in){in.read((char*)buf,sizeof buf);if(in.gcount())ok=BCryptHashData(hash,buf,(ULONG)in.gcount(),0)>=0;}
   ok=ok&&in.eof()&&!in.bad()&&BCryptFinishHash(hash,bytes,32,0)>=0;
   if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);
   string hex;if(ok)for(auto b:bytes){const char* h="0123456789abcdef";hex+=h[b>>4];hex+=h[b&15];}
   defer([hex]{send({{"event","hash"},{"value",hex}});});
  }).detach();
 }
}
void throttle(Ref t){
 if(!t->v||t->id<0)return;
 int rate=clamp(prefs.value("limit",0),0,20480);
 int upload=clamp(prefs.value("upload",0),0,20480);
 J args={{"offline",false},{"latency",0},{"downloadThroughput",rate?rate*1024:-1},{"uploadThroughput",upload?upload*1024:-1}};
 t->v->CallDevToolsProtocolMethod(L"Network.emulateNetworkConditions",wide(dump(args)).c_str(),CB(CallDevToolsProtocolMethodCompletedHandler,[](HRESULT hr,LPCWSTR){if(FAILED(hr))toast("Limite de rede indisponível.");}));
}
