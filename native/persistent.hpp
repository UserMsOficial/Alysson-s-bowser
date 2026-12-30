// Explicit public downloads only. Keep WebView2 authenticated and blocked downloads separate.
namespace background {
Ptr<IBackgroundCopyManager> manager;
J pending=J::object();
bool connect(){
 return manager||SUCCEEDED(CoCreateInstance(CLSID_BackgroundCopyManager,nullptr,CLSCTX_LOCAL_SERVER,IID_IBackgroundCopyManager,&manager));
}
bool eligible(const string& url){
 return url.starts_with("https://")&&!domain(url).empty()&&url.size()<2000&&url.find_first_of("@?#\\\n\r\t ")==string::npos;
}
void savePending(){saveRecords(base/L"background.json",pending);}
void load(){
 if(priv||recovery)return;
 auto j=loadRecords(base/L"background.json");
 if(j.is_object()&&!j.empty()){pending=move(j);SetTimer(win,12,3000,nullptr);}
}
Ptr<IBackgroundCopyJob> findJob(string key){
 GUID id{};Ptr<IBackgroundCopyJob> job;
 if(FAILED(CLSIDFromString(wide(key).c_str(),&id))||!connect()||FAILED(manager->GetJob(id,&job)))return {};
 LPWSTR name=nullptr;if(FAILED(job->GetDisplayName(&name))||take(name)!="Aether Browser · HTTPS")return {};
 return job;
}
void poll(){
 J rows=J::array();vector<string> remove;
 if(!pending.empty()&&!connect()){toast("Serviço de transferência do Windows indisponível.");KillTimer(win,12);return;}
 for(auto& [key,item]:pending.items()){
  auto job=findJob(key);BG_JOB_STATE state{};BG_JOB_PROGRESS p{};
  if(!item.is_object()||!job||FAILED(job->GetState(&state))){remove.push_back(key);continue;}
  job->GetProgress(&p);
  auto url=item.value("url","");fs::path dest=wide(item.value("path",""));
  if(state==BG_JOB_STATE_TRANSFERRED){
   // Only finalize the original single file, then apply Windows Attachment Services.
   Ptr<IEnumBackgroundCopyFiles> files;Ptr<IBackgroundCopyFile> file;LPWSTR from=nullptr,to=nullptr;ULONG n=0;
   if(!eligible(url)||FAILED(job->EnumFiles(&files))||files->Next(1,&file,&n)!=S_OK||!file||
    FAILED(file->GetRemoteName(&from))||take(from)!=url||FAILED(file->GetLocalName(&to))||take(to)!=utf(dest.wstring())||fs::exists(dest)){
     job->Cancel();remove.push_back(key);toast("Destino alterado ou já existente. Transferência cancelada.");continue;
   }
   if(FAILED(job->Complete()))continue;
   Ptr<IAttachmentExecute> scan;
   bool ok=SUCCEEDED(CoCreateInstance(CLSID_AttachmentServices,nullptr,CLSCTX_INPROC_SERVER,IID_IAttachmentExecute,&scan))&&
    SUCCEEDED(scan->SetSource(wide(url).c_str()))&&SUCCEEDED(scan->SetLocalPath(dest.c_str()))&&scan->Save()==S_OK;
   if(!ok){DeleteFileW(dest.c_str());toast("Arquivo recusado pela verificação do Windows.");}
   else{
    previous.push_back({{"id",-1-(int)previous.size()},{"path",utf(dest.wstring())},{"date",stamp()},{"url",url},{"state","Concluído"},{"n",p.BytesTransferred},{"total",p.BytesTransferred}});
    notifyFile();persistTransfers();downloads();toast("Transferência em segundo plano concluída.");
   }
   remove.push_back(key);continue;
  }
  if(state==BG_JOB_STATE_CANCELLED||state==BG_JOB_STATE_ACKNOWLEDGED){remove.push_back(key);continue;}
  string label=state==BG_JOB_STATE_ERROR?"Falhou · verifique o link e o suporte à retomada":state==BG_JOB_STATE_TRANSIENT_ERROR?"Aguardando rede":state==BG_JOB_STATE_SUSPENDED?"Pausado":"Em segundo plano";
  rows.push_back({{"key",key},{"name",utf(dest.filename().wstring())},{"bytes",p.BytesTransferred},{"state",label}});
 }
 for(auto&k:remove)pending.erase(k);
 if(!remove.empty())savePending();
 if(pending.empty())KillTimer(win,12);
 send({{"event","background"},{"items",rows}});
}
void start(string url){
 if(!eligible(url)||!connect())return toast("Use um link HTTPS direto, público e sem parâmetros. É necessário o serviço BITS.");
 auto name=wide(url.substr(url.rfind('/')+1));
 if(name.size()>160||name.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_- .")!=wstring::npos)return toast("Nome de arquivo incompatível.");
 auto suffix=fs::path(name).extension().wstring();
 if(suffix!=L".mp4"&&suffix!=L".pdf"&&suffix!=L".mp3"&&suffix!=L".zip")return toast("Use um link direto para PDF, ZIP, MP3 ou MP4.");
 PWSTR dir=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_Downloads,0,nullptr,&dir)))return;
 fs::path suggested=fs::path(dir)/name,dest;CoTaskMemFree(dir);
 if(FAILED(chooseFile(suggested,dest)))return;
 if(!dest.is_absolute()||dest.wstring().starts_with(L"\\\\")||dest.extension()!=suffix||fs::exists(dest))return toast("Escolha um novo arquivo local com a mesma extensão.");
 GUID id{};Ptr<IBackgroundCopyJob> job;
 if(FAILED(manager->CreateJob(L"Aether Browser · HTTPS",BG_JOB_TYPE_DOWNLOAD,&id,&job)))return toast("Não foi possível criar a transferência.");
 wchar_t key[50]{};StringFromGUID2(id,key,50);
 if(FAILED(job->AddFile(wide(url).c_str(),dest.c_str()))||FAILED(job->Resume())){job->Cancel();return toast("O serviço de transferência recusou o pedido.");}
 pending[utf(key)]={{"url",url},{"path",utf(dest.wstring())}};
 if(!saveRecords(base/L"background.json",pending)){
  job->Cancel();pending.erase(utf(key));return toast("Não foi possível salvar a transferência.");
 }SetTimer(win,12,3000,nullptr);poll();
}
void control(J m){
 if(priv||recovery)return;
 auto key=m.value("key",""),action=m.value("action","");
 if(action=="new")return start(m.value("url",""));
 if(pending.contains(key))if(auto job=findJob(key)){
  if(action=="cancel")job->Cancel();if(action=="pause")job->Suspend();if(action=="resume")job->Resume();
 }
 poll();
}
}
