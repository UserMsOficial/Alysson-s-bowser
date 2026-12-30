void keyboard(Ref t) {
  EventRegistrationToken token{};
  t->c->add_AcceleratorKeyPressed(
      CB(AcceleratorKeyPressedEventHandler,
         [id = t->id](Ctrl *, ICoreWebView2AcceleratorKeyPressedEventArgs *a) {
           COREWEBVIEW2_KEY_EVENT_KIND kind;
           a->get_KeyEventKind(&kind);
           if (kind != COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN &&
               kind != COREWEBVIEW2_KEY_EVENT_KIND_SYSTEM_KEY_DOWN)
             return;
           UINT key;
           a->get_VirtualKey(&key);
           bool alt = GetKeyState(VK_MENU) < 0, shift = GetKeyState(VK_SHIFT) < 0,
                ctrl = !alt && GetKeyState(VK_CONTROL) < 0;
           if (locked)
             return;
           if (key == VK_F8) {
             a->put_Handled(TRUE);
             defer(openLog);
             return;
           }
           if (recovery)
             return;
           if (presentation && (key == VK_ESCAPE || key == VK_F11)) {
             a->put_Handled(TRUE);
             defer([] { leaveMedia(true); });
             return;
           }
           if (key == VK_F11 || (key == VK_ESCAPE && full) ||
               (ctrl && (key == VK_TAB || key == VK_PRIOR || key == VK_NEXT ||
                         wcschr(L"LTWHDJB123456789", key))) ||
               (ctrl && shift && (key == 'N' || key == 'A')) ||
               (alt && (key == VK_LEFT || key == VK_RIGHT)) || key == VK_F5) {
             a->put_Handled(TRUE);
             defer([=] {
               if (key == VK_F11 || key == VK_ESCAPE)
                 fullscreen();
               else
                 send({{"event", "key"}, {"key", key}, {"shift", shift}});
             });
           }
         }),
      &token);
}
#include <wincrypt.h>
void fetchIcon(Ref tab) {
  if (tab->id <= 0 || !tab->v)
    return;
  auto api = AS(tab->v, ICoreWebView2_15);
  if (!api)
    return;
  string page = READ(tab->v, Source);
  weak_ptr<Tab> ref = tab;
  api->GetFavicon(COREWEBVIEW2_FAVICON_IMAGE_FORMAT_PNG,
                  CB(GetFaviconCompletedHandler, [ref, page](HRESULT hr, IStream *stream) {
                    auto tab = ref.lock();
                    if (!tab || tab->dead || !stream || FAILED(hr) || READ(tab->v, Source) != page)
                      return;
                    vector<BYTE> png(65536);
                    ULONG size = 0;
                    LARGE_INTEGER start{};
                    stream->Seek(start, STREAM_SEEK_SET, nullptr);
                    if (FAILED(stream->Read(png.data(), png.size(), &size)) || size < 8 ||
                        size >= png.size())
                      return;
                    DWORD len = 0, flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
                    if (!CryptBinaryToStringA(png.data(), size, flags, nullptr, &len))
                      return;
                    string icon(len, 0);
                    if (!CryptBinaryToStringA(png.data(), size, flags, icon.data(), &len))
                      return;
                    icon.resize(len);
                    send({{"event", "icon"}, {"id", tab->id}, {"page", page}, {"png", icon}});
                  }));
}

struct PopupRequest {
  weak_ptr<Tab> opener;
  Ptr<ICoreWebView2NewWindowRequestedEventArgs> args;
  Ptr<ICoreWebView2Deferral> wait;
  string url;
  ~PopupRequest() {
    if (wait)
      wait->Complete();
  }
};
using Context = Ptr<ICoreWebView2Environment10>;
decltype(&CreateCoreWebView2EnvironmentWithOptions) startContext = nullptr;
void create(int id, string url = "", shared_ptr<PopupRequest> popup = {}, int space = 0,
            Context parent = {});
