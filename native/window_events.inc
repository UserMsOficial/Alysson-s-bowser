void eco(bool force) {
  MEMORYSTATUSEX ram{sizeof(ram)};
  GlobalMemoryStatusEx(&ram);
  SYSTEM_POWER_STATUS power{};
  QUERY_USER_NOTIFICATION_STATE mode{};
  bool saving = prefs.value("battery", true) && GetSystemPowerStatus(&power) && power.ACLineStatus == 0;
  bool game = prefs.value("game", true) && SUCCEEDED(SHQueryUserNotificationState(&mode)) &&
              mode == QUNS_RUNNING_D3D_FULL_SCREEN;
  int target = clamp(prefs.value("ramMB", 0), 0, 65536);
  bool pressure = target > 0 && memorySnapshot(false).bytes >= 1024ULL * 1024 * target;
  auto timeout = pressure || game || ram.dwMemoryLoad >= 85 ? 15000ULL
                 : saving                                   ? 60000ULL
                                                            : 60000ULL * prefs.value("minutes", 5);
  for (auto &[id, t] : tabs) {
    if (id <= 0 || !t->v || t->visible || t->loading || !t->hidden || pendingDownload(t))
      continue;
    auto a = AS(t->v, ICoreWebView2_3);
    if (!a)
      continue;
    if (!force && !prefs.value("eco", true) && !target) {
      if (t->low) {
        if (auto api = AS(t->v, ICoreWebView2_19))
          api->put_MemoryUsageTargetLevel(COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);
        t->low = false;
      }
      if (t->sleep) {
        a->Resume();
        t->sleep = false;
        status(t);
      }
      continue;
    }
    if (t->suspending || t->sleep ||
        (!force && ((!pressure && !prefs.value("eco", true)) || GetTickCount64() - t->hidden < timeout)))
      continue;
    BOOL audio = FALSE;
    if (auto b = AS(t->v, ICoreWebView2_8))
      b->get_IsDocumentPlayingAudio(&audio);
    if (audio) {
      t->hidden = GetTickCount64();
      continue;
    }
    if (!t->low)
      if (auto api = AS(t->v, ICoreWebView2_19))
        t->low = SUCCEEDED(api->put_MemoryUsageTargetLevel(COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_LOW));
    t->suspending = true;
    if (FAILED(a->TrySuspend(CB(TrySuspendCompletedHandler, [t](HRESULT hr, BOOL ok) {
          t->suspending = false;
          if (t->dead || FAILED(hr) || !ok)
            return;
          if (t->visible) {
            if (auto a = AS(t->v, ICoreWebView2_3))
              a->Resume();
          } else {
            t->sleep = true;
            status(t);
          }
        }))))
      t->suspending = false;
  }
}
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l) {

  if (msg == taskMessage) {
    shellAction(int(w));
    return 0;
  }
  switch (msg) {
  case WM_COPYDATA: {
    auto d = reinterpret_cast<COPYDATASTRUCT *>(l);
    if (locked || !d || d->dwData != 0xAE10 || !d->lpData || d->cbData > 16384)
      return FALSE;
    string url(static_cast<char *>(d->lpData), d->cbData);
    if (!http(url) || url.find('\0') != string::npos)
      return FALSE;
    if (painted)
      send({{"event", "popup"}, {"url", url}});
    else
      incoming = url;
    return TRUE;
  }
  case WM_APP + 21:
    help();
    return 0;
  case WM_COMMAND:
    if (recovery) {
      if (LOWORD(w) == 703)
        openLog();
      if (LOWORD(w) == 702)
        simpleGo();
      if (LOWORD(w) == 701 && tabs.count(1) && tabs[1]->v)
        tabs[1]->v->GoBack();
    }
    break;
  case WM_APP: {
    try {
      runDeferred();
    } catch (...) {
      trace("Falha ao tratar comando interno");
      toast("Não foi possível completar esta ação.");
    }
    return 0;
  }
  case WM_GETMINMAXINFO:
    ((MINMAXINFO *)l)->ptMinTrackSize = {740, 500};
    return 0;
  case WM_SIZE:
    if (recovery)
      simpleLayout();
    else if (shell)
      resize();
    return 0;
  case WM_MOVE:
    if (shell && shell->c)
      shell->c->NotifyParentWindowPositionChanged();
    for (auto &[id, t] : tabs)
      if (t->c)
        t->c->NotifyParentWindowPositionChanged();
    break;
  case WM_DPICHANGED: {
    RECT r = *(RECT *)l;
    SetWindowPos(h, 0, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
    return 0;
  }
  case WM_TIMER:
    if (w == 21) {
      SetTimer(win, 21, 21600000, nullptr);
      protection::refresh(false);
    }
    if (w == 15) {
      KillTimer(h, 15);
      reportBlocked();
    }
    if (w == 16 && exiting) {
      KillTimer(h, 16);
      trace("Tempo limite ao limpar cookies.");
      drained = true;
      PostMessage(h, WM_CLOSE, 0, 0);
    }
    if (w == 12)
      background::poll();
    if (w == 10) {
      NOTIFYICONDATAW n{sizeof n};
      n.hWnd = h;
      n.uID = 10;
      Shell_NotifyIconW(NIM_DELETE, &n);
      KillTimer(h, 10);
    }
    if (w == 9) {
      KillTimer(win, 9);
      if (tabs.count(0)) {
        tabs.at(0)->close();
        tabs.erase(0);
      }
    }
    if (w == 7) {
      SetTimer(win, 7, 21600000, nullptr);
      updates::check(false, true);
    }
    if (w == 4 && !painted) {
      trace("Tempo limite de 15 segundos sem confirmacao visual");
      help();
    }
    if (w == 1) {
      eco();
      store::refresh();
    }
    if (w == 2) {
      KillTimer(h, 2);
      save();
    }
    if (w == 3)
      downloads();
    return 0;
  case WM_CLOSE: {
    if (!exiting) {
      if (identities_api::cleaning) {
        toast(english ? "Wait for cleanup to finish." : "Aguarde o fim da limpeza.");
        return 0;
      }
      for (auto &j : jobs) {
        COREWEBVIEW2_DOWNLOAD_STATE s{};
        j.op->get_State(&s);
        if (s == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS) {
          if (MessageBox(h,
                         english ? L"Cancel active downloads and exit?"
                                 : L"Cancelar os downloads ativos e sair?",
                         brand, MB_YESNO | MB_DEFBUTTON2) != IDYES)
            return 0;
          break;
        }
      }
      exiting = true;
      EnableWindow(win, FALSE);
      for (auto &[id, t] : tabs)
        purgeSite(t);
      if (pendingPurge) {
        SetTimer(win, 16, 10000, nullptr);
        return 0;
      }
      drained = true;
    }
    if (!drained)
      return 0;
    trace("Encerrando janela");
    closing = true;
    leaveMedia(false);
    background::manager.Reset();
    save();
    persistTransfers();
    if (!priv && !recovery && painted)
      DeleteFileW((base / L"session.open").c_str());
    for (auto &[id, t] : tabs)
      t->close();
    tabs.clear();
    for (auto &j : jobs)
      if (j.owner && !j.owner->dead)
        j.owner->close();
    if (shell)
      shell->close();
    jobs.clear();
    exts.clear();
    profile.Reset();
    env.Reset();
    DestroyWindow(h);
    return 0;
  }
  case WM_DESTROY:
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(h, msg, w, l);
}
