// Console target for Windows CI only. Test profiles and updates use disposable folders.
#include "main.cpp"
#include <iostream>
#include "test_identity.hpp"
#include "test_accounts.hpp"
bool runtimeTest(const fs::path &folder) {
  using namespace updates;
  if (checkRuntime() != 0) {
    cout << "No compatible WebView2 on runner; activation untested" << endl;
    return false;
  }
  require(SUCCEEDED(OleInitialize(nullptr)));
  auto path = fs::absolute("WebView2Loader.dll");
  auto dll = LoadLibraryEx(path.c_str(), nullptr,
                           LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
  auto start = (decltype(&CreateCoreWebView2EnvironmentWithOptions))GetProcAddress(
      dll, "CreateCoreWebView2EnvironmentWithOptions");
  require(start != nullptr);
  win = CreateWindowW(L"STATIC", L"Isolated extension check", WS_OVERLAPPEDWINDOW, 0, 0, 640, 480,
                      nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
  require(win);
  Ptr<Ctrl> ctrl;
  bool ok = false;
  auto tab = make_shared<Tab>();
  tab->id = 1;
  const bool files = folder.filename() == "downloads";
  base = folder.parent_path();
  int stage = 0;
  bool cookieOK = false;
  Ptr<ICoreWebView2CookieManager> cm;
  auto status = [](HRESULT hr) {
    if (FAILED(hr)) {
      cerr << "WebView2 HRESULT " << std::hex << hr << endl;
      PostQuitMessage(1);
      return false;
    }
    return true;
  };
  auto opts = new Options;
  auto result = start(
      nullptr, (folder.parent_path() / L"profile").c_str(), opts,
      CB(CreateCoreWebView2EnvironmentCompletedHandler, [&](HRESULT hr, Env *e) {
        if (!status(hr))
          return;
        env = AS(e, ICoreWebView2Environment10);
        if (!env) {
          PostQuitMessage(1);
          return;
        }
        status(env->CreateCoreWebView2Controller(
            win, CB(CreateCoreWebView2ControllerCompletedHandler, [&](HRESULT hr, Ctrl *cc) {
              if (!status(hr))
                return;
              ctrl = cc;
              Ptr<View> view;
              ctrl->get_CoreWebView2(&view);
              auto v = AS(view, ICoreWebView2_13);
              Ptr<ICoreWebView2Profile> p;
              if (!v || !status(v->get_Profile(&p))) {
                PostQuitMessage(1);
                return;
              }
              profile = AS(p, ICoreWebView2Profile7);
              if (!profile) {
                PostQuitMessage(1);
                return;
              }
              if (files) {
                prefs["askDownload"] = false;
                prefs["folder"] = utf(folder.wstring());
                privacy();
                tab->c = cc;
                tab->v = view;
                tab->host = win;
                require(initWeb(tab));
                Ptr<ICoreWebView2Settings> settings;
                view->get_Settings(&settings);
                BOOL on = TRUE;
                require(settings && SUCCEEDED(settings->get_AreHostObjectsAllowed(&on)) && !on);
                require(SUCCEEDED(settings->get_IsWebMessageEnabled(&on)) && !on);
                require(SUCCEEDED(profile->get_IsGeneralAutofillEnabled(&on)) && !on);
                require(SUCCEEDED(profile->get_IsPasswordAutosaveEnabled(&on)) && !on);
                cout << "WebView2 messaging, host objects, autofill and password defaults OK" << endl;
                ctrl->put_Bounds({0, 0, 640, 480});
                ctrl->put_IsVisible(TRUE);
                ShowWindow(win, SW_SHOWNOACTIVATE);
                active = 1;
                RECT before{}, after{};
                GetWindowRect(win, &before);
                if (!showMedia(tab) || !presentation || full) {
                  PostQuitMessage(1);
                  return;
                }
                HWND parent = nullptr;
                ctrl->get_ParentWindow(&parent);
                if (parent != presentation) {
                  PostQuitMessage(1);
                  return;
                }
                leaveMedia(false);
                ctrl->get_ParentWindow(&parent);
                GetWindowRect(win, &after);
                if (parent != win || !EqualRect(&before, &after) || presentation || full) {
                  PostQuitMessage(1);
                  return;
                }
                ctrl->put_Bounds({0, 0, 640, 480});
                auto snapshot = memorySnapshot(true);
                if (!snapshot.bytes || snapshot.rows.empty()) {
                  PostQuitMessage(1);
                  return;
                }
                cout << "Media host, frame restoration and RAM sampling OK" << endl;
                prefs["shield"] = false;interception(tab);require(!tab->interception);
                prefs["shield"] = true;interception(tab);require(tab->interception!=0);
                cout<<"Shield filter disabled and enabled OK"<<endl;
                extraRules.insert("blocked.invalid");
                auto site = folder.parent_path() / L"site";
                fs::create_directory(site);
                ofstream html(site / "index.html");
                html << R"HTML(<!doctype html><title>File test</title><body><script>
     const img=new Image;img.src="https://blocked.invalid/banner.png";document.body.append(img);
     const link=document.createElement('a');
     link.href=URL.createObjectURL(new Blob(['Aether transfer'],{type:'text/plain'}));
     link.download='ordinary.txt';document.body.append(link);setTimeout(()=>link.click(),500)
    </script></body>)HTML";
                html.close();
                auto host = AS(view, ICoreWebView2_3);
                if (!host) {
                  PostQuitMessage(1);
                  return;
                }
                status(host->SetVirtualHostNameToFolderMapping(
                    L"files.example", site.c_str(), COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY));
                EventRegistrationToken token{};
                view->add_NavigationCompleted(
                    CB(NavigationCompletedEventHandler,
                       [](View *, ICoreWebView2NavigationCompletedEventArgs *a) {
                         BOOL success = 0;
                         a->get_IsSuccess(&success);
                         COREWEBVIEW2_WEB_ERROR_STATUS err{};
                         a->get_WebErrorStatus(&err);
                         cout << "Navigation completed: " << success << " status=" << err << endl;
                       }),
                    &token);
                auto cookies = AS(view, ICoreWebView2_2);
                if (!cookies || !status(cookies->get_CookieManager(&cm)))
                  return;
                prefs["sites"]["alpha.example"]["cookies"] = true;
                for (auto host : {L"www.alpha.example", L"notalpha.example"}) {
                  Ptr<ICoreWebView2Cookie> item;
                  if (!status(cm->CreateCookie(L"test", L"1", host, L"/sub", &item)) ||
                      !status(cm->AddOrUpdateCookie(item.Get())))
                    return;
                }
                tab->site = "www.alpha.example";
                status(cm->GetCookies(
                    L"", CB(GetCookiesCompletedHandler, [&](HRESULT h, ICoreWebView2CookieList *list) {
                      UINT n = 0;
                      if (!status(h) || !list || FAILED(list->get_Count(&n)) || n < 2) {
                        PostQuitMessage(1);
                        return;
                      }
                      purgeSite(tab);
                      stage = -1;
                    })));
                return;
              }
              status(profile->AddBrowserExtension(
                  folder.c_str(),
                  CB(ProfileAddBrowserExtensionCompletedHandler, [&](HRESULT h, Ext *item) {
                    if (!status(h) || !item)
                      return;
                    BOOL enabled = FALSE;
                    item->get_IsEnabled(&enabled);
                    auto eid = READ(item, Id);
                    exts[eid] = item;
                    auto title = READ(item, Name);
                    require(duplicate(title, eid) && duplicate(title, ""));
                    exts.clear();
                    cout << "Duplicate ID and local name detection OK" << endl;
                    cout << "Extension installed. Enabled=" << enabled << endl;
                    if (!enabled) {
                      PostQuitMessage(1);
                      return;
                    }
                    status(item->Remove(CB(BrowserExtensionRemoveCompletedHandler, [&](HRESULT code) {
                      ok = SUCCEEDED(code);
                      PostQuitMessage(ok ? 0 : 1);
                    })));
                  })));
            })));
      }));
  opts->Release();
  require(SUCCEEDED(result));
  SetTimer(win, 912, 60000, nullptr);
  if (files)
    SetTimer(win, 913, 250, nullptr);
  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    if (msg.hwnd == win && msg.message == WM_APP) {
      runDeferred();
      continue;
    }
    if (msg.message == WM_TIMER && msg.wParam == 912) {
      cerr << "Timeout stage=" << stage << " jobs=" << jobs.size() << endl;
      break;
    }
    if (msg.message == WM_TIMER && msg.wParam == 913 && stage == -1 && !pendingPurge) {
      stage = -2;
      status(cm->GetCookies(
          L"", CB(GetCookiesCompletedHandler, [&](HRESULT h, ICoreWebView2CookieList *list) {
            UINT n = 0;
            if (!status(h) || !list || FAILED(list->get_Count(&n))) {
              PostQuitMessage(1);
              return;
            }
            for (UINT i = 0; i < n; i++) {
              Ptr<ICoreWebView2Cookie> item;
              list->GetValueAtIndex(i, &item);
              auto host = READ(item, Domain);
              if (host == "www.alpha.example") {
                PostQuitMessage(1);
                return;
              }
              if (host == "notalpha.example")
                cookieOK = true;
            }
            if (!cookieOK) {
              PostQuitMessage(1);
              return;
            }
            cout << "Subdomain cookie cleanup and isolation OK" << endl;
            profile_test::visit(0, 0, [&](bool success) {
              if (!success) {
                PostQuitMessage(1);
                return;
              }
              cout << "WebView2 selective and all-identity cookie cleanup OK" << endl;
              stage = 0;
              status(tab->v->Navigate(L"https://files.example/index.html"));
            });
          })));
    }
    if (msg.message == WM_TIMER && msg.wParam == 913 && stage >= 0 && int(jobs.size()) > stage) {
      auto op = jobs.at(stage).op;
      State st{};
      static int printed = -1;
      if (printed != stage) {
        cout << "Download event stage " << stage << endl;
        printed = stage;
      }
      op->get_State(&st);
      if (st == COREWEBVIEW2_DOWNLOAD_STATE_INTERRUPTED) {
        Reason r{};
        op->get_InterruptReason(&r);
        cerr << "Interrupted stage " << stage << " reason=" << r << endl;
        break;
      }
      if (st == COREWEBVIEW2_DOWNLOAD_STATE_COMPLETED) {
        auto file = fs::path(wide(READ(op, ResultFilePath)));
        cout<<"Download completed, expected directory="<<fs::equivalent(file.parent_path(),folder)<<" blocked requests="<<tab->blocked<<" interception="<<tab->interception<<endl;
        require(fs::equivalent(file.parent_path(), folder));
        auto data = readSmall(file, 32 * 1024 * 1024);
        cout<<"Read "<<data.size()<<" bytes"<<endl;
        if (stage == 0) {
          require(tab->blockedHosts.count("blocked.invalid") > 0);
          cout << "Shield WebView2 request and counter OK" << endl;
          require(data == "Aether transfer");
          cout << "Blob TXT download and destination OK" << endl;
          ++stage;
          status(tab->v->Navigate(L"https://github.com/UserMsOficial/Alysson-s-bowser/archive/"
                                  L"d224d638cd30f467757c056610c4edd0b9947857.zip"));
        } else {
          require(data.starts_with("PK"));
          cout << "HTTPS download with redirects and ZIP content OK" << endl;
          ok = true;
          break;
        }
      }
    }
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  jobs.clear();
  tab.reset();
  if (ctrl)
    ctrl->Close();
  profile.Reset();
  ctrl.Reset();
  env.Reset();
  DestroyWindow(win);
  OleUninitialize();
  return ok;
}
int main(int argc, char **argv) {
  using namespace updates;
  try {
    if (argc == 2 && string(argv[1]) == "--accounts") {
      account_test::run();
      return 0;
    }
    if (argc == 2 && string(argv[1]) == "--files") {
      auto dir = uniquePath(fs::temp_directory_path());
      require(fs::create_directory(dir));
      ImportFolder cleanup{dir};
      require(fs::create_directory(dir / "downloads"));
      require(runtimeTest(dir / "downloads"));
      return 0;
    }
    bool local=argc==2&&string(argv[1])=="--local";
    if (argc == 2&&!local) {
      string id = "gighmmpiobklfepjocnamgkkbiglidom";
      auto crx = string(argv[1]) == "--store" ? store::fetch(id) : readSmall(argv[1], 128 * 1024 * 1024);
      crx3::verify(crx, id, store::checkSignature);
      cout << "Windows CNG Chrome Web Store signature OK" << endl;
      auto dir = uniquePath(fs::temp_directory_path());
      require(fs::create_directory(dir));
      ImportFolder cleanup{dir};
      auto folder = packages::unpackBytes(crx, dir / "files");
      string().swap(crx);
      require(runtimeTest(folder));
      cout << "WebView2 install, activation and removal OK" << endl;
      return 0;
    }
    auto dir = local?uniquePath(fs::temp_directory_path()):fs::absolute(L"Simulacao");
    if(local)require(fs::create_directory(dir));
    base = dir;
    J snapshot = {{"stars", J::array({"test"})}, {"history", J::array()}, {"prefs", J::object()}};
    require(writeJson(base / L"state.bak", snapshot));
    ofstream(base / L"state.json") << "{";
    restoreProfile();
    require(recovered && saved == snapshot);
    require(matchesDomain(domain("https://a.example.org:443/test"), {"example.org"}) &&
            !matchesDomain("badexample.org", {"example.org"}));
    cout << "Backup restore and domain rules OK" << endl;
    saved["stars"].push_back("second");
    commitProfile();
    require(readState(base / L"state.bak") == snapshot && readState(base / L"state.json") == saved);
    require(readSmall(base / L"state.json", 8192).find("second") == string::npos);
    require(!http("https://user:password@example.org") && !http("javascript:alert(1)") &&
            http("https://example.org/"));
    saved["history"]=J::array({J{{"url","https://history.example/"}}});
    commitProfile();
    require(profileSynced()&&readState(base/L"state.json")["history"].empty());
    { ProtectedDocument history;history.openFile(base/L"history.db",false);
      require(history.read()==saved["history"]); }
    require(readSmall(base/L"history.db",102400).find("history.example")==string::npos);
    require(isolated_data::owner(L"123-456-789")==123&&!isolated_data::owner(L"123-old-789"));
    require(memorySnapshot(false).bytes>0);
    saved["history"]=J::array();commitProfile();
    cout << "DPAPI, previous generation and URL validation OK" << endl;
    require(security::sameSecureOrigin("https://app.example:443/a", "https://app.example/"));
    require(!security::sameSecureOrigin("https://app.example/", "https://app.example:4040/"));
    require(!security::sameSecureOrigin("https://app.example/", "https://other.example/"));
    require(!security::sameSecureOrigin("http://app.example/", "http://app.example/"));
    require(security::blockedTransport("http://app.example/", true) &&
            !security::blockedTransport("https://app.example/", true));
    require(security::riskyExtension(J{{"optional_permissions", J::array({"debugger"})}}));
    require(!security::riskyExtension(J{{"permissions", J::array({"storage"})}}));
    auto path = dir / "downloads.json";
    J downloadsList = J::array({{{"path", "private-test.pdf"}, {"url", "https://files.example/"}}});
    require(writeJson(path, downloadsList) && loadRecords(path, true) == downloadsList);
    require(readSmall(path, 8192).find("private-test") == string::npos &&
            readState(path, false) == downloadsList);
    ofstream(path, ios::binary) << "invalid";
    require(!loadRecords(path, true).is_array() && !saveRecords(path, J::array()) &&
            readSmall(path, 8192) == "invalid");
    cout << "Local record encryption, recovery, origin checks and extension policy OK" << endl;
    if(local){
     auto root=base/L"Isolated";
     auto live=root/(to_wstring(GetCurrentProcessId())+L"-123-1");
     fs::create_directories(live);fs::create_directories(root/L"keep");
     fs::create_directories(root/L"4294967294-123-1");
     isolated_data::sweep(root);
     require(fs::exists(live)&&fs::exists(root/L"keep")&&!fs::exists(root/L"4294967294-123-1"));
     fs::remove_all(dir);return 0;
    }
    auto cfg = readChannel("canal.json");
    pin(cfg);
    auto meta = readSmall(dir / "update.json", 65536), sig = readSmall(dir / "update.sig", 512);
    verify(cfg, meta, sig);
    auto info = J::parse(meta);
    require(info.at("repo") == official && info.at("build").get<int>() > 10103);
    auto bytes = readSmall(dir / "Aether.exe", 64 * 1024 * 1024);
    string hash = info.at("appSha256");
    require(hex(digest(bytes)) == hash);
    profile_test::regressions(cfg, meta, sig, bytes);
    auto testDir = uniquePath(fs::temp_directory_path());
    require(fs::create_directory(testDir));
    ImportFolder temp{testDir};
    auto target = testDir / "Aether.exe";
    fs::copy_file("Aether.exe", target);
    fs::copy_file("WebView2Loader.dll", testDir / "WebView2Loader.dll");
    auto old = readSmall(target, 64 * 1024 * 1024);
    require(old != bytes);
    TempFile backup;
    bool caught = false;
    try {
      replaceApp(target, old, hash, backup);
    } catch (...) {
      caught = true;
    }
    require(caught && readSmall(target, 64 * 1024 * 1024) == old);
    require(replaceApp(target, bytes, hash, backup));
    require(readSmall(backup.path, 64 * 1024 * 1024) == old &&
            readSmall(target, 64 * 1024 * 1024) == bytes);
    cout << "Windows: signature, rejection, backup and replacement OK" << endl;
    STARTUPINFOW si{sizeof(si)};
    PROCESS_INFORMATION pi{};
    wstring cmd = L"\"" + target.wstring() + L"\" --check";
    require(CreateProcessW(target.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                           testDir.c_str(), &si, &pi));
    DWORD code = 999;
    require(WaitForSingleObject(pi.hProcess, 30000) == WAIT_OBJECT_0 &&
            GetExitCodeProcess(pi.hProcess, &code));
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    cout << "New executable started. WebView2 check returned " << code << endl;
    require(code == 0 || code == 1);
    return 0;
  } catch (...) {
    cerr << "Windows validation failed" << endl;
    return 1;
  }
}
