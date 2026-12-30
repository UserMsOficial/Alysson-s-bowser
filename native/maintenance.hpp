// Compiled into the browser and the installed maintenance copy. No WebView is
// created by the helper. Its target is always its own sibling Aether.exe.
constexpr auto keyPin = "957959044c1ff6c8e3fe88dd7570f5c04823f510c540ba9c4e57de9c1db77560";
void pin(const J &cfg) {
  require(cfg.at("repo") == official && hex(digest(decode(cfg.at("key")))) == keyPin);
}
string readSmall(const fs::path &p, size_t limit) {
  auto n = fs::file_size(p);
  require(n && n <= limit);
  ifstream in(p, ios::binary);
  string s(n, 0);
  require(bool(in.read(s.data(), n)));
  return s;
}
struct TempFile {
  fs::path path;
  ~TempFile() {
    if (!path.empty())
      DeleteFileW(path.c_str());
  }
};
fs::path uniquePath(const fs::path &dir) {
  string random(16, 0);
  require(!BCryptGenRandom(nullptr, (PUCHAR)random.data(), 16, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
  return dir / wide("aether-" + hex(random) + ".tmp");
}
bool writeNew(const fs::path &path, const string &bytes) {
  HANDLE h =
      CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) {
    if (GetLastError() == ERROR_ACCESS_DENIED)
      return false;
    require(false);
  }
  DWORD n = 0;
  bool ok = WriteFile(h, bytes.data(), DWORD(bytes.size()), &n, nullptr) && n == bytes.size() &&
            FlushFileBuffers(h);
  CloseHandle(h);
  if (!ok)
    DeleteFileW(path.c_str());
  require(ok);
  return true;
}
bool launch(const fs::path &path, wstring args = L"") {
  STARTUPINFOW si{sizeof(si)};
  PROCESS_INFORMATION pi{};
  auto cmd = L"\"" + path.wstring() + L"\" " + args;
  if (!CreateProcessW(path.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                      path.parent_path().c_str(), &si, &pi))
    return false;
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return true;
}
bool protectedLocation(const fs::path &dir) {
  PWSTR p = nullptr;
  if (FAILED(SHGetKnownFolderPath(FOLDERID_ProgramFiles, 0, nullptr, &p)))
    return false;
  fs::path allowed = fs::path(p) / L"Alysson Browser";
  CoTaskMemFree(p);
  auto attr = GetFileAttributesW(dir.c_str());
  return (!_wcsicmp(allowed.c_str(), dir.c_str()) ||
          !_wcsicmp((allowed.parent_path() / L"Aether Browser").c_str(), dir.c_str())) &&
         attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_REPARSE_POINT);
}
bool elevate(const fs::path &helper, int build) {
  if (!protectedLocation(helper.parent_path()))
    return false;
  auto arg = L"--protected " + to_wstring(build);
  SHELLEXECUTEINFOW x{sizeof(x)};
  x.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
  x.lpVerb = L"runas";
  x.lpFile = helper.c_str();
  x.lpParameters = arg.c_str();
  x.nShow = SW_SHOWNORMAL;
  if (!ShellExecuteExW(&x) || !x.hProcess)
    return false;
  DWORD code = 1;
  WaitForSingleObject(x.hProcess, INFINITE);
  GetExitCodeProcess(x.hProcess, &code);
  CloseHandle(x.hProcess);
  return code == 0;
}
bool replaceApp(const fs::path &target, const string &bytes, const string &hash, TempFile &backup) {
  auto dir = target.parent_path();
  require(fs::is_regular_file(target) &&
          !(GetFileAttributesW(target.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT));
  TempFile next;
  auto temp = uniquePath(dir);
  bool denied = !writeNew(temp, bytes);
  if (!denied) {
    next.path = temp;
    require(hex(digest(readSmall(temp, 64 * 1024 * 1024))) == hash);
    auto old = uniquePath(dir);
    require(CopyFileW(target.c_str(), old.c_str(), TRUE));
    backup.path = old;
    if (!MoveFileExW(temp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
      require(GetLastError() == ERROR_ACCESS_DENIED);
      denied = true;
    } else
      next.path.clear();
  }
  return !denied;
}
// Only the signed setup is public. Elevated staging stays inside Program Files.
string payloadForMaintenance(const J &info, bool elevated, const fs::path &dir, const fs::path &cache,
                             function<string(const J &, const fs::path &)> extract = verifiedPayload) {
  auto bytes = elevated ? extract(info, dir) : readSmall(cache / L"Aether.exe", 64 * 1024 * 1024);
  require(bytes.starts_with("MZ") && hex(digest(bytes)) == info.at(hashField).get<string>());
  return bytes;
}
int maintain(const wstring &args, bool admin) {
  wchar_t path[32768]{};
  GetModuleFileNameW(nullptr, path, 32768);
  fs::path helper(path), dir = helper.parent_path(), target = dir / L"Aether.exe";

  if (_wcsicmp(helper.filename().c_str(), L"AetherMaintenance.exe"))
    return 1;
  bool restart = false;
  fs::path cache;
  try {
    wistringstream input(args);
    wstring mode;
    int build = 0;
    DWORD pid = 0;
    input >> mode >> build;
    require(build > 0);
    if (admin) {
      require(IsUserAnAdmin() && protectedLocation(dir));
      auto embedded = J::parse(resource(102));
      require(build > embedded.at("build").get<int>());
    } else {
      input >> pid;
      require(pid && pid != GetCurrentProcessId() && !IsUserAnAdmin());
      HANDLE parent = OpenProcess(SYNCHRONIZE, FALSE, pid);
      if (parent) {
        auto wait = WaitForSingleObject(parent, 60000);
        CloseHandle(parent);
        require(wait == WAIT_OBJECT_0);
      } else
        require(GetLastError() == ERROR_INVALID_PARAMETER);
      restart = true;
      PWSTR local = nullptr;
      require(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)));
      cache = dataRoot(local) / L"Updates";
      CoTaskMemFree(local);
    }
    // Elevated maintenance never takes a target, file or URL from the caller.
    auto load = [&](string name, size_t cap) {
      return admin ? get(official, name, cap) : readSmall(cache / wide(name), cap);
    };
    auto cfg = readChannel(dir / L"canal.json");
    pin(cfg);
    auto meta = load("update.json", 65536);
    verify(cfg, meta, load("update.sig", 512));
    auto info = J::parse(meta);
    require(info.at("repo") == official && info.at("build") == build);
    auto bytes = payloadForMaintenance(info, admin, dir, cache);
    string hash = info.at(hashField);
    require(bytes.starts_with("MZ") && hex(digest(bytes)) == hash);
    TempFile backup;
    bool denied = !replaceApp(target, bytes, hash, backup);
    if (denied)
      require(!admin && elevate(helper, build));
    if (!admin) {
      if (!launch(target)) {
        if (!denied && !backup.path.empty())
          MoveFileExW(backup.path.c_str(), target.c_str(),
                      MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        backup.path.clear(); // preserve the previous binary if restoration failed
        require(false);
      }
      for (auto f : {L"Aether.exe", L"update.json", L"update.sig"})
        DeleteFileW((cache / f).c_str());
    }
    return 0;
  } catch (...) {
    if (!admin) {
      MessageBoxW(nullptr,
                  L"Não foi possível concluir a atualização. Confira a conexão, o espaço livre e a "
                  L"permissão da pasta do navegador.",
                  brand, MB_ICONWARNING);
      if (restart)
        launch(target);
    }
    return 1;
  }
}