bool initWeb(Ref t) {
  auto v = t->v;
  EventRegistrationToken token{};
  weak_ptr<Tab> weak = t;
  Ptr<ICoreWebView2Settings> st;
  if (FAILED(v->get_Settings(&st)) || !st || FAILED(st->put_IsWebMessageEnabled(FALSE)) ||
      FAILED(st->put_AreHostObjectsAllowed(FALSE)) || !security::protect(v.Get(), weak))
    return false;
  if (auto s = AS(st, ICoreWebView2Settings3))
    s->put_AreBrowserAcceleratorKeysEnabled(TRUE);
  auto settings = identities_api::extract(v.Get());
  if (!settings)
    return false;
  identities_api::configure(settings, identities_api::key(t));
  if (t->space == 0 && t->id >= 0 && !profile) {
    profile = settings;
    extensions();
  }
  if (auto api = AS(v, ICoreWebView2_15))
    api->add_FaviconChanged(CB(FaviconChangedEventHandler,
                               [weak](View *, IUnknown *) {
                                 if (auto tab = weak.lock())
                                   fetchIcon(tab);
                               }),
                            &token);
  if (auto security = AS(st, ICoreWebView2Settings8))
    security->put_IsReputationCheckingRequired(TRUE);
  shield(v, weak);
  if (prefs.value("limit", 0) || prefs.value("upload", 0))
    throttle(t);
  v->add_HistoryChanged(CB(HistoryChangedEventHandler,
                           [weak](View *v, IUnknown *) {
                             auto t = weak.lock();
                             if (!t || t->loading)
                               return;
                             auto u = READ(v, Source);
                             bool changed = http(u) && u != t->lastVisit;
                             if (changed) {
                               t->lastVisit = u;
                               protection::reset(t);
                             }
                             status(t, changed);
                           }),
                        &token);
  auto navGuard = v->add_NavigationStarting(
      CB(NavigationStartingEventHandler,
         [weak](View *, ICoreWebView2NavigationStartingEventArgs *a) {
           auto t = weak.lock();
           if (!t) {
             a->put_Cancel(TRUE);
             return;
           }
           string u = READ(a, Uri);
           if (security::blockedTransport(u, t->space == 4)) {
             a->put_Cancel(TRUE);
             toast(english ? "HTTP blocked. Use HTTPS." : "HTTP bloqueado. Use HTTPS.");
             return;
           }
           if (!http(u) && u != "about:blank" && !u.starts_with("blob:https://") &&
               !u.starts_with("blob:http://")) {
             a->put_Cancel(TRUE);
             return;
           }
           if (panel_auth::isPanel(t) && !panel_auth::allowed(u)) {
             a->put_Cancel(TRUE);
             BOOL user = FALSE, redirect = TRUE;
             a->get_IsUserInitiated(&user);
             a->get_IsRedirected(&redirect);
             if (t->id == -1 && http(u) && user && !redirect &&
                 domain(READ(t->v, Source)) == "chatgpt.com")
               send({{"event", "popup"}, {"url", u}});
             else
               toast(english ? "Sign-in provider unavailable in the panel."
                             : "O provedor não permite este acesso no painel.");
             return;
           }
           auto site = domain(u);
           if (locked && !t->loading) {
             a->put_Cancel(TRUE);
             return;
           }
           if (t->site != site) {
             purgeSite(t, site);
             t->site = site;
           }
           protection::reset(t);
           protection::cookies(t);
           if (!t->requested)
             t->requested = GetTickCount64();
           t->loading = true;
           status(t);
         }),
      &token);
  if (FAILED(navGuard))
    return false;
  v->add_NavigationCompleted(CB(NavigationCompletedEventHandler,
                                [weak](View *, ICoreWebView2NavigationCompletedEventArgs *a) {
                                  if (auto t = weak.lock()) {
                                    BOOL ok = 0;
                                    a->get_IsSuccess(&ok);
                                    t->loading = false;
                                    if (ok)
                                      t->lastVisit = READ(t->v, Source);
                                    status(t, ok);
                                    if (t->requested && t->space < 4 && !priv && !recovery)
                                      trace("Navegacao id=" + to_string(t->id) +
                                            " ms=" + to_string(GetTickCount64() - t->requested) +
                                            " sucesso=" + to_string(ok));
                                    t->requested = 0;
                                  }
                                }),
                             &token);
  v->add_SourceChanged(CB(SourceChangedEventHandler,
                          [weak](View *, ICoreWebView2SourceChangedEventArgs *) {
                            if (auto t = weak.lock())
                              status(t);
                          }),
                       &token);
  v->add_DocumentTitleChanged(CB(DocumentTitleChangedEventHandler,
                                 [weak](View *, IUnknown *) {
                                   if (auto t = weak.lock())
                                     status(t);
                                 }),
                              &token);
  v->add_NewWindowRequested(
      CB(NewWindowRequestedEventHandler,
         [weak](View *, ICoreWebView2NewWindowRequestedEventArgs *a) {
           a->put_Handled(TRUE);
           BOOL user = FALSE;
           a->get_IsUserInitiated(&user);
           auto t = weak.lock();
           auto u = READ(a, Uri);
           if (locked || !user || !t || t->dead || t->retired)
             return;
           if (panel_auth::isPanel(t) && !panel_auth::allowed(u)) {
             if (t->id == -1 && http(u) && domain(READ(t->v, Source)) == "chatgpt.com")
               send({{"event", "popup"}, {"url", u}});
             return;
           }
           if (t->id == 0 || recovery)
             return;
           if (!http(u) && u != "about:blank" && !u.empty() && !u.starts_with("blob:https://") &&
               !u.starts_with("blob:http://"))
             return;
           auto request = make_shared<PopupRequest>();
           request->opener = t;
           request->args = a;
           request->url = u;
           if (FAILED(a->GetDeferral(&request->wait)) || !request->wait) {
             toast("Não foi possível abrir a nova aba.");
             return;
           }
           // Hand WebView2 a fresh controller. Replaying just the URL loses POST data,
           // the original navigation context and blob references.
           defer([weak, request] {
             auto tab = weak.lock();
             if (closing || !tab || tab->dead || tab->retired)
               return;
             static int nextPopup = 1000000000;
             create(++nextPopup, "", request, panel_auth::popupSpace(tab), tab->context);
           });
         }),
      &token);
  v->add_WindowCloseRequested(CB(WindowCloseRequestedEventHandler,
                                 [weak](View *, IUnknown *) {
                                   if (auto t = weak.lock(); t && !t->retired)
                                     send({{"event", "close"}, {"id", t->id}});
                                 }),
                              &token);
  v->add_ContainsFullScreenElementChanged(
      CB(ContainsFullScreenElementChangedEventHandler,
         [weak](View *v, IUnknown *) { defer([weak] { syncMedia(weak); }); }),
      &token);
  if (auto a = AS(v, ICoreWebView2_4))
    a->add_DownloadStarting(CB(DownloadStartingEventHandler,
                               [weak](View *, ICoreWebView2DownloadStartingEventArgs *args) {
                                 if (auto t = weak.lock(); t && !t->dead && !t->retired)
                                   startDownload(t, args);
                                 else
                                   args->put_Cancel(TRUE);
                               }),
                            &token);
  if (auto a = AS(v, ICoreWebView2_8))
    a->put_IsMuted(FALSE);
  t->c->put_ZoomFactor(prefs.value("zoom", 100) / 100.);
  preconnect(t);
  if (!t->pending.empty())
    v->Navigate(wide(t->pending).c_str());
  return true;
}
