void command(J m) {
  string cmd = m.value("cmd", ""), u = m.value("url", "");
  int id = m.value("id", 0);
  auto t = tabs.count(id) ? tabs.at(id) : Ref{};
  if (exiting)
    return;
  if (cmd == "later") {
    updates::later();
    return;
  }
  if (locked && cmd != "applyUpdate" && cmd != "exit" && cmd != "log" && cmd != "checkUpdate" &&
      cmd != "save" && cmd != "cancelForUpdate")
    return;
  if (cmd == "accounts") {
    accounts::request(m);
    return;
  }
  if (cmd == "cancelForUpdate") {
    for (auto &j : jobs) {
      BOOL can = 0;
      State s{};
      j.op->get_CanResume(&can);
      j.op->get_State(&s);
      if (can || s == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS)
        j.op->Cancel();
    }
    return;
  }
  if (cmd == "forget") {
    forgetHistory = true;
    return;
  }
  if (cmd == "lists") {
    protection::stats();
    return;
  }
  if (cmd == "refreshLists") {
    protection::refresh(true);
    return;
  }
  if (cmd == "news") {
    getNews();
    return;
  }
  if (cmd == "builtin" && !priv) {
    catalogInstall(m.value("index", -1));
    return;
  }
  if (cmd == "background") {
    background::control(m);
    return;
  }
  if (cmd == "counters") {
    send({{"event", "tasks"}, {"ads", ads}, {"trackers", trackers}});
    return;
  }
  if (cmd == "tasks") {
    tasks();
    return;
  }
  if (cmd == "optimize") {
    eco(true);
    tasks();
    return;
  }
  if (cmd == "defaults" || cmd == "dns") {
    ShellExecute(win, L"open", cmd == "dns" ? L"ms-settings:network-status" : L"ms-settings:defaultapps",
                 nullptr, nullptr, SW_SHOW);
    return;
  }
  if (cmd == "installStore" && !priv && t && t->space == 0 && id > 0 && active == id && t->v &&
      !t->dead && !t->retired) {
    store::start(READ(t->v, Source));
    return;
  }
  if (cmd == "channel") {
    updates::configure();
    return;
  }
  if (cmd == "checkUpdate") {
    updates::check();
    return;
  }
  if (cmd == "applyUpdate") {
    updates::check(true);
    return;
  }
  if (cmd == "exit") {
    PostMessage(win, WM_CLOSE, 0, 0);
    return;
  }
  if (cmd == "warm") {
    if (!priv && !recovery && (prefs.value("warm", true) || prefs.value("connect", false)) &&
        !tabs.count(0))
      create(0);
    return;
  }
  if (cmd == "folder") {
    auto path = pick(true);
    if (path.empty())
      return;
    prefs["folder"] = utf(path);
    privacy();
    send({{"event", "folder"}, {"path", utf(path)}});
    return;
  }
  if (cmd == "exportStars") {
    portability::exportStars();
    return;
  }
  if (cmd == "importPasswords") {
    portability::importPasswords();
    return;
  }
  if (cmd == "showPassword") {
    portability::show(t);
    return;
  }
  if (cmd == "import") {
    importPrevious();
    return;
  }
  if (cmd == "log") {
    openLog();
    return;
  }
  if (cmd == "jsError") {
    trace("Erro JS linha=" + to_string(m.value("line", 0)) + " coluna=" + to_string(m.value("col", 0)) +
          " tipo=" + to_string(m.value("kind", 0)));
    return;
  }
  if (cmd == "painted") {
    if (!painted) {
      painted = true;
      KillTimer(win, 4);
      updates::ready();
      if (startAction)
        shellAction(startAction);
      trace("OK: interface renderizada " + to_string(m.value("width", 0)) + "x" +
            to_string(m.value("height", 0)));
    }
    return;
  }
  if (cmd == "ready") {
    trace("JS pronto. Enviando configuracao");
    J out = saved;
    if (priv) {
      out = J::object();
      out["prefs"] = prefs;
    }
    send({{"event", "init"},
          {"data", out},
          {"accounts", accounts::summary()},
          {"guest", guest},
          {"priv", priv},
          {"english", english},
          {"osEnglish", PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_PORTUGUESE},
          {"arch", architecture},
          {"recovered", recovered},
          {"unclean", unclean},
          {"incoming", incoming}});
    wallpaper();
  } else if (cmd == "save" && !priv && m["data"].is_object()) {
    auto fmt = saved.value("format", "png");
    if (m.value("scrub", false))
      forgetHistory = true;
    saved = m["data"];
    saved["format"] = fmt;
    SetTimer(win, 2, 700, nullptr);
  } else if (cmd == "settings") {
    int oldZoom = prefs.value("zoom", 100), up = prefs.value("upload", 0);
    auto rate = prefs.value("limit", 0);
    auto &next = m.at("prefs");
    bool changedRules = prefs.value("filters", "") != next.value("filters", "") ||
                        prefs.value("allow", "") != next.value("allow", "");
    bool changedPrivacy = prefs.value("strict", false) != next.value("strict", false) ||
                          prefs.value("passwords", false) != next.value("passwords", false) ||
                          prefs.value("folder", "") != next.value("folder", "");
    prefs = next;
    bool previousLang = english;
    setLocale();
    if (previousLang != english)
      jumpList();
    if (up != prefs.value("upload", 0) || rate != prefs.value("limit", 0))
      for (auto &[i, a] : tabs)
        throttle(a);
    if (changedRules)
      rules();
    if (changedPrivacy)
      privacy();
    for (auto &[id, tab] : tabs)
      protection::cookies(tab);
    reportBlocked();
    if (oldZoom != prefs.value("zoom", 100))
      for (auto &[k, a] : tabs)
        if (a->c && k >= 0)
          a->c->put_ZoomFactor(prefs.value("zoom", 100) / 100.);
  } else if (cmd == "layout") {
    splitId = m.value("split", 0);
    leftPx = clamp(m.value("left", 0), 0, 500);
    active = m.at("active");
    topPx = m.at("top");
    sidePx = m.at("side");
    resize();
  } else if (cmd == "focus")
    shell->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
  else if (cmd == "go" && id > 0 && http(u)) {
    if (t && t->space == 5)
      return;
    int space = priv ? 0 : clamp(m.value("space", 0), 0, 4);
    if (t && space != t->space) {
      if (pendingDownload(t)) {
        toast(english ? "Finish the active download first."
                      : "Conclua o download antes de mudar a identidade.");
        return;
      }
      purgeSite(t);
      t->close();
      tabs.erase(id);
      t.reset();
    }
    if (!t)
      create(id, u, {}, space);
    else if (t->v) {
      t->requested = GetTickCount64();
      t->v->Navigate(wide(u).c_str());
      t->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    } else
      t->pending = u;
  } else if (cmd == "chat") {
    if (m.value("on", false)) {
      if (!tabs.count(-1))
        create(-1, "https://chatgpt.com/");
    } else if (tabs.count(-1)) {
      tabs[-1]->close();
      tabs.erase(-1);
    }
  } else if (cmd == "close" && t && id > 0) {
    purgeSite(t);
    if (pendingDownload(t)) {
      t->retired = true;
      layout(t, {}, false);
      if (auto a = AS(t->v, ICoreWebView2_8))
        a->put_IsMuted(TRUE);
    } else
      t->close();
    tabs.erase(id);
  } else if (cmd == "fullscreen")
    fullscreen();
  else if (cmd == "private") {
    wchar_t path[MAX_PATH];
    GetModuleFileName(nullptr, path, MAX_PATH);
    ShellExecute(win, L"open", path, L"--private", nullptr, SW_SHOWNORMAL);
  } else if (cmd == "wall" && !priv) {
    auto path = pick(false);
    if (path.empty())
      return;
    if (fs::file_size(path) > 8388608) {
      toast("Escolha uma imagem de até 8 MB.");
      return;
    }
    auto ext = fs::path(path).extension().wstring();
    CharLowerBuffW(ext.data(), ext.size());
    if (ext != L".png" && ext != L".jpg" && ext != L".jpeg" && ext != L".webp")
      return;
    fs::copy_file(path, base / L"wall", fs::copy_options::overwrite_existing);
    saved["format"] = ext == L".webp" ? "webp" : ext == L".png" ? "png" : "jpeg";
    save();
    wallpaper();
  } else if (cmd == "resetwall" && !priv) {
    fs::remove(base / L"wall");
    wallpaper();
  } else if (cmd == "eraseJobs") {
    previous.clear();
    for (auto &j : jobs)
      if (j.last != "Baixando" && j.last != "Na fila" && j.last != "Pausado")
        j.temporary = true;
    downloads();
    persistTransfers();
  } else if (cmd == "job" && (id < 0 || m.value("act", "") == "hash" || m.value("act", "") == "open"))
    fileAction(id, m.value("act", ""));
  else if (cmd == "jobs")
    downloads();
  else if (cmd == "job" && id >= 0 && id < (int)jobs.size()) {
    auto op = jobs[id].op;
    auto act = m.value("act", "");
    HRESULT hr = S_OK;
    if (act == "pause" || act == "resume" || act == "cancel")
      jobs[id].queued = false;
    if (act == "pause")
      hr = op->Pause();
    if (act == "resume")
      hr = op->Resume();
    if (act == "cancel")
      hr = op->Cancel();
    if (FAILED(hr)) {
      checked("Controle de download", hr);
      toast("A transferência não permite esta ação.");
    }
    if (act == "extension" && !priv && !jobs[id].listing.empty())
      store::start(jobs[id].listing);
    if (act == "folder") {
      auto path = fs::path(wide(READ(op, ResultFilePath))).parent_path();
      ShellExecute(win, L"open", path.c_str(), nullptr, nullptr, SW_SHOW);
    }
    downloads();
  } else if (cmd == "profile") {
    if (!profile && !tabs.count(0))
      create(0);
  } else if (cmd == "extensions" && !priv) {
    if (!profile) {
      listRequested = true;
      if (!tabs.count(0))
        create(0);
    } else
      extensions();
  } else if (cmd == "add" && !priv) {
    if (profile)
      addExt(m.value("archive", false));
    else
      toast("Aguarde a inicialização do perfil e tente novamente.");
  } else if (cmd == "ext" && !priv) {
    auto key = m.value("key", "");
    if (!exts.count(key))
      return;
    if (m.value("remove", false)) {
      auto hr = exts[key]->Remove(CB(BrowserExtensionRemoveCompletedHandler, [key](HRESULT result) {
        if (SUCCEEDED(result)) {
          exts.erase(key);
          identities.erase(key);
          saveRecords(base / L"extensions.json", identities);
          cleanManagedExtension(key);
          toast("Extensão removida.");
        } else
          toast("Não foi possível remover a extensão.");
        extensions();
      }));
      if (FAILED(hr))
        toast("Não foi possível iniciar a remoção.");
    } else if (FAILED(exts[key]->Enable(m.value("on", false),
                                        CB(BrowserExtensionEnableCompletedHandler, [](HRESULT hr) {
                                          if (FAILED(hr))
                                            toast("Falha ao alterar a extensão.");
                                          extensions();
                                        }))))
      toast("Falha ao alterar a extensão.");
  } else if (cmd == "clear") {
    identities_api::request(m);
  } else if (cmd == "copy") {
    auto str = wide(u);
    if (OpenClipboard(win)) {
      EmptyClipboard();
      SIZE_T n = (str.size() + 1) * 2;
      HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, n);
      if (mem) {
        auto p = GlobalLock(mem);
        if (p) {
          memcpy(p, str.c_str(), n);
          GlobalUnlock(mem);
          if (!SetClipboardData(CF_UNICODETEXT, mem))
            GlobalFree(mem);
        }
      }
      CloseClipboard();
    }
  } else if (t && t->v) {
    if (cmd == "back")
      t->v->GoBack();
    if (cmd == "next")
      t->v->GoForward();
    if (cmd == "reload")
      t->v->Reload();
    if (cmd == "stop")
      t->v->Stop();
    if (cmd == "mute") {
      if (auto a = AS(t->v, ICoreWebView2_8))
        a->put_IsMuted(m.value("on", false));
      status(t);
    }
    if (cmd == "zoom") {
      double z = 1;
      t->c->get_ZoomFactor(&z);
      double by = m.value("by", 0.);
      t->c->put_ZoomFactor(by ? clamp(z + by, .25, 4.) : 1);
    }
    if (cmd == "print") {
      if (auto a = AS(t->v, ICoreWebView2_16))
        a->ShowPrintUI(COREWEBVIEW2_PRINT_DIALOG_KIND_BROWSER);
    }
  }
}
