void extensions() {
  if (!profile || priv)
    return;
  profile->GetBrowserExtensions(CB(
      ProfileGetBrowserExtensionsCompletedHandler, [](HRESULT hr, ICoreWebView2BrowserExtensionList *l) {
        if (!l || FAILED(hr)) {
          toast("Extensões indisponíveis neste runtime.");
          return;
        }
        UINT n = 0;
        l->get_Count(&n);
        exts.clear();
        J a = J::array();
        for (UINT i = 0; i < n; i++) {
          Ptr<Ext> e;
          l->GetValueAtIndex(i, &e);
          if (!e)
            continue;
          BOOL on = 0;
          e->get_IsEnabled(&on);
          string id = READ(e, Id);
          exts[id] = e;
          J row = identities.contains(id) && identities[id].is_object() ? identities[id] : J::object();
          row["id"] = id;
          row["name"] = READ(e, Name);
          row["on"] = bool(on);
          a.push_back(move(row));
        }
        managedDetails(a);
        send({{"event", "extensions"}, {"items", a}});
      }));
}
wstring pick(bool folder) {
  Ptr<IFileOpenDialog> d;
  if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d))))
    return {};
  DWORD opt;
  d->GetOptions(&opt);
  d->SetOptions(opt | FOS_FORCEFILESYSTEM | (folder ? FOS_PICKFOLDERS : 0));
  COMDLG_FILTERSPEC f = {L"Imagem", L"*.png;*.jpg;*.jpeg;*.webp"};
  if (!folder)
    d->SetFileTypes(1, &f);
  if (FAILED(d->Show(win)))
    return {};
  Ptr<IShellItem> item;
  d->GetResult(&item);
  LPWSTR path = nullptr;
  item->GetDisplayName(SIGDN_FILESYSPATH, &path);
  wstring result = path;
  CoTaskMemFree(path);
  return result;
}
#include "packages.hpp"
struct ImportFolder {
  fs::path root;
  bool keep = false;
  ~ImportFolder() {
    if (!keep && !root.empty()) {
      error_code ec;
      fs::remove_all(root, ec);
    }
  }
};
// Each owned directory contains extension files and a separate ID marker.
// Never remove folders supplied by the user or directories for other extensions.
void cleanManagedExtension(const string &id, const fs::path &except = {}) {
  if (id.size() != 32 || id.find_first_not_of("abcdefghijklmnop") != string::npos)
    return;
  error_code ec;
  auto store = base / L"ManagedExtensions";
  auto flags = GetFileAttributesW(store.c_str());
  if (flags == INVALID_FILE_ATTRIBUTES || (flags & FILE_ATTRIBUTE_REPARSE_POINT))
    return;
  for (fs::directory_iterator it(store, ec), end; !ec && it != end; it.increment(ec)) {
    auto root = it->path();
    if (root == except)
      continue;
    auto attr = GetFileAttributesW(root.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY) ||
        (attr & FILE_ATTRIBUTE_REPARSE_POINT))
      continue;
    if (fs::file_size(root / L"extension.id", ec) != 32) {
      ec.clear();
      continue;
    }
    ifstream f(root / L"extension.id", ios::binary);
    string marker(32, 0);
    bool match = bool(f.read(marker.data(), 32)) && marker == id;
    f.close();
    if (match) {
      error_code removeError;
      fs::remove_all(root, removeError);
      if (removeError)
        trace("Falha ao limpar pasta de extensao");
    }
  }
}
wstring pickArchive() {
  Ptr<IFileOpenDialog> d;
  if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d))))
    return {};
  COMDLG_FILTERSPEC spec{english ? L"Local extensions" : L"Extensões locais", L"*.crx;*.nex;*.zip"};
  d->SetFileTypes(1, &spec);
  d->SetTitle(english ? L"Import a Chrome or Opera extension" : L"Importar extensão do Chrome ou Opera");
  if (FAILED(d->Show(win)))
    return {};
  Ptr<IShellItem> item;
  PWSTR p = nullptr;
  if (FAILED(d->GetResult(&item)) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)))
    return {};
  wstring path = p;
  CoTaskMemFree(p);
  return path;
}
void addExt(bool archive) {
  auto file = archive ? pickArchive() : pick(true);
  if (!file.empty())
    addExtFile(fs::path(file), archive);
}
void offerExtension(fs::path, shared_ptr<ImportFolder>, string, bool = false);
void addExtFile(const fs::path &file, bool archive) {
  if (file.empty() || !profile || priv || closing)
    return;
  auto temp = make_shared<ImportFolder>();
  fs::path path = file;
  try {
    if (archive) {
      GUID guid{};
      if (FAILED(CoCreateGuid(&guid)))
        return;
      wchar_t str[64]{};
      StringFromGUID2(guid, str, 64);
      auto store = base / L"ManagedExtensions";
      fs::create_directories(store);
      auto root = store / str;
      if (!fs::create_directory(root))
        throw runtime_error("extension root");
      temp->root = root;
      path = packages::unpack(file, root / L"files");
    }
    offerExtension(path, temp, {});
  } catch (...) {
    toast("Não foi possível extrair a extensão.");
  }
}
set<string> installing;
bool duplicate(string name, string storeId) {
  if (installing.contains(name) ||
      (!storeId.empty() && (installing.contains(storeId) || exts.contains(storeId))))
    return true;
  for (auto &[id, e] : exts) {
    if (READ(e, Name) == name)
      return true;
    if (identities.contains(id) && identities[id].is_object() &&
        ((!storeId.empty() && identities[id].value("store", "") == storeId) ||
         (!name.empty() && identities[id].value("title", "") == name)))
      return true;
  }
  return false;
}
void offerExtension(fs::path path, shared_ptr<ImportFolder> temp, string storeId, bool builtin) {
  if (!profile || priv || closing)
    return;
  try {
    if (path.wstring().starts_with(L"\\\\") ||
        (GetFileAttributesW(path.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) ||
        (GetFileAttributesW((path / L"manifest.json").c_str()) & FILE_ATTRIBUTE_REPARSE_POINT))
      throw runtime_error("extension location");
    if (fs::file_size(path / L"manifest.json") > 1048576)
      throw runtime_error("manifest");
    ifstream f(path / L"manifest.json");
    J j = J::parse(f, nullptr, false, true);
    if (!j.is_object() || j.value("manifest_version", 0) != 3) {
      toast("Esta edição aceita extensões Manifest V3.");
      return;
    }
    if (!builtin && security::riskyExtension(j)) {
      toast(english ? "Installation blocked. The extension requests privileged access."
                    : "Instalação bloqueada. A extensão exige acesso privilegiado.");
      return;
    }
    string title = j.value("name", "Extensão");
    if (title.starts_with("__MSG_") && title.ends_with("__") && title.size() > 8) {
      for (auto lang : {"pt_BR", "pt", "en_US", "en"}) {
        ifstream loc(path / "_locales" / lang / "messages.json");
        if (!loc)
          continue;
        auto dict = J::parse(loc, nullptr, false, true);
        auto k = title.substr(6, title.size() - 8);
        if (dict.contains(k) && dict[k].is_object()) {
          title = dict[k].value("message", title);
          break;
        }
      }
    }
    if (duplicate(title, storeId)) {
      toast("Esta extensão já está instalada ou em instalação. Consulte Extensões.");
      return;
    }
    string msg =
        builtin ? (english ? "Aether Browser gallery" : "Galeria do Aether Browser")
        : storeId.empty()
            ? (english ? "WARNING • Unverified local extension. It can read, change, or transmit "
                         "private page data. Only proceed if you trust its source."
                       : "ATENÇÃO • Extensão local sem verificação. Ela pode ler, modificar ou "
                         "transmitir dados privados das páginas. Continue somente se confiar na origem.")
            : (english ? "Chrome Web Store • Verified ID: " : "Chrome Web Store • ID verificado: ") +
                  storeId;
    if (!builtin && storeId.empty() &&
        MessageBoxW(win, wide(msg).c_str(), brand, MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) != IDYES)
      return;
    msg += "\n\n" + title.substr(0, 120);
    if(j.contains("optional_permissions")||j.contains("optional_host_permissions"))
      msg+=english?"\nOptional access can be requested later.":"\nA extensão pode solicitar permissões opcionais depois.";
    for(auto k:{"host_permissions","permissions","content_scripts"})
      if(j.contains(k)&&(j[k].dump().find("<all_urls>")!=string::npos||j[k].dump().find("://*/")!=string::npos)){
        msg+=english?"\nWarning: access across websites.":"\nAtenção: acesso a vários sites.";break;
      }
    for (auto k :
         {"permissions", "optional_permissions", "host_permissions", "optional_host_permissions",
          "content_scripts", "externally_connectable", "web_accessible_resources", "oauth2"})
      if (j.contains(k))
        msg += "\n\n" + string(k) + "\n" + j[k].dump(1, ' ', true);
    auto details = wide(msg);
    for (size_t offset = 0; offset < details.size(); offset += 750) {
      auto page = details.substr(offset, 750) +
                  (english ? L"\n\nReview permissions • " : L"\n\nRevisar permissões • ") +
                  to_wstring(offset / 750 + 1) + L"/" + to_wstring((details.size() + 749) / 750);
      if (MessageBox(win, page.c_str(), brand, MB_OKCANCEL | MB_DEFBUTTON2 | MB_ICONINFORMATION) != IDOK)
        return;
    }
    if (MessageBox(win,
                   english ? L"This extension may read and modify pages. Install and enable?"
                           : L"A extensão poderá ler e alterar páginas. Instalar e ativar agora?",
                   brand, MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES)
      return;
    // WebView2 loads unpacked files in place; keep the files for the lifetime of
    // the installed extension. A failure/cancel before installation removes them.
    if (duplicate(title, storeId)) {
      toast("Extensão já instalada.");
      return;
    }
    auto version = j.value("version", "");
    installing.insert(title);
    if (!storeId.empty())
      installing.insert(storeId);
    temp->keep = true;
    auto hr = profile->AddBrowserExtension(
        path.c_str(),
        CB(ProfileAddBrowserExtensionCompletedHandler,
           [temp, title, storeId, version, builtin, path](HRESULT hr, Ext *e) {
             installing.erase(title);
             installing.erase(storeId);
             if (FAILED(hr) || !e) {
               temp->keep = false;
               checked("Instalar extensao", hr);
               toast("O WebView2 não aceitou a extensão.");
               extensions();
               return;
             }
             string id = READ(e, Id);
             exts[id] = e;
             identities[id] = {
                 {"title", title}, {"store", storeId}, {"version", version}, {"builtin", builtin}};
             if (temp->root.empty())
               describe(identities[id], path);
             saveRecords(base / L"extensions.json", identities);
             if (!temp->root.empty()) {
               ofstream marker(temp->root / L"extension.id", ios::binary);
               marker << id;
               marker.close();
               if (marker)
                 cleanManagedExtension(id, temp->root);
               else
                 trace("Falha ao registrar pasta da extensao; arquivos mantidos");
             }
             // WebView2 enables newly installed extensions by default; verify actual state.
             BOOL on = FALSE;
             if (SUCCEEDED(e->get_IsEnabled(&on)) && on) {
               toast("Extensão instalada e ativada. Recarregue as páginas abertas.");
               extensions();
               return;
             }
             Ptr<Ext> installed = e;
             auto enableHr = installed->Enable(
                 TRUE, CB(BrowserExtensionEnableCompletedHandler, [installed](HRESULT enabled) {
                   if (FAILED(enabled))
                     toast("Extensão importada, mas não foi possível ativá-la.");
                   else
                     toast("Extensão instalada e ativada. Recarregue as páginas abertas.");
                   extensions();
                 }));
             if (FAILED(enableHr)) {
               toast("Extensão importada, mas a ativação não pôde ser iniciada.");
               extensions();
             }
           }));
    if (FAILED(hr)) {
      installing.erase(title);
      installing.erase(storeId);
      temp->keep = false;
      checked("Iniciar instalacao de extensao", hr);
      toast("Não foi possível iniciar a instalação.");
    }
  } catch (...) {
    toast("Pacote inválido ou não compatível. Confira o arquivo e o manifest.json.");
  }
}
