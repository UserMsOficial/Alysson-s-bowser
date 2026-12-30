#define UNICODE
#define _UNICODE
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commdlg.h>
#include <shlwapi.h>
#include <dwmapi.h>
#include <wrl/client.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <functional>
#include <map>
#include <mutex>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <nlohmann/json.hpp>
#include "WebView2.h"
#include <bits.h>
#include "messages.hpp"
using namespace std;
namespace fs = std::filesystem;
using J = nlohmann::json;
template <class T> using Ptr = Microsoft::WRL::ComPtr<T>;
using View = ICoreWebView2;
using Ctrl = ICoreWebView2Controller;
using Env = ICoreWebView2Environment;
using Ext = ICoreWebView2BrowserExtension;
using Job = ICoreWebView2DownloadOperation;
using Opt = ICoreWebView2EnvironmentOptions;
using Opt6 = ICoreWebView2EnvironmentOptions6;
const wchar_t *brand = L"Aether Browser";
HWND win;
fs::path base, sharedRoot;
bool guest = false;
const fs::path &updateRoot() {
  return sharedRoot.empty() ? base : sharedRoot;
}
bool priv = false, closing = false, full = false;
Ptr<ICoreWebView2Environment10> env;
Ptr<ICoreWebView2Profile7> profile;
J prefs = J::object(), saved = J::object();
wstring wide(string s) {
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), s.size(), 0, 0);
  wstring w(n, 0);
  if (n)
    MultiByteToWideChar(CP_UTF8, 0, s.data(), s.size(), w.data(), n);
  return w;
}
string utf(wstring s) {
  int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), s.size(), 0, 0, 0, 0);
  string t(n, 0);
  if (n)
    WideCharToMultiByte(CP_UTF8, 0, s.data(), s.size(), t.data(), n, 0, 0);
  return t;
}
string take(wchar_t *p) {
  string s = p ? utf(p) : "";
  CoTaskMemFree(p);
  return s;
}
#define READ(obj, prop)                                                                                 \
  ([&]() {                                                                                              \
    LPWSTR v_ = nullptr;                                                                                \
    (obj)->get_##prop(&v_);                                                                             \
    return take(v_);                                                                                    \
  }())
