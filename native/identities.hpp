// WebView2 profile names are stable across sessions. 5 is reserved for panel authentication.
namespace portability {
fs::path vaultPath();
}
namespace identities_api {
using Profile = Ptr<ICoreWebView2Profile7>;
constexpr int all = -1, isolated = 4, panel = 5;
int key(const Ref &tab) {
  return tab->id == -1 ? panel : tab->space;
}
const wchar_t *name(int index) {
  if (index == panel)
    return L"Assistant";
  if (priv)
    return L"Private";
  switch (index) {
  case 0:
    return defaultProfile();
  case 1:
    return L"Personal";
  case 2:
    return L"Work";
  case 3:
    return L"Secondary";
  case isolated:
    return L"Isolated";
  default:
    return nullptr;
  }
}
Profile extract(View *v) {
  Ptr<ICoreWebView2Profile> p;
  auto api = AS(v, ICoreWebView2_13);
  if (!api || FAILED(api->get_Profile(&p)))
    return {};
  return AS(p, ICoreWebView2Profile7);
}
void configure(Profile p, int index) {
  if (!p)
    return;
  p->put_PreferredTrackingPreventionLevel(prefs.value("strict", false)
                                              ? COREWEBVIEW2_TRACKING_PREVENTION_LEVEL_STRICT
                                              : COREWEBVIEW2_TRACKING_PREVENTION_LEVEL_BALANCED);
  auto folder = prefs.value("folder", "");
  error_code ec;
  if (!folder.empty() && fs::is_directory(wide(folder), ec))
    checked("Downloads", p->put_DefaultDownloadFolderPath(wide(folder).c_str()));
  p->put_IsGeneralAutofillEnabled(FALSE);
  p->put_IsPasswordAutosaveEnabled(!priv && !recovery && index == 0 && prefs.value("passwords", false));
}
void apply() {
  configure(profile, 0);
  for (auto &[id, t] : tabs)
    if (t && t->v && !t->dead && !t->retired)
      configure(extract(t->v.Get()), key(t));
}
using Done = function<void(bool)>;
using Kind = COREWEBVIEW2_BROWSING_DATA_KINDS;
optional<Kind> kindFor(string kind) {
  if (kind == "passwords")
    return COREWEBVIEW2_BROWSING_DATA_KINDS_PASSWORD_AUTOSAVE;
  if (kind == "cache")
    return COREWEBVIEW2_BROWSING_DATA_KINDS_DISK_CACHE;
  if (kind == "sites")
    return COREWEBVIEW2_BROWSING_DATA_KINDS_ALL_SITE;
  if (kind == "permissions")
    return COREWEBVIEW2_BROWSING_DATA_KINDS_SETTINGS;
  return {};
}
vector<int> targets(int scope) {
  if (scope == all)
    return priv ? vector<int>{0, panel, isolated} : vector<int>{0, 1, 2, 3, panel, isolated};
  if (scope >= 0 && scope <= panel && (!priv || scope == 0 || scope == panel))
    return {scope};
  return {};
}
// Temporarily open an unused profile without navigating, then close it after the COM operation.
using Operation = function<void(Profile, Done)>;
void withProfile(int index, Operation operation, Done done) {
  Ptr<ICoreWebView2ControllerOptions> opts;
  if (!env || index < 0 || index > panel || index == isolated ||
      FAILED(env->CreateCoreWebView2ControllerOptions(&opts)) || !opts ||
      FAILED(opts->put_ProfileName(name(index))) ||
      (priv && FAILED(opts->put_IsInPrivateModeEnabled(TRUE)))) {
    done(false);
    return;
  }
  auto hr = env->CreateCoreWebView2ControllerWithOptions(
      win, opts.Get(),
      CB(CreateCoreWebView2ControllerCompletedHandler,
         [index, operation, done](HRESULT status, Ctrl *raw) {
           if (FAILED(status) || !raw || exiting) {
             if (raw)
               raw->Close();
             done(false);
             return;
           }
           Ptr<Ctrl> controller = raw;
           controller->put_IsVisible(FALSE);
           Ptr<View> v;
           controller->get_CoreWebView2(&v);
           auto p = extract(v.Get());
           if (!p) {
             controller->Close();
             done(false);
             return;
           }
           configure(p, index);
           auto finish = [controller, done](bool ok) {
             defer([controller, done, ok] {
               controller->Close();
               done(ok);
             });
           };
           try {
             operation(p, finish);
           } catch (...) {
             finish(false);
           }
         }));
  if (FAILED(hr))
    done(false);
}
void clear(Profile p, Kind kind, Done done) {
  if (!p) {
    done(false);
    return;
  }
  auto hr = p->ClearBrowsingData(kind, CB(ClearBrowsingDataCompletedHandler,
                                          [p, done](HRESULT result) { done(SUCCEEDED(result)); }));
  if (FAILED(hr))
    done(false);
}
struct Batch : enable_shared_from_this<Batch> {
  vector<int> pending;
  vector<Profile> live;
  Kind kind;
  Done done;
  bool ok = true;
  void next() {
    if (exiting) {
      done(false);
      return;
    }
    auto finish = [self = shared_from_this()](bool success) {
      self->ok &= success;
      defer([self] { self->next(); });
    };
    if (!live.empty()) {
      auto p = live.back();
      live.pop_back();
      clear(p, kind, finish);
      return;
    }
    if (pending.empty()) {
      done(ok);
      return;
    }
    int index = pending.back();
    pending.pop_back();
    if (index == isolated) {
      set<Env *> seen;
      for (auto &[id, t] : tabs)
        if (t && t->v && !t->dead && key(t) == isolated && seen.insert(t->context.Get()).second)
          live.push_back(extract(t->v.Get()));
      next();
      return;
    }
    withProfile(index, [kind = kind](Profile p, Done cb) { clear(p, kind, cb); }, finish);
  }
};
bool cleaning = false;
void start(int scope, Kind kind, Done finish) {
  auto batch = make_shared<Batch>();
  batch->pending = targets(scope);
  if (batch->pending.empty() || cleaning) {
    finish(false);
    return;
  }
  cleaning = true;
  batch->kind = kind;
  batch->done = [finish](bool ok) {
    cleaning = false;
    finish(ok);
  };
  batch->next();
}
void request(const J &msg) {
  auto key = msg.value("kind", "");
  auto kind = kindFor(key);
  int scope = msg.value("scope", all);
  if (!kind || targets(scope).empty() || cleaning)
    return;
  auto what =
      key == "passwords" ? (english ? L"Delete saved passwords" : L"Excluir senhas salvas")
      : key == "cache"   ? (english ? L"Clear cache" : L"Limpar cache")
      : key == "sites"
          ? (english ? L"Delete site data and sign out" : L"Excluir dados dos sites e sair das contas")
          : (english ? L"Reset permissions and site settings" : L"Redefinir permissões e ajustes");
  const wchar_t *labels[] = {priv ? (english ? L"Private" : L"Privada")
                                  : (english ? L"Default" : L"Padrão"),
                             english ? L"Personal" : L"Pessoal",
                             english ? L"Work" : L"Trabalho",
                             english ? L"Secondary" : L"Secundária",
                             english ? L"Open isolated tabs" : L"Abas isoladas abertas",
                             L"ChatGPT"};
  wstring label = scope == all ? (priv ? (english ? L"This private window" : L"Esta janela privada")
                                       : (english ? L"All identities, including ChatGPT"
                                                  : L"Todas as identidades, incluindo o ChatGPT"))
                               : labels[scope];
  bool vault = !priv && key == "passwords" && (scope == 0 || scope == all);
  if (vault)
    label += english ? L"\nIncludes imported passwords." : L"\nInclui as senhas importadas.";
  if (MessageBoxW(win, (wstring(what) + L"?\n\n" + label).c_str(), brand,
                  MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
    return;
  toast(english ? "Clearing data…" : "Limpando dados…");
  start(scope, *kind, [vault](bool ok) {
    if (vault) {
      error_code ec;
      fs::remove(portability::vaultPath(), ec);
      if (ec)
        ok = false;
    }
    toast(ok ? (english ? "Data cleared." : "Limpeza concluída.")
             : (english ? "Could not clear all selected data."
                        : "Não foi possível limpar todos os dados selecionados."));
  });
}
} // namespace identities_api
void privacy() {
  identities_api::apply();
}
