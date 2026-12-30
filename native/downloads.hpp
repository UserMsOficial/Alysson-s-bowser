// DownloadStarting is deferred so the native save dialog never runs inside a WebView2 callback.
using StartArgs = ICoreWebView2DownloadStartingEventArgs;
using Reason = COREWEBVIEW2_DOWNLOAD_INTERRUPT_REASON;
using State = COREWEBVIEW2_DOWNLOAD_STATE;
string reasonText(Reason r) {
  switch (r) {
#define WHY(name, msg)                                                                                  \
  case COREWEBVIEW2_DOWNLOAD_INTERRUPT_REASON_##name:                                                   \
    return msg
    WHY(FILE_ACCESS_DENIED, "A pasta não permite gravação. Escolha outro local.");
    WHY(FILE_NO_SPACE, "Espaço insuficiente no disco.");
    WHY(FILE_NAME_TOO_LONG, "Escolha um nome ou caminho mais curto.");
    WHY(FILE_TOO_LARGE, "O arquivo excede o tamanho permitido pelo disco.");
    WHY(FILE_MALICIOUS,
        "O SmartScreen sinalizou o arquivo. Confira o histórico de proteção do Windows.");
    WHY(FILE_BLOCKED_BY_POLICY,
        "O Windows ou uma política do dispositivo bloqueou o arquivo. Confira o histórico de proteção.");
    WHY(FILE_SECURITY_CHECK_FAILED, "O Windows não conseguiu concluir a verificação de segurança.");
    WHY(FILE_FAILED, "Não foi possível gravar o arquivo. Escolha outra pasta.");
    WHY(FILE_TRANSIENT_ERROR, "Falha temporária ao gravar o arquivo.");
    WHY(FILE_TOO_SHORT, "O arquivo recebido está incompleto.");
    WHY(FILE_HASH_MISMATCH, "A integridade do arquivo não pôde ser confirmada.");
    WHY(NETWORK_FAILED, "O WebView2 não conseguiu concluir a transferência.");
    WHY(NETWORK_TIMEOUT, "O servidor demorou para responder.");
    WHY(NETWORK_DISCONNECTED, "Conexão interrompida.");
    WHY(NETWORK_SERVER_DOWN, "Servidor indisponível.");
    WHY(NETWORK_INVALID_REQUEST, "Solicitação de download inválida.");
    WHY(SERVER_FAILED, "O servidor não conseguiu enviar o arquivo.");
    WHY(SERVER_NO_RANGE, "O servidor não aceita retomada. Inicie novamente no site.");
    WHY(SERVER_BAD_CONTENT, "O servidor não retornou um arquivo válido.");
    WHY(SERVER_UNAUTHORIZED, "Entre na conta no site de origem e tente novamente.");
    WHY(SERVER_CERTIFICATE_PROBLEM, "O certificado do servidor não pôde ser validado.");
    WHY(SERVER_FORBIDDEN, "O site recusou o download. Verifique seu acesso.");
    WHY(SERVER_UNEXPECTED_RESPONSE, "Resposta inesperada do servidor.");
    WHY(SERVER_CONTENT_LENGTH_MISMATCH, "O tamanho recebido não corresponde ao esperado.");
    WHY(SERVER_CROSS_ORIGIN_REDIRECT, "O servidor redirecionou para outra origem.");
    WHY(USER_CANCELED, "Cancelado pelo usuário.");
    WHY(USER_SHUTDOWN, "O navegador ou a aba foi fechado.");
    WHY(USER_PAUSED, "Transferência pausada.");
    WHY(DOWNLOAD_PROCESS_CRASHED, "Falha no processo de transferência.");
#undef WHY
  default:
    return "O motor não informou o motivo.";
  }
}
bool pendingDownload(const Ref &t) {
  for (auto &j : jobs)
    if (j.owner == t) {
      State s{};
      BOOL can = FALSE;
      j.op->get_State(&s);
      j.op->get_CanResume(&can);
      if (s == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS || can)
        return true;
    }
  return false;
}
void downloads() {
  J rows = J::array();
  bool busy = false, dirty = false;
  int k = 0, slots = clamp(prefs.value("queue", 3), 1, 20);
  for (auto &j : jobs) {
    State s{};
    if (SUCCEEDED(j.op->get_State(&s)) && s == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS && !j.queued)
      --slots;
  }
  vector<Ref> release;
  for (auto &j : jobs) {
    auto op = j.op;
    State s{};
    Reason reason{};
    BOOL can = FALSE;
    INT64 n = 0, total = 0;
    if (FAILED(op->get_State(&s))) {
      ++k;
      continue;
    }
    op->get_BytesReceived(&n);
    op->get_TotalBytesToReceive(&total);
    bool going = s == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS;
    bool done = s == COREWEBVIEW2_DOWNLOAD_STATE_COMPLETED;
    if (!going && !done) {
      op->get_InterruptReason(&reason);
      op->get_CanResume(&can);
    }
    bool paused = reason == COREWEBVIEW2_DOWNLOAD_INTERRUPT_REASON_USER_PAUSED;
    bool canceled = reason == COREWEBVIEW2_DOWNLOAD_INTERRUPT_REASON_USER_CANCELED;
    bool blocked = reason == COREWEBVIEW2_DOWNLOAD_INTERRUPT_REASON_FILE_MALICIOUS ||
                   reason == COREWEBVIEW2_DOWNLOAD_INTERRUPT_REASON_FILE_BLOCKED_BY_POLICY ||
                   reason == COREWEBVIEW2_DOWNLOAD_INTERRUPT_REASON_FILE_SECURITY_CHECK_FAILED;
    if (blocked)
      can = FALSE;
    bool storeFailure =
        !j.listing.empty() && reason == COREWEBVIEW2_DOWNLOAD_INTERRUPT_REASON_NETWORK_FAILED;
    string state = blocked    ? "Bloqueado"
                   : going    ? "Baixando"
                   : done     ? "Concluído"
                   : paused   ? "Pausado"
                   : canceled ? "Cancelado"
                              : "Interrompido";
    string detail = (!going && !done && !paused && !canceled) ? reasonText(reason) : "";
    if (storeFailure)
      detail = "A instalação pelo botão da loja falhou. Use Instalar extensão do Aether.";
    else if (!blocked && !detail.empty() && j.store)
      detail += " Na Chrome Web Store, use Instalar extensão na barra do navegador. Para pacotes "
                "locais, use Importar arquivo.";
    if (j.queued && can && slots > 0 && SUCCEEDED(op->Resume())) {
      --slots;
      j.queued = false;
    }
    if (j.queued && can)
      state = "Na fila";
    if (j.last != state) {
      dirty = true;
      if (done && !j.temporary)
        notifyFile();
      j.last = state;
      if (!priv && !j.ephemeral)
        trace("Download " + to_string(k) + " estado=" + state + " motivo=" + to_string((int)reason) +
              " bytes=" + to_string(n));
      if (storeFailure) {
        toast("A loja interrompeu o download. Use Instalar extensão.");
        auto page = j.listing;
        defer([page] {
          if (priv || closing || store::active() || !tabs.count(active))
            return;
          auto t = tabs.at(active);
          if (t->space != 0 || !t->v || crx3::listing(READ(t->v, Source)) != crx3::listing(page))
            return;
          if (MessageBoxW(win,
                          english
                              ? L"Store download failed. Try the Aether extension installer and review "
                                L"permissions?"
                              : L"A loja não concluiu a transferência. Usar o instalador de extensões "
                                L"do Aether? Você poderá revisar as permissões antes de instalar.",
                          brand, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES)
            store::start(page);
        });
      } else if (!detail.empty())
        toast((blocked ? string("Download bloqueado • ") : string("Download interrompido • ")) +
              reasonText(reason));
      else if (done)
        toast("Download concluído");
      else if (going)
        toast("Download iniciado • Ctrl+J");
    }
    if (j.package && done) {
      auto package = move(j.package);
      // Import on the UI queue; the downloaded package is removed after extraction,
      // even if the user cancels the permission prompt.
      defer([package] {
        if (!closing)
          addExtFile(package->file, true);
      });
    } else if (j.package && !going && !can) {
      j.package.reset();
    }
    if (!going && !can && j.owner) {
      if (j.owner->retired)
        release.push_back(j.owner);
      j.owner.reset();
    }
    auto now = GetTickCount64();
    busy |= going;
    if (!j.time || now - j.time >= 500 || !going) {
      j.speed = j.time && now > j.time && going ? max(0LL, n - j.prev) * 1000 / (now - j.time) : 0;
      j.prev = n;
      j.time = now;
    }
    string path = READ(op, ResultFilePath);
    if (!path.empty())
      j.path = path;
    rows.push_back({{"id", k++},
                    {"path", j.path},
                    {"url", j.url},
                    {"date", j.date},
                    {"n", n},
                    {"total", total},
                    {"rate", j.speed},
                    {"can", bool(can)},
                    {"state", state},
                    {"detail", detail},
                    {"reason", int(reason)},
                    {"extension", storeFailure},
                    {"temporary", j.temporary},
                    {"ephemeral", j.ephemeral}});
  }
  for (auto &t : release)
    if (!t->dead && !pendingDownload(t))
      t->close();
  records = rows;
  if (dirty)
    persistTransfers();
  J combined = previous;
  for (auto &r : rows)
    if (r["temporary"] != true)
      combined.push_back(r);
  for (size_t i = combined.size() > 80 ? combined.size() - 80 : 0; i < combined.size(); ++i)
    combined[i]["bmp"] = typeBitmap(combined[i].value("path", ""));
  send({{"event", "jobs"}, {"items", combined}});
  if (busy)
    SetTimer(win, 3, 1000, nullptr);
  else
    KillTimer(win, 3);
}
struct SaveRequest {
  Ptr<StartArgs> args;
  Ptr<ICoreWebView2Deferral> wait;
  bool accept = false;
  ~SaveRequest() {
    if (!accept)
      args->put_Cancel(TRUE);
    if (wait)
      wait->Complete();
  }
};
HRESULT chooseFile(const fs::path &suggested, fs::path &output) {
  Ptr<IFileSaveDialog> d;
  HRESULT hr = CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d));
  if (FAILED(hr))
    return hr;
  DWORD flags = 0;
  d->GetOptions(&flags);
  hr = d->SetOptions((flags & ~FOS_OVERWRITEPROMPT) | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST |
                     FOS_NOREADONLYRETURN | FOS_DONTADDTORECENT);
  if (FAILED(hr))
    return hr;
  d->SetTitle(L"Salvar como");
  auto name = suggested.filename().wstring();
  if (name.empty())
    name = L"download";
  d->SetFileName(name.c_str());
  auto ext = suggested.extension().wstring();
  if (ext.size() > 1 && ext.size() < 20)
    d->SetDefaultExtension(ext.c_str() + 1);
  fs::path initial = wide(prefs.value("folder", ""));
  error_code ec;
  if (initial.empty() || !fs::is_directory(initial, ec))
    initial = suggested.parent_path();
  Ptr<IShellItem> folder;
  if (!initial.empty() &&
      SUCCEEDED(SHCreateItemFromParsingName(initial.c_str(), nullptr, IID_PPV_ARGS(&folder))))
    d->SetFolder(folder.Get());
  if (FAILED(hr = d->Show(win)))
    return hr;
  Ptr<IShellItem> item;
  PWSTR p = nullptr;
  if (FAILED(hr = d->GetResult(&item)) || FAILED(hr = item->GetDisplayName(SIGDN_FILESYSPATH, &p)))
    return hr;
  output = p;
  CoTaskMemFree(p);
  return output.is_absolute() ? S_OK : E_INVALIDARG;
}
void trackTransfer(Ref owner, Ptr<Job> op, bool store, const string &source, const fs::path &target,
                   shared_ptr<ExtensionDownload> package) {
  Transfer j;
  if (!priv && owner->space == 0 && !crx3::listing(source).empty() && owner->id > 0)
    j.listing = source;
  j.ephemeral = owner->space >= 4 || owner->id == -1;
  j.temporary = bool(package);
  j.package = package;
  j.op = op;
  j.date = stamp();
  j.owner = owner;
  j.path = utf(target.wstring());
  j.store = store;
  auto url = READ(op, Uri);
  if (http(url) && url.size() < 8192)
    j.url = url;
  EventRegistrationToken token{};
  op->add_StateChanged(CB(StateChangedEventHandler, [](Job *, IUnknown *) { defer(downloads); }),
                       &token);
  int count = 0;
  for (auto &other : jobs) {
    State s{};
    if (SUCCEEDED(other.op->get_State(&s)) && s == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS)
      ++count;
  }
  if (!store && count >= prefs.value("queue", 3))
    defer([op] {
      for (auto &j : jobs)
        if (j.op.Get() == op.Get())
          j.queued = SUCCEEDED(op->Pause());
      downloads();
    });
  jobs.push_back(move(j));
}
void startDownload(Ref owner, StartArgs *a) {
  auto req = make_shared<SaveRequest>();
  req->args = a;
  Ptr<Job> op;
  if (FAILED(a->get_DownloadOperation(&op)) || !op) {
    req->accept = true;
    trace("WebView2: usando fluxo nativo de download");
    return;
  }
  auto source = READ(owner->v, Source);
  if (security::blockedTransport(READ(op, Uri), owner->space == 4)) {
    a->put_Cancel(TRUE);
    toast(english ? "HTTP download blocked." : "Download HTTP bloqueado.");
    return;
  }
  bool store = source.starts_with("https://chromewebstore.google.com/") ||
               source.starts_with("https://addons.opera.com/") ||
               source.starts_with("https://microsoftedge.microsoft.com/addons/");
  bool ask = prefs.value("askDownload", true);
  trace(string("Download recebido. Seletor=") + (ask ? "sim" : "nao") + (store ? " loja" : " arquivo"));
  if (!ask && !store && !prefs.value("sortFiles", false)) {
    // No custom picker or redirection. Do not hold a deferral for ordinary downloads.
    req->accept = true;
    trackTransfer(owner, op, false, source, wide(READ(a, ResultFilePath)), {});
    defer(downloads);
    return;
  }
  if (FAILED(a->GetDeferral(&req->wait)) || !req->wait) {
    req->accept = true;
    trace("WebView2: seletor nativo");
    return;
  }
  defer([req, op, owner, store, ask, source]() mutable {
    if (!panel_auth::live(owner))
      return;
    fs::path target = wide(READ(req->args, ResultFilePath));
    if (!store && prefs.value("sortFiles", false))
      target = category(target);
    shared_ptr<ExtensionDownload> package;
    auto suffix = target.extension().wstring();
    if (!suffix.empty())
      CharLowerBuffW(suffix.data(), suffix.size());
    // Redirect only archive downloads initiated on known extension catalog pages.
    // WebView2 still decides whether the transfer is allowed; no security bypass.
    if (store && !priv && owner->space == 0 &&
        (suffix == L".crx" || suffix == L".nex" || suffix == L".zip")) {
      GUID guid{};
      wchar_t str[64]{};
      if (FAILED(CoCreateGuid(&guid)) || !StringFromGUID2(guid, str, 64)) {
        toast("Não foi possível preparar a transferência.");
        return;
      }
      try {
        auto dir = base / L"ExtensionDownloads";
        fs::create_directories(dir);
        auto root = dir / str;
        if (!fs::create_directory(root))
          throw runtime_error("download root");
        package = make_shared<ExtensionDownload>();
        package->root = root;
        package->file = root / (wstring(L"extension") + suffix);
        auto hr = req->args->put_ResultFilePath(package->file.c_str());
        if (FAILED(hr)) {
          checked("Destino temporario", hr);
          toast("Não foi possível preparar o download da extensão.");
          return;
        }
        target = package->file;
      } catch (...) {
        toast("Não foi possível preparar o download da extensão.");
        return;
      }
    } else if (ask || !store) {
      fs::path output = target;
      auto hr = ask ? chooseFile(target, output) : S_OK;
      if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
        trace("Salvar como cancelado");
        return;
      }
      if (FAILED(hr)) {
        checked("Salvar como", hr);
        toast("Não foi possível abrir a janela Salvar como.");
        return;
      }
      error_code ec;
      if (fs::exists(output, ec)) {
        auto chosen = output;
        int index = 1;
        while (index <= 9999 && fs::exists(output, ec) && !ec)
          output = chosen.parent_path() / (chosen.stem().wstring() + L" (" + to_wstring(index++) + L")" +
                                           chosen.extension().wstring());
        if (ec || index > 9999) {
          toast("Escolha outro nome de arquivo.");
          return;
        }
        toast("O arquivo existente foi preservado. A cópia terá um número no nome.");
      }
      if (ec) {
        toast("Não foi possível verificar a pasta escolhida.");
        return;
      }
      if (FAILED(hr = req->args->put_ResultFilePath(output.c_str()))) {
        checked("Destino recusado", hr);
        toast("Não foi possível salvar neste local.");
        return;
      }
      target = output;
    }
    // Keep WebView2's built-in security and confirmation UI available.
    if (!panel_auth::live(owner))
      return;
    trackTransfer(owner, op, store, source, target, package);
    req->accept = true;
    req.reset();
    defer(downloads);
  });
}
