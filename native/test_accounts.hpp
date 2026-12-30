// Disposable local account test. Does not read the Windows user's real Aether directory.
namespace account_test {
int phase = 0;
void CALLBACK drive(HWND, UINT, UINT_PTR, DWORD) {
  HWND h = GetActiveWindow();
  if (!h || !GetDlgItem(h, 313))
    return;
  if (phase == 1) {
    SetDlgItemTextW(h, 313, L"test-local-123");
    SetDlgItemTextW(h, 315, L"test-local-123");
  } else if (phase == 2) {
    SetDlgItemTextW(h, 313, L"incorrect");
  } else if (phase == 3) {
    if (!GetWindowTextLengthW(GetDlgItem(h, 314)))
      return;
    SetDlgItemTextW(h, 313, L"test-local-123");
  } else
    return;
  ++phase;
  PostMessageW(h, WM_COMMAND, IDOK, 0);
}
void run() {
  using updates::require;
  base = sharedRoot = updates::uniquePath(fs::temp_directory_path());
  require(fs::create_directory(base));
  ImportFolder cleanup{base};
  require(SUCCEEDED(OleInitialize(nullptr)));
  painted = true;
  J prior = {{"stars", J::array({"original"})}, {"history", J::array()}, {"prefs", J::object()}};
  require(sealedWrite(base / L"state.json", dump(prior)));
  require(accounts::start(L"") && base == sharedRoot && readState(base / L"state.json") == prior);
  require(!accounts::validId("../default") && !accounts::validId("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"));
  J create = {{"op", "create"}, {"name", "Work-Profile-Example"}, {"color", 3}};
  accounts::request(create);
  accounts::request(create);
  auto items = accounts::summary().at("items");
  require(items.size() == 2);
  string other;
  for (auto &entry : items)
    if (entry.at("id") != "default")
      other = entry.at("id").get<string>();
  require(other.size() == 32 && accounts::start(L"--account " + wide(other)));
  require(base != sharedRoot && updateRoot() == sharedRoot && !fs::exists(base / L"state.json"));
  require(!fs::exists(portability::vaultPath()));
  require(sealedWrite(portability::vaultPath(), "{}"));
  require(accounts::start(L"--account default") && base == sharedRoot &&
          !fs::exists(portability::vaultPath()));
  require(accounts::start(L"") && base == sharedRoot && readState(base / L"state.json") == prior);
  cout << "OK: original profile, duplicate names, SQLite persistence, separate vault and shared update "
          "channel"
       << endl;
  phase = 1;
  auto timer = SetTimer(nullptr, 0, 250, drive);
  require(timer);
  accounts::request({{"op", "password"}});
  require(phase == 2 && accounts::book.at("profiles").at("default").contains("check"));
  require(accounts::start(L"") && phase == 4);
  KillTimer(nullptr, timer);
  auto view = accounts::summary().dump();
  require(view.find("salt") == string::npos && view.find("check") == string::npos);
  auto raw = updates::readSmall(accounts::home() / L"accounts.db", 1024 * 1024);
  require(raw.starts_with("SQLite format 3") && raw.find("Work-Profile-Example") == string::npos &&
          raw.find("test-local-123") == string::npos);
  priv = true;
  require(accounts::summary().is_null());
  accounts::request({{"op", "create"}, {"name", "guest"}, {"color", 0}});
  require(accounts::book.at("profiles").size() == 2);
  cout << "OK: native password dialog, wrong password rejection, DPAPI catalog, guest exclusion" << endl;
  OleUninitialize();
}
} // namespace account_test
