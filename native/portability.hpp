// The shell can request these actions. It never receives a password, file path or CSV contents.
namespace portability {
fs::path choose(bool save,bool backup=false) {
  Ptr<IFileDialog> dlg;
  if (FAILED(CoCreateInstance(save ? CLSID_FileSaveDialog : CLSID_FileOpenDialog, nullptr,
                              CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))))
    return {};
  COMDLG_FILTERSPEC spec =
      backup?COMDLG_FILTERSPEC{L"Aether Backup",L"*.aether"}:save ? COMDLG_FILTERSPEC{L"HTML", L"*.html"} : COMDLG_FILTERSPEC{L"CSV UTF-8", L"*.csv"};
  DWORD flags = 0;
  dlg->GetOptions(&flags);
  dlg->SetOptions(flags | FOS_FORCEFILESYSTEM | FOS_DONTADDTORECENT | FOS_NOCHANGEDIR |
                  FOS_PATHMUSTEXIST | FOS_NODEREFERENCELINKS |
                  (save ? FOS_OVERWRITEPROMPT : FOS_FILEMUSTEXIST));
  dlg->SetFileTypes(1, &spec);
  dlg->SetDefaultExtension(backup?L"aether":save ? L"html" : L"csv");
  if (save)
    dlg->SetFileName(backup?L"Aether.aether":L"Aether-Bookmarks.html");
  if (FAILED(dlg->Show(win)))
    return {};
  Ptr<IShellItem> item;
  PWSTR path = nullptr;
  if (FAILED(dlg->GetResult(&item)) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
    return {};
  fs::path result(path);
  CoTaskMemFree(path);
  auto raw = result.wstring();
  if (!result.is_absolute() || raw.starts_with(L"\\\\") || raw.find(L':', 2) != wstring::npos ||
      _wcsicmp(result.extension().c_str(), backup?L".aether":save ? L".html" : L".csv") ||
      GetDriveTypeW(result.root_path().c_str()) != DRIVE_FIXED) {
    toast(english ? "Choose a local file." : "Escolha um arquivo local.");
    return {};
  }
  return result;
}
void backup(bool writing,string bytes){
 if(priv||recovery)return;
 try{
  auto path=choose(writing,true);
  if(path.empty())return;
  constexpr size_t limit=24*1024*1024;
  if(!writing)bytes=updates::readSmall(path,limit);
  updates::require(bytes.size()>70&&bytes.size()<=limit&&bytes.starts_with("AETHER1.")&&
   bytes.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+/=",8)==string::npos);
  if(!writing){send({{"event","backup"},{"data",move(bytes)}});return;}
  auto tmp=updates::uniquePath(path.parent_path());
  updates::require(updates::writeNew(tmp,bytes));
  updates::TempFile cleanup{tmp};
  updates::require(MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0);
  cleanup.path.clear();toast(english?"Backup saved.":"Backup salvo.");
 }catch(...){toast(english?"Check the backup file.":"Confira o arquivo de backup.");}
}
string escape(string_view s) {
  string out;
  for (unsigned char c : s)
    switch (c) {
    case '&':
      out += "&amp;";
      break;
    case '<':
      out += "&lt;";
      break;
    case '>':
      out += "&gt;";
      break;
    case '"':
      out += "&quot;";
      break;
    case 39:
      out += "&#39;";
      break;
    default:
      if (c >= 32)
        out += c;
    }
  return out;
}
string html(const J &stars) {
  string out =
      "<!DOCTYPE NETSCAPE-Bookmark-file-1>\n<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; "
      "charset=UTF-8\">\n<TITLE>Aether Browser</TITLE>\n<H1>Aether Browser</H1>\n<DL><p>\n";
  for (const auto &row : stars) {
    if (!row.is_object() || !row.contains("url") || !row.at("url").is_string())
      continue;
    string url = row.at("url");
    if (!http(url))
      continue;
    out += "<DT><A HREF=\"" + escape(url) + "\">" + escape(row.value("title", url)) + "</A>\n";
  }
  return out + "</DL><p>\n";
}
void exportStars() {
  if (priv || recovery || !saved.contains("stars") || saved["stars"].empty()) {
    toast(english ? "No bookmarks." : "Nenhum favorito.");
    return;
  }
  auto path = choose(true);
  if (path.empty())
    return;
  auto tmp = updates::uniquePath(path.parent_path());
  try {
    auto bytes = html(saved["stars"]);
    updates::require(updates::writeNew(tmp, bytes));
    updates::TempFile cleanup{tmp};
    updates::require(
        MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0);
    cleanup.path.clear();
    toast(english ? "Bookmarks exported." : "Favoritos exportados.");
  } catch (...) {
    toast(english ? "Export failed." : "Falha ao exportar.");
  }
}
fs::path vaultPath() {
  return base / L"passwords.dat";
}
template <class T> struct Wipe {
  T &value;
  ~Wipe() {
    if (!value.empty())
      SecureZeroMemory(value.data(), value.size() * sizeof(value[0]));
  }
};
struct Credentials {
  J data = J::object();
  ~Credentials() {
    for (auto &[origin, accounts] : data.items())
      for (auto &[user, p] : accounts.items())
        if (p.is_string()) {
          auto &value = p.get_ref<string &>();
          SecureZeroMemory(value.data(), value.size());
        }
  }
  void load() {
    if (!fs::exists(vaultPath()))
      return;
    auto j = readState(vaultPath(), false);
    updates::require(j.is_object());
    for (auto &[o, accounts] : j.items()) {
      updates::require(accounts.is_object() && o == security::origin(o) && !o.empty());
      for (auto &[u, p] : accounts.items())
        updates::require(p.is_string());
    }
    data = move(j);
  }
  bool save() {
    auto bytes = dump(data);
    Wipe<string> wipe{bytes};
    return sealedWrite(vaultPath(), bytes);
  }
};
// RFC 4180 quoting, including escaped quotes. UTF-8 and a header are mandatory.
pair<int, int> parseCsv(string_view bytes, Credentials &vault) {
  using updates::require;
  require(!bytes.empty() && bytes.size() <= 4 * 1024 * 1024 && bytes.find(char(0)) == string::npos);
  require(MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), int(bytes.size()), nullptr,
                              0) > 0);
  if (bytes.starts_with("\xef\xbb\xbf"))
    bytes.remove_prefix(3);
  int url = -1, user = -1, pw = -1, added = 0, skipped = 0, count = 0;
  size_t pos = 0;
  while (pos < bytes.size()) {
    vector<string> fields;
    fields.reserve(64);
    struct Erase {
      vector<string> &v;
      ~Erase() {
        for (auto &x : v)
          SecureZeroMemory(x.data(), x.size());
      }
    } erase{fields};
    for (;;) {
      require(fields.size() < 64);
      auto &cell = fields.emplace_back();
      bool quoted = pos < bytes.size() && bytes[pos] == '"';
      if (quoted)
        ++pos;
      while (pos < bytes.size()) {
        char c = bytes[pos];
        if (!quoted && (c == ',' || c == '\n' || c == '\r'))
          break;
        if (c == '"') {
          require(quoted);
          ++pos;
          if (pos == bytes.size() || bytes[pos] != '"') {
            quoted = false;
            break;
          }
        }
        require(cell.size() < 16384);
        cell += c;
        ++pos;
      }
      require(!quoted);
      if (pos == bytes.size())
        break;
      char end = bytes[pos++];
      if (end == ',')
        continue;
      require(end == '\n' || end == '\r');
      if (end == '\r' && pos < bytes.size() && bytes[pos] == '\n')
        ++pos;
      break;
    }
    if (fields.size() == 1 && fields[0].empty())
      continue;
    require(++count <= 5001);
    if (count == 1) {
      for (int i = 0; i < (int)fields.size(); ++i) {
        auto &k = fields[i];
        for (auto &c : k)
          if (c >= 'A' && c <= 'Z')
            c += 32;
        int *slot = k == "url" ? &url : k == "username" ? &user : k == "password" ? &pw : nullptr;
        if (slot) {
          require(*slot < 0);
          *slot = i;
        }
      }
      require(min({url, user, pw}) >= 0);
      continue;
    }
    if (max({url, user, pw}) >= (int)fields.size()) {
      ++skipped;
      continue;
    }
    auto origin = security::origin(fields[url]);
    auto &u = fields[user];
    auto &pass = fields[pw];
    if (origin.empty() || u.size() > 320 || pass.empty() || pass.size() > 2048 ||
        u.find_first_of("\r\n\t") != string::npos || pass.find_first_of("\r\n") != string::npos ||
        (vault.data.contains(origin) && vault.data.at(origin).contains(u))) {
      ++skipped;
      continue;
    }
    vault.data[origin][u] = pass;
    ++added;
  }
  require(count > 0);
  return {added, skipped};
}
void importPasswords() {
  if (priv || recovery)
    return;
  if (MessageBoxW(win,
                  english ? L"Import HTTPS passwords into the local vault? The CSV is unencrypted. "
                            L"Remove it after import."
                          : L"Importar senhas de sites HTTPS para o cofre local? O CSV está sem "
                            L"proteção. Apague-o após importar.",
                  brand, MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES)
    return;
  auto path = choose(false);
  if (path.empty())
    return;
  try {
    updates::require(!(GetFileAttributesW(path.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT));
    auto csv = updates::readSmall(path, 4 * 1024 * 1024);
    Wipe<string> wipe{csv};
    Credentials vault;
    vault.load();
    auto [added, skipped] = parseCsv(csv, vault);
    if (added)
      updates::require(vault.save());
    toast(to_string(added) + (english ? " imported, " : " importadas, ") + to_string(skipped) +
          (english ? " skipped." : " ignoradas."));
  } catch (...) {
    toast(english ? "Cannot import. Check the CSV and local vault."
                  : "Falha ao importar. Confira o CSV e o cofre local.");
  }
}
void show(const Ref &t) {
  if (priv || recovery || !panel_auth::live(t) || t->space != 0 || t->id != active || t->id <= 0 ||
      !t->visible || t->loading)
    return;
  auto origin = security::origin(READ(t->v, Source));
  try {
    Credentials vault;
    vault.load();
    if (origin.empty() || !vault.data.contains(origin)) {
      toast(english ? "No password for this HTTPS site." : "Nenhuma senha para este site HTTPS.");
      return;
    }
    for (auto &[user, password] : vault.data.at(origin).items()) {
      auto question = wide(
          origin + "\n" + user + "\n\n" +
          (english ? "Show the imported password on screen?" : "Mostrar a senha importada na tela?"));
      auto answer =
          MessageBoxW(win, question.c_str(), brand, MB_YESNOCANCEL | MB_ICONWARNING | MB_DEFBUTTON2);
      if (answer == IDCANCEL)
        return;
      if (answer == IDYES) {
        if (!panel_auth::live(t) || t->id != active || !t->visible || t->loading ||
            security::origin(READ(t->v, Source)) != origin)
          return;
        auto value = wide(password.get_ref<const string &>());
        Wipe<wstring> wipe{value};
        MessageBoxW(win, value.c_str(), wide(origin).c_str(), MB_OK);
        return;
      }
    }
  } catch (...) {
    toast(english ? "Could not open the vault." : "Não foi possível abrir o cofre.");
  }
}
} // namespace portability
