// One-time bridge for the signed updater installed before build 10107.
// Only migrate a registered per-user installation of this product.
bool migrateInstall(){
 using namespace updates;
#if defined(__aarch64__) || defined(_M_ARM64)
 return false;
#else
 auto old=registryValue(L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\AlyssonBrowser",L"InstallLocation");
 auto folder=exe.parent_path();
 if(old.empty()||_wcsicmp(folder.c_str(),old.c_str())||!fs::exists(folder/L"Manutencao.exe")||fs::exists(folder/L"AetherMaintenance.exe"))return false;
 if(_wcsicmp(exe.filename().c_str(),L"Alysson.exe")&&_wcsicmp(exe.filename().c_str(),L"Aether.exe"))return false;
 try{
  require(!IsUserAnAdmin());
  auto cfg=readChannel(folder/L"canal.json");pin(cfg);
  auto raw=get(official,"update.json",65536);verify(cfg,raw,get(official,"update.sig",512));
  auto info=J::parse(raw);require(info.at("repo")==official&&info.at("build").get<int>()>=release.at("build").get<int>());
  auto bytes=get(official,"Aether_Setup.exe",64*1024*1024);
  require(hex(digest(bytes))==info.at("sha256").get<string>()&&bytes.starts_with("MZ"));
  auto dir=base/L"Updates";fs::create_directories(dir);
  auto installer=dir/L"AetherMigration.exe";DeleteFileW(installer.c_str());
  require(writeNew(installer,bytes));require(updates::launch(installer,L"/S /UPDATE"));
  return true;
 }catch(...){
  trace("Migration pending. Install Aether Browser from the official channel.");
  MessageBoxW(nullptr,L"Para concluir a migração, execute Aether_Setup.exe na pasta atual. O perfil será preservado.\n\nTo complete migration, run Aether_Setup.exe in the current folder. Your profile will be kept.",brand,MB_ICONINFORMATION);
  return false;
 }
#endif
}
