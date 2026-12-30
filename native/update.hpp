// Included in the browser translation unit. Only local publisher keys are trusted.
#include <bcrypt.h>
#include <winhttp.h>
#include <thread>
namespace updates {
J release, channel, offer;
bool busy = false, installingUpdate = false;
constexpr auto official = "UserMsOficial/Alysson-s-bowser";
#if defined(__aarch64__) || defined(_M_ARM64)
constexpr auto asset = "Aether_ARM64.exe", hashField = "arm64Sha256";
#else
constexpr auto asset = "Aether.exe", hashField = "appSha256";
#endif
struct NoRelease {};
struct Internet {
  HINTERNET h;
  ~Internet() {
    if (h)
      WinHttpCloseHandle(h);
  }
};
void require(bool ok) {
  if (!ok)
    throw runtime_error("update");
}
string get(const string &repo, const string &asset, size_t maxBytes, bool api = false) {
  Internet session{
      WinHttpOpen(L"AetherBrowser", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)};
  require(session.h);
  WinHttpSetTimeouts(session.h, 8000, 8000, 10000, 18000);
  bool metadata = !api && (asset == "canal.json" || asset == "update.json" || asset == "update.sig");
  Internet server{WinHttpConnect(session.h,
                                 metadata ? L"raw.githubusercontent.com"
                                 : api    ? L"api.github.com"
                                          : L"github.com",
                                 INTERNET_DEFAULT_HTTPS_PORT, 0)};
  require(server.h);
  auto path = wide(metadata ? "/" + repo + "/canal/" + asset
                   : api    ? "/repos/" + repo
                            : "/" + repo + "/releases/latest/download/" + asset);
  Internet req{WinHttpOpenRequest(server.h, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                  WINHTTP_DEFAULT_ACCEPT_TYPES,
                                  WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH)};
  require(req.h);
  DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
  require(WinHttpSetOption(req.h, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof policy));
  require(WinHttpSendRequest(req.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0) &&
          WinHttpReceiveResponse(req.h, nullptr));
  DWORD status = 0, n = sizeof status;
  require(WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr,
                              &status, &n, nullptr));
  if (status == 404 && asset == "update.json" && !api)
    throw NoRelease{};
  require(status == 200);
  string out;
  char buf[32768];
  do {
    require(WinHttpReadData(req.h, buf, sizeof buf, &n) && out.size() + n <= maxBytes);
    out.append(buf, n);
  } while (n);
  require(!out.empty());
  return out;
}
string digest(const string &data) {
  BCRYPT_ALG_HANDLE a = nullptr;
  string hash(32, 0);
  require(BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0);
  BCRYPT_HASH_HANDLE h = nullptr;
  auto hr = BCryptCreateHash(a, &h, nullptr, 0, nullptr, 0, 0);
  if (!hr)
    hr = BCryptHashData(h, (PUCHAR)data.data(), (ULONG)data.size(), 0);
  if (!hr)
    hr = BCryptFinishHash(h, (PUCHAR)hash.data(), 32, 0);
  if (h)
    BCryptDestroyHash(h);
  BCryptCloseAlgorithmProvider(a, 0);
  require(hr == 0);
  return hash;
}
string hex(const string &s) {
  string h;
  for (unsigned char c : s) {
    char b[3];
    snprintf(b, sizeof b, "%02x", c);
    h += b;
  }
  return h;
}
string decode(const string &encoded) {
  DWORD sz = 0;
  require(CryptStringToBinaryA(encoded.data(), encoded.size(), CRYPT_STRING_BASE64, nullptr, &sz,
                               nullptr, nullptr));
  string raw(sz, 0);
  require(CryptStringToBinaryA(encoded.data(), encoded.size(), CRYPT_STRING_BASE64, (BYTE *)raw.data(),
                               &sz, nullptr, nullptr));
  raw.resize(sz);
  return raw;
}
void verify(const J &cfg, const string &data, const string &sig) {
  auto blob = decode(cfg.at("key").get<string>()), hash = digest(data);
  require(blob.size() == 411 && sig.size() == 384);
  BCRYPT_ALG_HANDLE a = nullptr;
  BCRYPT_KEY_HANDLE key = nullptr;
  require(BCryptOpenAlgorithmProvider(&a, BCRYPT_RSA_ALGORITHM, nullptr, 0) == 0);
  auto hr =
      BCryptImportKeyPair(a, nullptr, BCRYPT_RSAPUBLIC_BLOB, &key, (PUCHAR)blob.data(), blob.size(), 0);
  if (!hr) {
    BCRYPT_PKCS1_PADDING_INFO pad{BCRYPT_SHA256_ALGORITHM};
    hr = BCryptVerifySignature(key, &pad, (PUCHAR)hash.data(), 32, (PUCHAR)sig.data(), sig.size(),
                               BCRYPT_PAD_PKCS1);
    BCryptDestroyKey(key);
  }
  BCryptCloseAlgorithmProvider(a, 0);
  require(hr == 0);
}
J readChannel(fs::path path) {
  require(fs::file_size(path) < 8192);
  ifstream file(path, ios::binary);
  J cfg = J::parse(file);
  string repo = cfg.at("repo");
  auto slash = repo.find('/');
  require(slash > 0 && slash < repo.size() - 1 && repo.rfind('/') == slash && repo.size() < 150 &&
          repo.find("..") == string::npos && repo.find("/.") == string::npos);
  for (unsigned char c : repo)
    require(isalnum(c) || c == '/' || c == '-' || c == '_' || c == '.');
  auto key = decode(cfg.at("key"));
  require(key.size() == 411 && key.substr(0, 4) == "RSA1");
  return cfg;
}
string verifiedPayload(const J &, const fs::path &);
#include "maintenance.hpp"
constexpr int delaySeconds = 24 * 60 * 60;
bool postponed(int build) {
  long long until = 0, now = time(nullptr);
  int id = 0;
  ifstream file(updateRoot() / L"later.txt");
  return bool(file >> id >> until) && id == build && until > now && until - now <= delaySeconds;
}
int dismissed = 0;
bool deferredOffer(int build) {
  return build > 0 && (build == dismissed || postponed(build));
}
bool shouldPrompt(int build) {
  return build > 0 && !deferredOffer(build) && !priv && !recovery;
}