#define AS(obj, T)                                                                                      \
  ([&]() {                                                                                              \
    Ptr<T> b_;                                                                                          \
    if (obj)                                                                                            \
      (obj)->QueryInterface(IID_##T, (void **)b_.GetAddressOf());                                       \
    return b_;                                                                                          \
  }())
bool http(const string &u) {
  if (u.empty() || u.size() > 16384 || (!u.starts_with("https://") && !u.starts_with("http://")))
    return false;
  for (unsigned char c : u)
    if (c <= 32 || c == 127 || c == '\\' || c == '"')
      return false;
  auto w = wide(u);
  URL_COMPONENTS c{sizeof(c)};
  c.dwHostNameLength = c.dwUserNameLength = c.dwPasswordLength = -1;
  return WinHttpCrackUrl(w.c_str(), 0, 0, &c) && c.dwHostNameLength && !c.dwUserNameLength &&
         !c.dwPasswordLength;
}
bool locked = false;
void eco(bool force = false);
bool recovery = false, painted = false, warned = false;
fs::path logPath, exe;
ULONGLONG boot = GetTickCount64();
void trace(string text) {
  if (logPath.empty() || priv)
    return;
  SYSTEMTIME t;
  GetLocalTime(&t);
  char line[128];
  snprintf(line, sizeof line, "%04d-%02d-%02d %02d:%02d:%02d.%03d [%lu +%llums] ", t.wYear, t.wMonth,
           t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, GetCurrentProcessId(),
           GetTickCount64() - boot);
  error_code ec;
  if (auto n = fs::file_size(logPath, ec); !ec && n > 256 * 1024)
    MoveFileEx(logPath.c_str(), (logPath.parent_path() / L"logs-anteriores.txt").c_str(),
               MOVEFILE_REPLACE_EXISTING);
  ofstream f(logPath, ios::binary | ios::app);
  f << line << text << "\r\n";
}
bool checked(string step, HRESULT hr) {
  char code[24];
  snprintf(code, sizeof code, "0x%08lX", (unsigned long)hr);
  trace(string(step) + " HRESULT=" + code);
  return SUCCEEDED(hr);
}
void startLog() {
  wchar_t p[32768];
  GetModuleFileName(nullptr, p, 32768);
  exe = p;
  for (auto candidate : {exe.parent_path() / L"logs.txt", base / L"logs.txt"}) {
    error_code ec;
    auto size = fs::file_size(candidate, ec);
    if (!ec && size > 256 * 1024)
      MoveFileEx(candidate.c_str(), (candidate.parent_path() / L"logs-anteriores.txt").c_str(),
                 MOVEFILE_REPLACE_EXISTING);
    ofstream f(candidate, ios::binary | ios::app);
    if (!f)
      continue;
    logPath = candidate;
    break;
  }
  trace(string("=== Aether / inicializacao D1 / ") +
        (recovery ? "recuperacao"
         : priv   ? "privado"
                  : "normal") +
        " ===");
}
void openLog() {
  if (logPath.empty()) {
    MessageBox(win, L"Não foi possível gravar o log. Verifique as permissões da pasta.", brand,
               MB_ICONWARNING);
    return;
  }
  auto arg = L"\"" + logPath.wstring() + L"\"";
  ShellExecute(win, L"open", L"notepad.exe", arg.c_str(), nullptr, SW_SHOW);
}
void help() {
  if (warned || closing)
    return;
  warned = true;
  KillTimer(win, 4);
  trace("Interface indisponivel. Exibindo diagnostico nativo.");
  if (recovery) {
    openLog();
    return;
  }
  wstring msg =
      L"A interface não respondeu.\n\nSim — abrir uma janela de recuperação com barra de endereço "
      L"simples.\nNão — abrir o arquivo de diagnóstico.\nCancelar — continuar aguardando.\n\nLog: " +
      logPath.wstring();
  int answer = MessageBox(win, msg.c_str(), brand, MB_ICONWARNING | MB_YESNOCANCEL);
  if (answer == IDYES)
    ShellExecute(win, L"open", exe.c_str(), L"--recovery", nullptr, SW_SHOWNORMAL);
  if (answer == IDNO)
    openLog();
}
void failed(string stage) {
  trace("Falha: " + stage);
  if (win && !closing)
    PostMessage(win, WM_APP + 21, 0, 0);
}
void error(wstring msg) {
  trace("Aviso nativo: " + utf(msg));
  MessageBoxW(win, msg.c_str(), brand, MB_ICONWARNING);
}
// The window message is a wakeup only. Callback ownership stays in the process.
mutex actionLock;
deque<function<void()>> actions;
void defer(function<void()> f) {
  lock_guard<mutex> guard(actionLock);
  actions.push_back(move(f));
  if (!PostMessage(win, WM_APP, 0, 0))
    actions.pop_back();
}
void runDeferred() {
  function<void()> f;
  {
    lock_guard<mutex> guard(actionLock);
    if (actions.empty())
      return;
    f = move(actions.front());
    actions.pop_front();
  }
  if (!closing)
    f();
}
template <class T, class M = decltype(&T::Invoke)> struct Handler;
template <class T, class... A> struct Handler<T, HRESULT (STDMETHODCALLTYPE T::*)(A...)> : T {
  LONG n = 1;
  IID iid;
  function<void(A...)> fn;
  Handler(IID i, function<void(A...)> f) : iid(i), fn(move(f)) {}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i, void **p) override {
    *p = nullptr;
    if (i != IID_IUnknown && i != iid)
      return E_NOINTERFACE;
    *p = this;
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override {
    return InterlockedIncrement(&n);
  }
  ULONG STDMETHODCALLTYPE Release() override {
    auto v = InterlockedDecrement(&n);
    if (!v)
      delete this;
    return v;
  }
  HRESULT STDMETHODCALLTYPE Invoke(A... a) override {
    if (closing)
      return S_OK;
    try {
      fn(a...);
    } catch (const std::exception &) {
      trace(string("WebView2 callback exception: ") + typeid(T).name());
      return E_FAIL;
    } catch (...) {
      trace(string("Unexpected COM callback failure: ") + typeid(T).name());
      return E_FAIL;
    }
    return S_OK;
  }
};
template <class T, class F> Ptr<T> callback(IID i, F f) {
  Ptr<T> p;
  p.Attach(new Handler<T>(i, f));
  return p;
}
#define CB(T, ...) callback<ICoreWebView2##T>(IID_ICoreWebView2##T, __VA_ARGS__).Get()
struct Options : Opt, Opt6 {
  LONG n = 1;
  BOOL ext = true, sso = false;
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i, void **p) override {
    *p = nullptr;
    if (i == IID_IUnknown || i == IID_ICoreWebView2EnvironmentOptions)
      *p = (Opt *)this;
    else if (i == IID_ICoreWebView2EnvironmentOptions6)
      *p = (Opt6 *)this;
    else
      return E_NOINTERFACE;
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override {
    return InterlockedIncrement(&n);
  }
  ULONG STDMETHODCALLTYPE Release() override {
    auto v = InterlockedDecrement(&n);
    if (!v)
      delete this;
    return v;
  }
#define PROP(N, D)                                                                                      \
  wstring N = D;                                                                                        \
  HRESULT STDMETHODCALLTYPE get_##N(LPWSTR *v) override {                                               \
    return SHStrDupW(N.c_str(), v);                                                                     \
  }                                                                                                     \
  HRESULT STDMETHODCALLTYPE put_##N(LPCWSTR v) override {                                               \
    N = v ? v : L"";                                                                                    \
    return S_OK;                                                                                        \
  }
  PROP(AdditionalBrowserArguments, L"--force-webrtc-ip-handling-policy=default_public_interface_only")
  PROP(Language, L"pt-BR")
  PROP(TargetCompatibleBrowserVersion, L"120.0.0.0")
  HRESULT STDMETHODCALLTYPE get_AllowSingleSignOnUsingOSPrimaryAccount(BOOL *v) override {
    *v = sso;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE put_AllowSingleSignOnUsingOSPrimaryAccount(BOOL v) override {
    sso = v;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE get_AreBrowserExtensionsEnabled(BOOL *v) override {
    *v = ext;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE put_AreBrowserExtensionsEnabled(BOOL v) override {
    ext = v;
    return S_OK;
  }
};
struct Tab {
  int id;
  HWND host = nullptr;
  Ptr<Ctrl> c;
  Ptr<View> v;
  bool retired = false, visible = false, loading = false, sleep = false, low = false, suspending = false,
       dead = false;
  ULONGLONG hidden = 0, requested = 0;
  Ptr<ICoreWebView2Environment10> context;
  int space = 0;
  string pending, site, lastVisit;
  int blocked = 0;
  map<string, int> blockedHosts;
  bool cookieRestriction = false;
  void close() {
    dead = true;
    if (c)
      c->Close();
    if (host && host != win)
      DestroyWindow(host);
    host = nullptr;
    v.Reset();
    c.Reset();
  }
};
using Ref = shared_ptr<Tab>;
map<int, Ref> tabs;
Ref shell;
map<string, Ptr<Ext>> exts;
struct ExtensionDownload {
  fs::path root, file;
  ~ExtensionDownload() {
    if (!root.empty()) {
      error_code ec;
      fs::remove_all(root, ec);
    }
  }
};
void addExtFile(const fs::path &file, bool archive);
struct Transfer {
  shared_ptr<ExtensionDownload> package;
  Ptr<Job> op;
  LONGLONG prev = 0;
  ULONGLONG time = 0;
  string date, last, path, url;
  Ref owner;
  bool queued = false, temporary = false, store = false, ephemeral = false;
  string listing;
  ULONGLONG speed = 0;
};
vector<Transfer> jobs;
string dump(const J &j) {
  return j.dump(-1, ' ', false, J::error_handler_t::replace);
}
void send(const J &j) {
  if (shell && shell->v && !closing) {
    auto hr = shell->v->PostWebMessageAsJson(wide(dump(j)).c_str());
    if (FAILED(hr) || j.value("event", "") == "init")
      checked("Mensagem para interface", hr);
  }
}
extern bool english;
void toast(string text) {
  send({{"event", "toast"}, {"text", localized(move(text), english)}});
}
string resource(int n) {
  auto r = FindResource(nullptr, MAKEINTRESOURCE(n), RT_RCDATA);
  if (!r)
    return {};
  auto p = (char *)LockResource(LoadResource(nullptr, r));
  return p ? string(p, SizeofResource(nullptr, r)) : string();
}
#include "platform.hpp"
#include "aether.hpp"
#include "windows.hpp"
#include "window_layout.inc"
HWND inputBox, goBtn, backBtn, logBtn;
void simpleLayout() {
  if (!inputBox)
    return;
  RECT r{};
  GetClientRect(win, &r);
  int width = max(450L, r.right);
  MoveWindow(backBtn, 6, 6, 72, 32, TRUE);
  MoveWindow(inputBox, 84, 6, width - 254, 32, TRUE);
  MoveWindow(goBtn, width - 164, 6, 56, 32, TRUE);
  MoveWindow(logBtn, width - 102, 6, 96, 32, TRUE);
  active = 1;
  topPx = 44;
  resize();
}
void simpleGo() {
  if (!tabs.count(1) || !tabs[1]->v)
    return;
  wchar_t text[4096]{};
  GetWindowText(inputBox, text, 4096);
  wstring query = text;
  if (query.empty())
    return;
  if (!http(utf(query))) {
    if (query.find(L' ') == wstring::npos && query.find(L'.') != wstring::npos)
      query = L"https://" + query;
    else {
      string encoded;
      for (unsigned char c : utf(query)) {
        char hex[4];
        snprintf(hex, sizeof hex, "%%%02X", c);
        encoded += hex;
      }
      query = L"https://www.google.com/search?q=" + wide(encoded);
    }
  }
  tabs[1]->v->Navigate(query.c_str());
}
void simpleUI() {
  auto control = [](LPCWSTR cls, LPCWSTR label, int id, DWORD style) {
    HWND child = CreateWindowEx(0, cls, label, WS_CHILD | WS_VISIBLE | WS_TABSTOP | style, 0, 0, 1, 1,
                                win, (HMENU)(INT_PTR)id, GetModuleHandle(nullptr), nullptr);
    SendMessage(child, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return child;
  };
  inputBox = control(L"EDIT", L"", 700, WS_BORDER | ES_AUTOHSCROLL);
  backBtn = control(L"BUTTON", L"Voltar", 701, 0);
  goBtn = control(L"BUTTON", L"Ir", 702, 0);
  logBtn = control(L"BUTTON", L"Abrir log", 703, 0);
  SendMessage(inputBox, 0x1501, TRUE, (LPARAM)L"Pesquisar no Google ou digitar endereço");
  simpleLayout();
  SetFocus(inputBox);
}
void fullscreen() {
  static WINDOWPLACEMENT old{sizeof(old)};
  full = !full;
  if (full) {
    GetWindowPlacement(win, &old);
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfo(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &mi);
    auto r = mi.rcMonitor;
    SetWindowLongPtr(win, GWL_STYLE, WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN);
    SetWindowPos(win, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED);
  } else {
    SetWindowLongPtr(win, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN);
    SetWindowPlacement(win, &old);
    SetWindowPos(win, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
  }
  resize();
}
#include "identities.hpp"
#include "panel.hpp"
#include "crx3.hpp"
namespace store {
void start(string);
bool active();
} // namespace store
#include "transfers.hpp"
#include "details.hpp"
#include "downloads.hpp"
#include "persistent.hpp"
#include "extensions.inc"
void command(J);
#include "tabs.inc"
#include "interface.inc"
#include "controllers.inc"
int checkRuntime() {
  wchar_t path[MAX_PATH]{};
  GetModuleFileName(nullptr, path, MAX_PATH);
  HMODULE lib = LoadLibraryEx((fs::path(path).parent_path() / L"WebView2Loader.dll").c_str(), nullptr,
                              LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!lib)
    return 2;
  auto check = (decltype(&GetAvailableCoreWebView2BrowserVersionString))GetProcAddress(
      lib, "GetAvailableCoreWebView2BrowserVersionString");
  LPWSTR version = nullptr;
  bool ok = check && SUCCEEDED(check(nullptr, &version)) && version && _wtoi(version) >= 120;
  CoTaskMemFree(version);
  FreeLibrary(lib);
  return ok ? 0 : 1;
}
void importPrevious() {
  if (priv)
    return;
  auto path = base.parent_path() / L"Ryuu" / L"RyuuBrowser" / L"links.sqlite";
  if (!fs::exists(path)) {
    toast("Perfil anterior não encontrado nesta conta.");
    return;
  }
  if (MessageBox(win,
                 english ? L"Copy bookmarks and history? The previous profile will be kept."
                         : L"Copiar favoritos e histórico do navegador anterior? O perfil original será "
                           L"preservado.",
                 brand, MB_YESNO) != IDYES)
    return;
  auto lib = LoadLibraryEx(L"winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!lib) {
    toast("SQLite do Windows indisponível.");
    return;
  }
  auto open = (int (*)(const char *, void **, int, const char *))GetProcAddress(lib, "sqlite3_open_v2");
  auto exec = (int (*)(void *, const char *, int (*)(void *, int, char **, char **), void *,
                       char **))GetProcAddress(lib, "sqlite3_exec");
  auto close = (int (*)(void *))GetProcAddress(lib, "sqlite3_close");
  void *db = nullptr;
  J rows = J::array();
  int result = -1;
  if (open && exec && close && !open(utf(path.wstring()).c_str(), &db, 1, nullptr)) {
    result = exec(
        db, "SELECT kind,url,title,strftime('%s',stamp,'utc') FROM links ORDER BY rowid DESC LIMIT 5000",
        [](void *data, int n, char **col, char **) -> int {
          if (n == 4 && col[0] && col[1] && http(col[1]))
            static_cast<J *>(data)->push_back({{"kind", col[0]},
                                               {"url", col[1]},
                                               {"title", col[2] ? col[2] : ""},
                                               {"date", col[3] ? atoll(col[3]) * 1000 : 0}});
          return 0;
        },
        &rows, nullptr);
  }
  if (db && close)
    close(db);
  FreeLibrary(lib);
  if (!result)
    send({{"event", "import"}, {"items", rows}});
  else
    toast("Não foi possível ler o perfil anterior.");
}

#include "update.hpp"
#include "migration.hpp"
#include "portability.hpp"
#include "catalog.hpp"
#include "news.hpp"
#include "store.hpp"
#include "extension_updates.hpp"
#include "filter_updates.hpp"
#include "accounts.hpp"
#include "commands.inc"
#include "window_events.inc"
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR arg, int) {
  if (wstring(arg).starts_with(L"--apply ") || wstring(arg).starts_with(L"--protected ")) {
    OleInitialize(nullptr);
    auto result = updates::maintain(arg, wstring(arg).starts_with(L"--protected "));
    OleUninitialize();
    return result;
  }
  if (wstring(arg) == L"--check")
    return checkRuntime();
  recovery = wstring(arg) == L"--recovery";
  guest = wstring(arg) == L"--guest";
  priv = guest || wstring(arg) == L"--private";
  int argc = 0;
  auto argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  if (argv && argc == 2 && http(utf(argv[1])) && wcslen(argv[1]) < 8192)
    incoming = utf(argv[1]);
  if (argv)
    LocalFree(argv);
  startAction = wstring(arg) == L"--import"     ? 5
                : wstring(arg) == L"--news"     ? 3
                : wstring(arg) == L"--timeline" ? 4
                : wstring(arg) == L"--newtab"   ? 1
                                                : 0;
  HANDLE lock = CreateMutex(nullptr, FALSE,
                            recovery ? L"Local\\AetherRecoveryWin"
                            : guest  ? L"Local\\AetherGuestWin"
                            : priv   ? L"Local\\AetherPrivateWin"
                                     : L"Local\\AetherMainWin");
  if (GetLastError() == ERROR_ALREADY_EXISTS) {
    auto h = FindWindow(recovery ? L"AetherRecovery"
                        : guest  ? L"AetherGuest"
                        : priv   ? L"AetherPrivate"
                                 : L"AetherMain",
                        nullptr);
    if (h) {
      if (startAction)
        PostMessage(h, taskMessage, startAction, 0);
      if (!incoming.empty()) {
        COPYDATASTRUCT d{0xAE10, (DWORD)incoming.size(), incoming.data()};
        SendMessageTimeoutW(h, WM_COPYDATA, 0, (LPARAM)&d, SMTO_ABORTIFHUNG, 3000, nullptr);
      }
      if (IsIconic(h))
        ShowWindow(h, SW_RESTORE);
      SetForegroundWindow(h);
    }
    return 0;
  }
  HRESULT oleResult = OleInitialize(nullptr);
  SetCurrentProcessExplicitAppUserModelID(appId);
  PWSTR folder = nullptr;
  if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &folder)))
    return 1;
  base = dataRoot(folder);
  CoTaskMemFree(folder);
  error_code ec;
  fs::create_directories(base, ec);
  if (ec) {
    error(L"Não foi possível abrir a pasta do perfil.");
    return 1;
  }
  sharedRoot = base;
  startLog();
  updates::init();
  if (!priv && !recovery && migrateInstall())
    return 0;
  if ((priv || recovery) && updates::knownUpdate()) {
    setLocale();
    MessageBoxW(nullptr,
                english ? L"Open the main window to update or choose Later."
                        : L"Na janela principal, atualize ou selecione Adiar.",
                brand, MB_OK);
    return 0;
  }
  checked("Inicializar COM", oleResult);
  if (FAILED(oleResult)) {
    openLog();
    return 1;
  }
  if (!priv && !recovery) {
    setLocale();
    if (!accounts::start(arg))
      return 0;
  } else {
    base = sharedRoot / (guest ? L"GuestSession" : recovery ? L"RecoverySession" : L"PrivateSession");
    fs::create_directories(base, ec);
    if (ec)
      return 1;
  }
  if (!recovery) {
    if (!priv)
      restoreProfile();
    loadTransfers();
    registerBrowser();
    auto j = loadRecords(base / L"extensions.json");
    if (j.is_object())
      identities = move(j);
  }
  if (saved.contains("prefs") && saved["prefs"].is_object())
    prefs = saved["prefs"];
  setLocale();
  try {
    store::applyPending();
  } catch (...) {
    trace("Atualização de extensões indisponível.");
  }
  rules();
  WNDCLASS wc{};
  wc.hInstance = instance;
  wc.lpfnWndProc = proc;
  wc.lpszClassName = recovery ? L"AetherRecovery"
                     : guest  ? L"AetherGuest"
                     : priv   ? L"AetherPrivate"
                              : L"AetherMain";
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hIcon = LoadIcon(instance, MAKEINTRESOURCE(1));
  wc.hbrBackground = CreateSolidBrush(RGB(17, 20, 29));
  RegisterClass(&wc);
  win = CreateWindow(
      wc.lpszClassName,
      recovery ? L"Aether Browser • Recuperação privada • F8 abre o log"
      : guest  ? (english ? L"Aether Browser   •   Guest" : L"Aether Browser   •   Visitante")
      : priv   ? (english ? L"Aether Browser   •   Private" : L"Aether Browser   •   Privado")
               : brand,
      WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, 0, 1220, 810, 0, 0, instance, 0);
  jumpList();
  background::load();
  BOOL dark = TRUE;
  DwmSetWindowAttribute(win, 20, &dark, sizeof(dark));
  ShowWindow(win, SW_SHOWMAXIMIZED);
  if (recovery)
    simpleUI();
  SetTimer(win, 4, 15000, nullptr);
  trace("Janela criada");
  wchar_t path[MAX_PATH];
  GetModuleFileName(nullptr, path, MAX_PATH);
  auto dll = LoadLibraryEx((fs::path(path).parent_path() / L"WebView2Loader.dll").c_str(), nullptr,
                           LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
  auto start = (decltype(&CreateCoreWebView2EnvironmentWithOptions))GetProcAddress(
      dll, "CreateCoreWebView2EnvironmentWithOptions");
  startContext = start;
  if (!start) {
    error(L"WebView2Loader.dll ausente. Reinstale o navegador.");
    return 1;
  }
  auto version = (decltype(&GetAvailableCoreWebView2BrowserVersionString))GetProcAddress(
      dll, "GetAvailableCoreWebView2BrowserVersionString");
  LPWSTR ver = nullptr;
  if (version && SUCCEEDED(version(nullptr, &ver)))
    trace("Runtime WebView2 " + take(ver));
  if (!recovery) {
    protection::load();
    if (!priv)
      SetTimer(win, 21, 20000, nullptr);
  }
  auto opts = new Options;
  if (priv)
    opts->ext = false;
  if (!priv && !prefs.value("rtc", true))
    opts->AdditionalBrowserArguments = L"";
  opts->Language = english ? L"en-US" : L"pt-BR";
  if (recovery) {
    opts->ext = false;
    opts->AdditionalBrowserArguments = L"--disable-gpu";
  }
  auto hr = start(nullptr,
                  (base / (recovery ? L"RecoveryData"
                           : priv   ? L"PrivateData"
                                    : L"WebData"))
                      .c_str(),
                  opts, CB(CreateCoreWebView2EnvironmentCompletedHandler, [](HRESULT hr, Env *e) {
                    checked("Ambiente WebView2 criado", hr);
                    env = AS(e, ICoreWebView2Environment10);
                    if (!env) {
                      failed("Ambiente WebView2 indisponivel");
                      return;
                    }
                    create(recovery ? 1 : -2);
                  }));
  opts->Release();
  if (!checked("Solicitar ambiente WebView2", hr))
    failed("Inicio do WebView2");
  SetTimer(win, 1, 30000, nullptr);
  MSG m;
  while (GetMessage(&m, nullptr, 0, 0) > 0) {
    if (m.message == WM_KEYDOWN && m.wParam == VK_F8) {
      openLog();
      continue;
    }
    if (recovery && m.hwnd == inputBox && m.message == WM_KEYDOWN && m.wParam == VK_RETURN) {
      simpleGo();
      continue;
    }
    TranslateMessage(&m);
    DispatchMessage(&m);
  }
  OleUninitialize();
  CloseHandle(lock);
  if (!accounts::restart.empty() && !updates::launch(exe, accounts::restart)) {
    MessageBoxW(nullptr, english ? L"Open Aether Browser again." : L"Abra o Aether Browser novamente.",
                brand, MB_ICONWARNING);
    return 1;
  }
  return 0;
}
