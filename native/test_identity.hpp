// Runs with an empty, disposable UDF. Use the same paths as Settings, even for closed identities.
namespace profile_test {
using namespace identities_api;
void visit(int phase, int n, Done completed) {
  constexpr int ids[] = {0, 1, 2, 3, panel};
  if (n == 5) {
    if (phase == 2) {
      completed(true);
      return;
    }
    start(phase == 0 ? 2 : all, COREWEBVIEW2_BROWSING_DATA_KINDS_ALL_SITE, [phase, completed](bool ok) {
      if (!ok) {
        completed(false);
        return;
      }
      visit(phase + 1, 0, completed);
    });
    return;
  }
  int index = ids[n];
  withProfile(
      index,
      [phase, index](Profile p, Done done) {
        Ptr<ICoreWebView2CookieManager> cm;
        if (FAILED(p->get_CookieManager(&cm)) || !cm || READ(p, ProfileName) != utf(name(index))) {
          done(false);
          return;
        }
        if (phase == 0) {
          Ptr<ICoreWebView2Cookie> c;
          if (FAILED(cm->CreateCookie(L"aether_test", L"ok", L"identity.example", L"/", &c)) ||
              FAILED(c->put_Expires(double(time(nullptr) + 600))) ||
              FAILED(cm->AddOrUpdateCookie(c.Get()))) {
            done(false);
            return;
          }
        }
        bool expected = phase == 0 || (phase == 1 && index != 2);
        auto hr = cm->GetCookies(
            L"https://identity.example/",
            CB(GetCookiesCompletedHandler, [expected, done](HRESULT h, ICoreWebView2CookieList *list) {
              UINT n = 0;
              done(SUCCEEDED(h) && list && SUCCEEDED(list->get_Count(&n)) && n == (expected ? 1U : 0U));
            }));
        if (FAILED(hr))
          done(false);
      },
      [phase, n, index, completed](bool ok) {
        if (!ok) {
          cerr << "Identity clear failed: phase " << phase << " scope " << index << endl;
          completed(false);
          return;
        }
        visit(phase, n + 1, completed);
      });
}
void regressions(const J &cfg, const string &meta, const string &sig, const string &bytes) {
  using namespace updates;
  require(targets(all) == vector<int>({0, 1, 2, 3, panel, isolated}) && targets(6).empty() &&
          !kindFor("unknown"));
  auto t = make_shared<Tab>();
  t->id = -1;
  require(panel_auth::popupSpace(t) == panel && wstring(name(panel)) == L"Assistant");
  for (auto url :
       {"https://auth.openai.com/", "https://accounts.google.com/login",
        "https://login.microsoftonline.com/", "https://appleid.apple.com/auth", "about:blank"})
    require(panel_auth::allowed(url));
  for (auto url :
       {"https://chatgpt.com.invalid/", "http://accounts.google.com/", "https://login.live.com:8443/"})
    require(!panel_auth::allowed(url));
  require(!panel_auth::live(t));
  cout << "Panel OAuth routing and lifetime OK" << endl;
  auto info = J::parse(meta);
  int version = info.at("build");
  J pending = {{"meta", meta}, {"sig", J::array()}};
  for (unsigned char ch : sig)
    pending["sig"].push_back(int(ch));
  require(writeJson(base / L"pending-update.json", pending));
  exe = base / L"Aether.exe";
  for (int mode : {1, 2}) {
    priv = mode == 1;
    recovery = mode == 2;
    loadChannel();
    release = {{"build", version - 1}};
    require(channel == cfg && knownUpdate());
  }
  priv = false;
  recovery = false;
  event("available");
  require(locked);
  event("error");
  require(!locked);
  event("available");
  later();
  require(!locked && postponed(version) && !postponed(version + 1) && !knownUpdate());
  dismissed = 0;
  require(!knownUpdate());
  fs::remove(base / L"later.txt");
  pending["sig"][0] = (pending["sig"][0].get<int>() + 1) % 256;
  require(writeJson(base / L"pending-update.json", pending) && !knownUpdate());
  fs::remove(base / L"pending-update.json");
  cout << "Postponement, failure recovery, private and recovery signed channel OK" << endl;
  bool extracted = false;
  auto fetch = [&](const J &entry, const fs::path &root) {
    extracted = true;
    require(entry == info && root == base);
    return bytes;
  };
  require(payloadForMaintenance(info, true, base, {}, fetch) == bytes && extracted);
  auto bad = info;
  bad[hashField] = "bad";
  bool rejected = false;
  try {
    payloadForMaintenance(bad, true, base, {},
                          [](const J &, const fs::path &) { return string("MZinvalid"); });
  } catch (...) {
    rejected = true;
  }
  require(rejected);
  cout << "Elevated payload selection and hash rejection OK" << endl;
  portability::Credentials vault;
  auto [added, ignored] = portability::parseCsv("\xef\xbb\xbf"
                                                "name,url,username,password\r\nSite,https://example.org/"
                                                "path,test,\"local,demo\"\"42\"\r\nSite,https://"
                                                "example.org,test,dup\nLocal,http://test,other,ignored",
                                                vault);
  require(added == 1 && ignored == 2 &&
          vault.data.at("https://example.org").at("test") == "local,demo\"42" && vault.save());
  require(readSmall(portability::vaultPath(), 10000).find("local,demo") == string::npos);
  portability::Credentials restored;
  restored.load();
  require(restored.data == vault.data);
  fs::remove(portability::vaultPath());
  bool failed = false;
  try {
    portability::parseCsv("url,username,password\nhttps://a.example,j,\"truncated", vault);
  } catch (...) {
    failed = true;
  }
  require(failed);
  auto markup =
      portability::html(J::array({{{"title", "A <B> & C"}, {"url", "https://example.org/?p=1&x=2"}},
                                  {{"url", "file:///ignored"}}}));
  require(markup.find("A &lt;B&gt; &amp; C") != string::npos && markup.find("file:") == string::npos);
  cout << "Local CSV, DPAPI vault and HTML export OK" << endl;
}
} // namespace profile_test
