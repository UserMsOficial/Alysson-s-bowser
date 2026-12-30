void wallpaper() {
  string uri;
  fs::path file = base / L"wall";
  if (fs::exists(file) && fs::file_size(file) <= 8388608) {
    ifstream f(file, ios::binary);
    string b((istreambuf_iterator<char>(f)), {});
    DWORD n = 0;
    auto ptr = (BYTE *)b.data();
    DWORD flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    if (CryptBinaryToStringA(ptr, b.size(), flags, nullptr, &n)) {
      string s(n, 0);
      CryptBinaryToStringA(ptr, b.size(), flags, s.data(), &n);
      s.resize(n);
      uri = "data:image/" + saved.value("format", "png") + ";base64," + s;
    }
  }
  send({{"event", "wall"}, {"uri", uri}});
}
constexpr auto internalUrl = "https://aether.invalid/index.html";
namespace updates {
string digest(const string &);
string hex(const string &);
} // namespace updates
void initShell() {
  auto v = shell->v;
  Ptr<ICoreWebView2Settings> s;
  if (!checked("Configuracao da interface", v->get_Settings(&s)) || !s) {
    failed("Settings");
    return;
  }
  s->put_AreDevToolsEnabled(FALSE);
  s->put_AreDefaultContextMenusEnabled(FALSE);
  s->put_IsZoomControlEnabled(FALSE);
  s->put_IsStatusBarEnabled(FALSE);
  s->put_AreHostObjectsAllowed(FALSE);
  s->put_IsScriptEnabled(TRUE);
  s->put_IsWebMessageEnabled(TRUE);
  if (auto a = AS(s, ICoreWebView2Settings3))
    a->put_AreBrowserAcceleratorKeysEnabled(FALSE);
  EventRegistrationToken token{};
  v->add_NewWindowRequested(
      CB(NewWindowRequestedEventHandler,
         [](View *, ICoreWebView2NewWindowRequestedEventArgs *a) { a->put_Handled(TRUE); }),
      &token);
  auto html = make_shared<string>(resource(101));
  trace("Recurso 101 bytes=" + to_string(html->size()));
  if (updates::hex(updates::digest(*html + resource(103) + resource(104) + resource(106) +
                                   resource(107))) != resource(105)) {
    failed("Integridade dos recursos");
    return;
  }
  if (html->empty()) {
    failed("HTML ausente");
    return;
  }
  HRESULT hr = v->add_NavigationStarting(CB(NavigationStartingEventHandler,
                                            [](View *, ICoreWebView2NavigationStartingEventArgs *a) {
                                              if (READ(a, Uri) != internalUrl) {
                                                a->put_Cancel(TRUE);
                                                trace("Navegacao externa bloqueada na interface");
                                              } else
                                                trace("Inicio da navegacao interna");
                                            }),
                                         &token);
  if (!checked("Filtro de navegacao", hr)) {
    failed("Filtro");
    return;
  }
  hr = v->add_WebResourceRequested(
      CB(WebResourceRequestedEventHandler,
         [html](View *, ICoreWebView2WebResourceRequestedEventArgs *a) {
           Ptr<ICoreWebView2WebResourceRequest> req;
           a->get_Request(&req);
           if (!req || READ(req, Uri) != internalUrl)
             return;
           Ptr<IStream> stream;
           stream.Attach(SHCreateMemStream((const BYTE *)html->data(), (UINT)html->size()));
           if (!stream) {
             failed("Memoria para HTML");
             return;
           }
           Ptr<ICoreWebView2WebResourceResponse> res;
           auto hr = env->CreateWebResourceResponse(
               stream.Get(), 200, L"OK",
               L"Content-Type: text/html; charset=utf-8\r\nCache-Control: "
               L"no-store\r\nX-Content-Type-Options: nosniff",
               &res);
           if (!checked("Criar resposta local", hr) ||
               !checked("Entregar HTML", a->put_Response(res.Get())))
             failed("Resposta HTML");
         }),
      &token);
  if (!checked("Evento de recurso", hr) ||
      !checked("Registrar rota interna",
               v->AddWebResourceRequestedFilter(L"https://aether.invalid/*",
                                                COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL))) {
    failed("Rota local");
    return;
  }
  v->add_NavigationCompleted(CB(NavigationCompletedEventHandler,
                                [](View *, ICoreWebView2NavigationCompletedEventArgs *a) {
                                  BOOL ok = FALSE;
                                  COREWEBVIEW2_WEB_ERROR_STATUS reason{};
                                  a->get_IsSuccess(&ok);
                                  a->get_WebErrorStatus(&reason);
                                  trace("Documento interno sucesso=" + to_string(ok) +
                                        " erro=" + to_string(reason));
                                  if (!ok)
                                    failed("Navegacao da interface");
                                }),
                             &token);
  hr = v->add_WebMessageReceived(
      CB(WebMessageReceivedEventHandler,
         [](View *view, ICoreWebView2WebMessageReceivedEventArgs *a) {
           if (READ(view, Source) != internalUrl || READ(a, Source) != internalUrl) {
             trace("Mensagem de origem inesperada recusada");
             return;
           }
           J data = J::parse(READ(a, WebMessageAsJson), nullptr, false);
           if (data.is_object() && data.contains("cmd") && data["cmd"].is_string())
             defer([data = move(data)] {
               if (shell && shell->v && READ(shell->v, Source) == internalUrl)
                 command(data);
             });
         }),
      &token);
  if (!checked("Canal de mensagens", hr)) {
    failed("Mensagens");
    return;
  }
  if (!checked("Navegar para interface", v->Navigate(wide(internalUrl).c_str())))
    failed("Navigate");
}
