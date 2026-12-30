// User profiles are selected before any WebView or extension is created.
// Only the main process opens the catalog. Site identities remain nested inside it.
namespace accounts {
J book;
string activeId;
wstring restart;
bool prompting = false;
fs::path home() {
  return sharedRoot / L"Accounts";
}
void ensure(bool ok) {
  if (!ok)
    throw runtime_error("Accounts");
}
bool validId(const string &s) {
  return s == "default" || (s.size() == 32 && s.find_first_not_of("0123456789abcdef") == string::npos);
}
fs::path directory(const string &id) {
  ensure(validId(id));
  return id == "default" ? sharedRoot : home() / wide(id);
}
void safeDir(const fs::path &path, bool create) {
  if (create)
    fs::create_directories(path);
  ensure(fs::is_directory(path) && !(GetFileAttributesW(path.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT));
}
string randomId() {
  string bytes(16, 0);
  ensure(!BCryptGenRandom(nullptr, (BYTE *)bytes.data(), 16, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
  return updates::hex(bytes);
}
// A single DPAPI-protected document. SQLite commits it atomically and never sees plaintext.
struct Catalog {
  HMODULE dll = LoadLibraryExW(L"winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  void *db = nullptr, *stmt = nullptr;
  Catalog() = default;
  Catalog(const Catalog &) = delete;
  template <class F> F symbol(const char *name) {
    ensure(dll != nullptr);
    auto f = reinterpret_cast<F>(GetProcAddress(dll, name));
    ensure(f != nullptr);
    return f;
  }
  ~Catalog() {
    if (stmt)
      finalize(stmt);
    if (db)
      closeDb(db);
    if (dll)
      FreeLibrary(dll);
  }
  int (*closeDb)(void *) = symbol<int (*)(void *)>("sqlite3_close");
  int (*finalize)(void *) = symbol<int (*)(void *)>("sqlite3_finalize");
  void open(bool create) {
    safeDir(home(), create);
    auto p = home() / L"accounts.db";
    if (fs::exists(p))
      ensure(fs::is_regular_file(p) && !(GetFileAttributesW(p.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT));
    auto fn = symbol<int (*)(const char *, void **, int, const char *)>("sqlite3_open_v2");
    ensure(fn(utf(p.wstring()).c_str(), &db, create ? 6 : 2, nullptr) == 0);
    exec("PRAGMA trusted_schema=OFF; PRAGMA synchronous=FULL;");
    if (create)
      exec("CREATE TABLE IF NOT EXISTS catalog(id INTEGER PRIMARY KEY, data BLOB NOT NULL)");
  }
  void exec(const string &s) {
    auto fn =
        symbol<int (*)(void *, const char *, int (*)(void *, int, char **, char **), void *, char **)>(
            "sqlite3_exec");
    ensure(fn(db, s.c_str(), nullptr, nullptr, nullptr) == 0);
  }
  J read() {
    auto prepare =
        symbol<int (*)(void *, const char *, int, void **, const char **)>("sqlite3_prepare_v2");
    ensure(prepare(db, "SELECT data FROM catalog WHERE id=1", -1, &stmt, nullptr) == 0);
    ensure(symbol<int (*)(void *)>("sqlite3_step")(stmt) == 100);
    int size = symbol<int (*)(void *, int)>("sqlite3_column_bytes")(stmt, 0);
    ensure(size > 0 && size <= PROFILE_LIMIT + 4096);
    auto bytes = symbol<const void *(*)(void *, int)>("sqlite3_column_blob")(stmt, 0);
    DATA_BLOB in{DWORD(size), (BYTE *)bytes}, out{};
    ensure(bytes &&
           CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out));
    auto value = J::parse(out.pbData, out.pbData + out.cbData, nullptr, false);
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    ensure(value.is_object() && value.at("v") == 1 && value.at("profiles").is_object() &&
           value.at("profiles").contains("default"));
    return value;
  }
  void write(const J &value) {
    auto raw = dump(value);
    portability::Wipe<string> clear{raw};
    ensure(raw.size() <= PROFILE_LIMIT);
    DATA_BLOB in{DWORD(raw.size()), (BYTE *)raw.data()}, out{};
    ensure(CryptProtectData(&in, L"Aether Accounts", nullptr, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &out));
    auto hex = updates::hex(string((char *)out.pbData, out.cbData));
    LocalFree(out.pbData);
    exec("INSERT OR REPLACE INTO catalog(id,data) VALUES(1,X'" + hex + "')");
  }
};
void commit(J next) {
  Catalog c;
  c.open(false);
  c.write(next);
  book = move(next);
}
string verifier(const wstring &password, const string &salt) {
  BCRYPT_ALG_HANDLE alg = nullptr;
  ensure(
      !BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG));
  string hash(32, 0);
  portability::Wipe<string> clear{hash};
  auto hr =
      BCryptDeriveKeyPBKDF2(alg, (BYTE *)password.data(), ULONG(password.size() * sizeof(wchar_t)),
                            (BYTE *)salt.data(), ULONG(salt.size()), 600000, (BYTE *)hash.data(), 32, 0);
  BCryptCloseAlgorithmProvider(alg, 0);
  ensure(!hr);
  return updates::hex(hash);
}
bool matches(const J &item, const wstring &value) {
  if (!item.contains("salt"))
    return true;
  auto hash = verifier(value, item.at("salt"));
  const auto &expected = item.at("check").get_ref<const string &>();
  if (hash.size() != expected.size())
    return false;
  unsigned diff = 0;
  for (size_t i = 0; i < hash.size(); i++)
    diff |= hash[i] ^ expected[i];
  return diff == 0;
}
struct Prompt {
  string id;
  bool setup = false, picker = false;
  vector<string> ids;
  string salt, check;
};
INT_PTR CALLBACK prompt(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  auto *p = (Prompt *)GetWindowLongPtrW(h, DWLP_USER);
  try {
    if (msg == WM_INITDIALOG) {
      p = (Prompt *)lp;
      SetWindowLongPtrW(h, DWLP_USER, lp);
      SetDlgItemTextW(h, 310, english ? L"Local account" : L"Conta local");
      SetDlgItemTextW(h, 312,
                      p->setup ? (english ? L"New password (at least 8 characters)"
                                          : L"Nova senha (mínimo de 8 caracteres)")
                               : (english ? L"Account password" : L"Senha da conta"));
      SetDlgItemTextW(h, 314, p->setup ? (english ? L"Confirm password" : L"Repita a senha") : L"");
      SetDlgItemTextW(h, IDOK,
                      p->setup ? (english ? L"Save" : L"Salvar") : (english ? L"Open" : L"Abrir"));
      SetDlgItemTextW(h, IDCANCEL, english ? L"Cancel" : L"Cancelar");
      for (int k : {313, 315})
        SendDlgItemMessageW(h, k, EM_SETLIMITTEXT, 128, 0);
      ShowWindow(GetDlgItem(h, 315), p->setup ? SW_SHOW : SW_HIDE);
      for (auto &[id, entry] : book.at("profiles").items()) {
        if (!p->picker && id != p->id)
          continue;
        auto label = wide(entry.at("name").get<string>());
        auto idx = SendDlgItemMessageW(h, 311, CB_ADDSTRING, 0, (LPARAM)label.c_str());
        ensure(idx == LRESULT(p->ids.size()));
        p->ids.push_back(id);
        if (id == p->id)
          SendDlgItemMessageW(h, 311, CB_SETCURSEL, idx, 0);
      }
      EnableWindow(GetDlgItem(h, 311), p->picker);
      SetFocus(GetDlgItem(h, 313));
      return FALSE;
    }
    if (msg == WM_CLOSE || (msg == WM_COMMAND && LOWORD(wp) == IDCANCEL)) {
      EndDialog(h, IDCANCEL);
      return TRUE;
    }
    if (msg != WM_COMMAND || !p)
      return FALSE;
    if (LOWORD(wp) == 311 && HIWORD(wp) == CBN_SELCHANGE) {
      auto i = SendDlgItemMessageW(h, 311, CB_GETCURSEL, 0, 0);
      p->id = p->ids.at(i);
      SetDlgItemTextW(h, 313, L"");
      EnableWindow(GetDlgItem(h, 313), book.at("profiles").at(p->id).contains("salt"));
      return TRUE;
    }
    if (LOWORD(wp) != IDOK)
      return FALSE;
    auto read = [&](int id) {
      wstring value(129, L'\0');
      value.resize(GetDlgItemTextW(h, id, value.data(), 129));
      SetDlgItemTextW(h, id, L"");
      return value;
    };
    auto first = read(313), second = read(315);
    portability::Wipe<wstring> a{first}, b{second};
    if (p->setup) {
      if (first.size() < 8 || first != second) {
        MessageBoxW(h,
                    english ? L"Use at least 8 characters and repeat the same password."
                            : L"Use ao menos 8 caracteres e repita a mesma senha.",
                    brand, MB_ICONWARNING);
        return TRUE;
      }
      p->salt = randomId();
      p->check = verifier(first, p->salt);
    } else if (!matches(book.at("profiles").at(p->id), first)) {
      SetDlgItemTextW(h, 314, english ? L"Incorrect password." : L"Senha incorreta.");
      SetFocus(GetDlgItem(h, 313));
      return TRUE;
    }
    EndDialog(h, IDOK);
    return TRUE;
  } catch (...) {
    EndDialog(h, IDCANCEL);
    return TRUE;
  }
}
bool ask(Prompt &p) {
  if (prompting)
    return false;
  prompting = true;
  auto r = DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(301), win, prompt, (LPARAM)&p);
  prompting = false;
  if (r == -1)
    throw runtime_error("dialog");
  return r == IDOK;
}
bool start(const wstring &arg) {
  try {
    bool fresh = !fs::exists(home() / L"accounts.db");
    {
      Catalog c;
      c.open(fresh);
      if (fresh) {
        J initial = {
            {"v", 1},
            {"active", "default"},
            {"profiles",
             {{"default", {{"name", english ? "Main" : "Principal"}, {"color", 0}, {"photo", ""}}}}}};
        c.write(initial);
      }
      book = c.read();
    }
    activeId = book.at("active");
    if (arg.starts_with(L"--account "))
      activeId = utf(arg.substr(10));
    ensure(validId(activeId));
    if (book.at("profiles").at(activeId).contains("salt")) {
      Prompt box{activeId, false, true};
      if (!ask(box))
        return false;
      activeId = box.id;
    }
    auto dir = directory(activeId);
    safeDir(dir, false);
    if (book.at("active") != activeId) {
      auto copy = book;
      copy["active"] = activeId;
      commit(move(copy));
    }
    base = dir;
    return true;
  } catch (...) {
    MessageBoxW(nullptr,
                english ? L"Cannot open local accounts. Check your profile folder."
                        : L"Não foi possível abrir as contas locais. Confira a pasta do perfil.",
                brand, MB_ICONERROR);
    return false;
  }
}
J summary() {
  if (priv || recovery || book.empty())
    return nullptr;
  J list = J::array();
  for (auto &[id, item] : book.at("profiles").items())
    list.push_back({{"id", id},
                    {"name", item.at("name")},
                    {"color", item.at("color")},
                    {"photo", item.at("photo")},
                    {"protected", item.contains("salt")}});
  return {{"active", activeId}, {"items", list}};
}
void publish() {
  send({{"event", "accounts"}, {"accounts", summary()}});
}
void request(const J &msg) {
  if (priv || recovery || prompting || !restart.empty() || locked || exiting || closing || !painted)
    return;
  try {
    auto op = msg.at("op").get<string>();
    if (op == "switch" || op == "lock" || op == "guest") {
      string id = op == "switch" ? msg.at("target").get<string>() : activeId;
      ensure(validId(id) && book.at("profiles").contains(id));
      if (op == "lock")
        ensure(book.at("profiles").at(id).contains("salt"));
      if (identities_api::cleaning || updates::busy || readOnlyProfile) {
        toast(english ? "Wait or check your profile." : "Aguarde ou confira o perfil.");
        return;
      }
      for (auto &job : jobs) {
        COREWEBVIEW2_DOWNLOAD_STATE st{};
        if (FAILED(job.op->get_State(&st)) || st == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS) {
          toast(english ? "Finish active downloads first." : "Conclua os downloads antes de trocar.");
          return;
        }
      }
      save();
      if (validState(saved) && snapshot != dump(saved)) {
        toast(english ? "Could not save this account." : "Não foi possível salvar a conta.");
        return;
      }
      restart = op == "guest" ? L"--guest" : L"--account " + wide(id);
      SendMessageW(win, WM_CLOSE, 0, 0);
      if (!exiting)
        restart.clear();
      return;
    }
    J next = book;
    auto &profiles = next.at("profiles");
    if (op == "edit" || op == "create") {
      auto name = msg.at("name").get<string>(), photo = msg.value("photo", "");
      int color = msg.at("color");
      auto label = wide(name);
      ensure(!label.empty() && label.size() <= 32 &&
             label.find_first_not_of(L" \t\r\n") != wstring::npos && color >= 0 && color < 6);
      for (auto ch : label)
        ensure(ch >= 32 && !(ch >= 0x202a && ch <= 0x202e) && !(ch >= 0x2066 && ch <= 0x2069));
      for (auto &[k, row] : profiles.items())
        if ((op == "create" || k != activeId) &&
            !_wcsicmp(wide(row.at("name")).c_str(), label.c_str())) {
          toast(english ? "Name already in use." : "Esse nome já está em uso.");
          return;
        }
      ensure(
          photo.empty() ||
          (photo.size() <= 24576 && photo.starts_with("data:image/jpeg;base64,/9j/") &&
           photo.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+/=",
                                   23) == string::npos));
      auto id = op == "create" ? randomId() : activeId;
      if (op == "create") {
        ensure(!profiles.contains(id) && fs::create_directory(directory(id)));
        safeDir(directory(id), false);
      }
      auto &item = profiles[id];
      item["name"] = name;
      item["photo"] = photo;
      item["color"] = color;
    } else if (op == "password" || op == "removePassword") {
      auto &item = profiles.at(activeId);
      if (item.contains("salt")) {
        Prompt old{activeId};
        if (!ask(old))
          return;
      }
      if (op == "password") {
        Prompt box{activeId, true};
        if (!ask(box))
          return;
        item["salt"] = box.salt;
        item["check"] = box.check;
      } else {
        item.erase("salt");
        item.erase("check");
      }
    } else
      return;
    commit(move(next));
    publish();
  } catch (...) {
    toast(english ? "Cannot save this account." : "Não foi possível salvar a conta.");
  }
}
} // namespace accounts
