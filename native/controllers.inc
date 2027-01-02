bool listRequested = false;
void create(int id, string url, shared_ptr<PopupRequest> popup, int space, Context parent) {
  if (!space && id > 0 && !popup && !recovery && tabs.count(0)) {
    auto t = tabs.at(0);
    tabs.erase(0);
    KillTimer(win, 9);
    t->id = id;
    t->pending = url;
    t->requested = GetTickCount64();
    tabs[id] = t;
    if (t->v) {
      trace("Navegacao com controlador preparado");
      resize();
      t->v->Navigate(wide(url).c_str());
      if (active == id && !locked)
        t->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    }
    return;
  }
  auto t = make_shared<Tab>();
  t->id = id;
  t->pending = url;
  if (id > 0)
    t->requested = GetTickCount64();
  bool ui = id == -2;
  if (ui) {
    shell = t;
    t->host = win;
  } else {
    tabs[id] = t;
    t->host = CreateWindowEx(0, L"STATIC", L"", WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0, 0, 1, 1,
                             win, nullptr, GetModuleHandle(nullptr), nullptr);
  }
  t->space = space;
  auto attach = [t, ui, popup, id](Context current) {
    if (t->dead || exiting)
      return;
    if (!current) {
      send({{"event", "crash"}, {"id", t->id}});
      return;
    }
    t->context = current;
    Ptr<ICoreWebView2ControllerOptions> opt;
    auto optResult = current->CreateCoreWebView2ControllerOptions(&opt);
    if (!checked("Opcoes controlador id=" + to_string(id), optResult) || !opt) {
      failed("Opcoes controlador");
      return;
    }

    if (FAILED(opt->put_ProfileName(ui ? L"Interface" : identities_api::name(identities_api::key(t))))) {
      failed("Perfil indisponível");
      return;
    }
    if ((priv || recovery || t->space == 4) && FAILED(opt->put_IsInPrivateModeEnabled(TRUE))) {
      failed("Modo privado");
      return;
    }
    auto hr = current->CreateCoreWebView2ControllerWithOptions(
        t->host, opt.Get(),
        CB(CreateCoreWebView2ControllerCompletedHandler, [t, ui, popup](HRESULT hr, Ctrl *c) {
          if (t->dead || exiting || (popup && !panel_auth::live(popup->opener.lock()))) {
            if (c)
              c->Close();
            if (!t->dead) {
              t->close();
              tabs.erase(t->id);
            }
            return;
          }
          if (!checked("Controlador criado id=" + to_string(t->id), hr) || !c) {
            failed("Controlador");
            return;
          }
          t->c = c;
          if (!checked("Obter WebView2", c->get_CoreWebView2(&t->v)) || !t->v) {
            failed("CoreWebView2");
            return;
          }
          keyboard(t);
          EventRegistrationToken token{};
          t->v->add_ProcessFailed(
              CB(ProcessFailedEventHandler,
                 [w = weak_ptr<Tab>(t)](View *, ICoreWebView2ProcessFailedEventArgs *a) {
                   auto tab = w.lock();
                   if (!tab || tab->dead)
                     return;
                   int id = tab->id;
                   COREWEBVIEW2_PROCESS_FAILED_KIND k{};
                   a->get_ProcessFailedKind(&k);
                   trace("Processo WebView2 falhou id=" + to_string(id) + " tipo=" + to_string(k));
                   if (id == -2 || recovery)
                     failed("Processo da interface");
                   else if (id > 0 && (k == COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED ||
                                       k == COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED))
                     send({{"event", "crash"}, {"id", id}});
                 }),
              &token);
          resize();
          if (ui) {
            RECT r{};
            GetClientRect(win, &r);
            trace("Janela " + to_string(r.right) + "x" + to_string(r.bottom));
            initShell();
          } else if (!initWeb(t)) {
            t->close();
            tabs.erase(t->id);
            send({{"event", "crash"}, {"id", t->id}});
            toast(english ? "Update WebView2 to browse safely." : "Atualize o WebView2 para navegar.");
            return;
          }
          if (popup) {
            if (!panel_auth::live(popup->opener.lock())) {
              t->close();
              tabs.erase(t->id);
              return;
            }
            auto result = popup->args->put_NewWindow(t->v.Get());
            if (FAILED(result)) {
              checked("Abertura de nova aba", result);
              t->close();
              tabs.erase(t->id);
              toast("Não foi possível abrir a nova aba.");
              return;
            }
            send({{"event", "popup"},
                  {"space", t->space},
                  {"id", t->id},
                  {"url", http(popup->url) ? popup->url : ""}});
            popup->wait->Complete();
            popup->wait.Reset();
          }
          if (recovery) {
            painted = true;
            KillTimer(win, 4);
            trace("Modo de recuperacao pronto");
          }
          resize();
          if (!ui && t->id != 0 && active == t->id)
            c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
          if (t->id == 0)
            SetTimer(win, 9, 60000, nullptr);
          if (listRequested && profile) {
            extensions();
            listRequested = false;
          }
        }));
    if (!checked("Solicitar controlador", hr))
      failed("Criar aba");
  };
  if (parent) {
    attach(parent);
    return;
  }
  if (space != 4) {
    attach(env);
    return;
  }
  // Dedicated user-data folder and browser process group. Never fall back to the primary profile.
  if (!startContext) {
    attach({});
    return;
  }
  auto dir =
      base / L"Isolated" /
      (to_wstring(GetCurrentProcessId()) + L"-" + to_wstring(GetTickCount64()) + L"-" + to_wstring(id));
  auto options = new Options;
  options->ext = false;
  options->Language = english ? L"en-US" : L"pt-BR";
  auto hr =
      startContext(nullptr, dir.c_str(), options,
                   CB(CreateCoreWebView2EnvironmentCompletedHandler,
                      [attach,dir](HRESULT result, Env *e) { auto ctx=AS(e, ICoreWebView2Environment10); isolated_data::watch(ctx,dir); attach(ctx); }));
  options->Release();
  if (FAILED(hr))
    attach({});
}