string lastVerified;
int notified = 0;
void event(string state) {
  if (state == "error" || state == "current" || state == "empty" || state == "later") {
    if (locked) {
      locked = false;
      resize();
    }
  }
  if (state == "available" && offer.is_object() && !locked && shouldPrompt(offer.value("build", 0))) {
    locked = true;
    if (full)
      fullscreen();
    resize();
    if (shell && shell->c)
      shell->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
  }

  if (state == "available" && locked && offer.is_object() && offer.value("build", 0) > notified) {
    notified = offer.value("build", 0);
    if (GetForegroundWindow() != win) {
      FLASHWINFO f{sizeof(f), win, FLASHW_TRAY, 4, 0};
      FlashWindowEx(&f);
    }
  }
  send({{"event", "update"},
        {"required", locked},
        {"state", state},
        {"current", release},
        {"offer", offer},
        {"repo", channel.value("repo", "")}});
}
void later() {
  if (!offer.is_object() || (busy && installingUpdate))
    return;
  dismissed = offer.value("build", 0);
  if (dismissed <= 0)
    return;
  ofstream out(updateRoot() / L"later.txt", ios::trunc);
  out << dismissed << " " << (time(nullptr) + delaySeconds);
  out.close();
  lastVerified.clear();
  event("later");
  if (out)
    dismissed = 0;
  else
    toast(english ? "Postponed for this session." : "Adiada nesta sessão.");
}
void configure() {
  if (busy || priv || recovery)
    return;
  Ptr<IFileOpenDialog> dlg;
  if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))))
    return;
  COMDLG_FILTERSPEC type{L"Canal de distribuição", L"canal.json"};
  dlg->SetFileTypes(1, &type);
  if (FAILED(dlg->Show(win)))
    return;
  Ptr<IShellItem> file;
  PWSTR path = nullptr;
  if (FAILED(dlg->GetResult(&file)) || FAILED(file->GetDisplayName(SIGDN_FILESYSPATH, &path)))
    return;
  fs::path source(path);
  CoTaskMemFree(path);
  try {
    auto next = readChannel(source);
    pin(next);
    require(next.at("repo") == official);
    auto msg = wide("Confiar no editor de " + next.at("repo").get<string>() + "?\n\nChave SHA-256\n" +
                    hex(digest(decode(next.at("key")))) +
                    "\n\nEste canal poderá distribuir programas para seu computador. Confirme a origem "
                    "e a chave com o editor antes de aceitar.");
    if (MessageBox(win, msg.c_str(), brand, MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) != IDYES)
      return;
    ofstream out(updateRoot() / L"canal.json", ios::binary);
    out << dump(next);
    out.close();
    require(bool(out));
    channel = next;
    offer = J();
    event("idle");
    SetTimer(win, 7, 21600000, nullptr);
  } catch (...) {
    toast("O arquivo de canal não pôde ser validado.");
  }
}
// The public release contains only installers. Verify before extraction,
// then recheck the extracted payload before passing it to maintenance.
string verifiedPayload(const J &info, const fs::path &root) {
  bool arm = string(asset) == "Aether_ARM64.exe";
  auto setup = get(official, arm ? "Aether_Setup_ARM64.exe" : "Aether_Setup.exe", 64 * 1024 * 1024);
  require(hex(digest(setup)) == info.at(arm ? "arm64SetupSha256" : "sha256").get<string>());
  fs::create_directories(root);
  require(!(GetFileAttributesW(root.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT));
  auto dir = uniquePath(root);
  require(fs::create_directory(dir));
  struct Cleanup {
    fs::path dir;
    ~Cleanup() {
      error_code ec;
      fs::remove_all(dir, ec);
    }
  } cleanup{dir};
  auto path = dir / L"Setup.exe";
  require(writeNew(path, setup));
  STARTUPINFOW si{sizeof(si)};
  PROCESS_INFORMATION pi{};
  wstring cmd = L"\"" + path.wstring() + L"\" /S /STAGE";
  require(CreateProcessW(path.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si,
                         &pi));
  CloseHandle(pi.hThread);
  auto result = WaitForSingleObject(pi.hProcess, 120000);
  DWORD code = 1;
  GetExitCodeProcess(pi.hProcess, &code);
  CloseHandle(pi.hProcess);
  require(result == WAIT_OBJECT_0 && code == 0);
  auto bytes = readSmall(dir / L"Aether.exe", 64 * 1024 * 1024);
  require(hex(digest(bytes)) == info.at(hashField).get<string>());
  return bytes;
}
void install(string bytes, string meta, string signature) {
  for (auto name : {L"AetherPrivate", L"AetherRecovery", L"AetherGuest"})
    if (FindWindow(name, nullptr)) {
      event("error");
      toast(english ? "Close private and recovery windows first."
                    : "Feche as janelas privadas e de recuperação.");
      return;
    }
  for (auto &j : jobs) {
    COREWEBVIEW2_DOWNLOAD_STATE state{};
    j.op->get_State(&state);
    BOOL resume = FALSE;
    j.op->get_CanResume(&resume);
    if (resume || state == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS) {
      event("available");
      toast(english ? "Wait for downloads to finish." : "Aguarde os downloads.");
      return;
    }
  }
  try {
    if (identities_api::cleaning || exiting) {
      event("error");
      return;
    }
    if (IsUserAnAdmin()) {
      event("error");
      toast(english ? "Restart without administrator rights to update."
                    : "Reabra sem privilégios de administrador.");
      return;
    }
    auto helper = exe.parent_path() / L"AetherMaintenance.exe";
    require(fs::is_regular_file(helper));
    auto folder = updateRoot() / L"Updates";
    fs::create_directories(folder);
    auto stage = [&](wstring name, const string &content) {
      auto path = folder / name;
      DeleteFileW(path.c_str());
      require(writeNew(path, content));
    };
    stage(L"Aether.exe", bytes);
    stage(L"update.json", meta);
    stage(L"update.sig", signature);
    require(launch(helper, L"--apply " + to_wstring(offer.at("build").get<int>()) + L" " +
                               to_wstring(GetCurrentProcessId())));
    trace("Reiniciando para aplicar atualizacao");
    SendMessageW(win, WM_CLOSE, 0, 0);
  } catch (...) {
    trace("Falha ao preparar arquivos de atualizacao");
    event("error");
  }
}
void check(bool download = false, bool silent = false) {
  if (priv || recovery || channel.empty())
    return;
  if (busy) {
    if (!silent)
      toast(english ? "Check in progress. Try again shortly."
                    : "Verificação em andamento. Tente novamente em instantes.");
    return;
  }
  if (download && offer.empty())
    return;
  if (download) {
    if (identities_api::cleaning) {
      toast(english ? "Wait for cleanup." : "Aguarde a limpeza.");
      return;
    }
    for (auto &j : jobs) {
      COREWEBVIEW2_DOWNLOAD_STATE state{};
      BOOL resume = FALSE;
      j.op->get_State(&state);
      j.op->get_CanResume(&resume);
      if (resume || state == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS) {
        event("transfers");
        toast(english ? "Finish or cancel pending downloads first."
                      : "Conclua ou cancele os downloads.");
        return;
      }
    }
  }
  installingUpdate = download;
  busy = true;
  if (!silent)
    event(download ? "downloading" : "checking");
  auto cfg = channel;
  auto prior = offer;
  int current = release.at("build");
  thread([cfg, prior, current, download, silent, cached = lastVerified] {
    try {
      string repo = cfg.at("repo");
      auto data = get(repo, "update.json", 65536);
      if (silent && data == cached && !prior.is_object()) {
        defer([] { busy = false; });
        return;
      }
      auto trusted = cfg;
      if (!trusted.contains("key")) {
        require(repo == official);
        auto identity = J::parse(get(repo, "", 131072, true));
        require(identity.at("id") == 1517386239 && identity.at("owner").at("id") == 72470411 &&
                identity.at("full_name") == repo);
        trusted = J::parse(get(repo, "canal.json", 8192));
        require(trusted.at("repo") == repo);
      }
      auto signature = get(repo, "update.sig", 512);
      pin(trusted);
      verify(trusted, data, signature);
      auto info = J::parse(data);
      require(info.at("repo") == repo && info.at("build").is_number_integer() &&
              info.at("version").is_string() && info.at("notes").is_array());
      string bytes;
      if (download) {
        require(info.at("build").get<int>() > current &&
                info.at("build").get<int>() >= prior.at("build").get<int>());
        bytes = verifiedPayload(info, updateRoot() / L"Updates");
        require(hex(digest(bytes)) == info.at(hashField).get<string>());
      }
      defer([trusted, info, current, download, bytes = move(bytes), data = move(data),
             signature = move(signature)]() mutable {
        busy = false;
        if (!channel.contains("key")) {
          ofstream out(updateRoot() / L"canal.json", ios::binary);
          out << dump(trusted);
          out.close();
          if (!out) {
            event("error");
            return;
          }
          channel = trusted;
        }
        if (download) {
          offer = info;
          lastVerified.clear();
          install(move(bytes), move(data), move(signature));
          return;
        }
        lastVerified = data;
        if (info.at("build").get<int>() > current) {
          J record = {{"meta", data}, {"sig", J::array()}};
          for (unsigned char c : signature)
            record["sig"].push_back(int(c));
          writeJson(updateRoot() / L"pending-update.json", record);
          offer = info;
          event("available");
        } else {
          locked = false;
          DeleteFileW((updateRoot() / L"pending-update.json").c_str());
          offer = J();
          event("current");
        }
      });
    } catch (NoRelease &) {
      defer([silent] {
        busy = false;
        if (!silent) {
          lastVerified.clear();
          offer = J();
          event("empty");
        }
      });
    } catch (...) {
      defer([silent, download] {
        busy = false;
        if (!silent) {
          lastVerified.clear();
          if (download && offer.is_object())
            later();
          event("error");
        }
        trace("Falha de rede ou assinatura da atualizacao");
      });
    }
  }).detach();
}
void loadChannel() {
  channel = {{"repo", official}};
  for (auto path : {exe.parent_path() / L"canal.json", updateRoot() / L"canal.json"}) {
    if (!fs::exists(path))
      continue;
    try {
      auto local = readChannel(path);
      pin(local);
      require(local.at("repo") == official);
      channel = local;
      break;
    } catch (...) {
      trace("Canal local ignorado. A chave nao corresponde ao aplicativo.");
    }
  }
}
void init() {
  release = J::parse(resource(102));
  loadChannel();
}
bool knownUpdate() {
  try {
    auto file = updateRoot() / L"pending-update.json";
    if (!fs::exists(file))
      return false;
    auto record = J::parse(readSmall(file, 512 * 1024));
    string meta = record.at("meta"), sig;
    for (auto &b : record.at("sig"))
      sig += char(b.get<int>());
    pin(channel);
    verify(channel, meta, sig);
    auto info = J::parse(meta);
    if (info.at("repo") == official && info.at("build").get<int>() > release.at("build").get<int>()) {
      offer = info;
      return !deferredOffer(info.at("build").get<int>());
    }
    DeleteFileW(file.c_str());
  } catch (...) {
    trace("Aviso de atualização inválido.");
  }
  return false;
}
void ready() {
  if (priv || recovery)
    return;
  int last = 0;
  ifstream prev(updateRoot() / L"build.txt");
  prev >> last;
  prev.close();
  int n = release.at("build");
  event(last > 0 && last < n ? "changed" : "idle");
  ofstream(updateRoot() / L"build.txt") << n;
  if (knownUpdate())
    event("available");
  else if (offer.is_object())
    event("later");
  if (!channel.empty()) {
    SetTimer(win, 7, 21600000, nullptr);
    check(false, true);
  }
}
} // namespace updates
