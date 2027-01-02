#include <wincrypt.h>
constexpr size_t PROFILE_LIMIT = 16 * 1024 * 1024;
bool validState(const J &j) {
  return j.is_object() && j.contains("prefs") && j.at("prefs").is_object() && j.contains("history") &&
         j.at("history").is_array() && j.contains("stars") && j.at("stars").is_array();
}
bool sealedWrite(fs::path path, const string &data) {
  if (data.size() > PROFILE_LIMIT)
    return false;
  DATA_BLOB plain{(DWORD)data.size(), (BYTE *)data.data()}, cipher{};
  if (!CryptProtectData(&plain, L"Aether", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN,
                        &cipher))
    return false;
  auto tmp = path;
  tmp += L".tmp";
  DeleteFileW(tmp.c_str());
  HANDLE file =
      CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
  DWORD n = 0;
  bool ok = file != INVALID_HANDLE_VALUE && WriteFile(file, cipher.pbData, cipher.cbData, &n, nullptr) &&
            n == cipher.cbData && FlushFileBuffers(file);
  LocalFree(cipher.pbData);
  if (file != INVALID_HANDLE_VALUE)
    CloseHandle(file);
  if (ok)
    ok = MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
  if (!ok)
    DeleteFileW(tmp.c_str());
  return ok;
}
J readState(fs::path path, bool allowLegacy = true, bool *legacy = nullptr) {
  error_code ec;
  auto n = fs::file_size(path, ec);
  if (ec || !n || n > PROFILE_LIMIT + 4096)
    return {};
  string data(n, '\0');
  ifstream f(path, ios::binary);
  if (!f.read(data.data(), n))
    return {};
  auto offset = data.find_first_not_of(" \t\n\r");
  bool clear = offset != string::npos && (data[offset] == '{' || data[offset] == '[');
  if (legacy)
    *legacy = clear;
  if (clear && !allowLegacy)
    return {};
  if (!clear) {
    DATA_BLOB cipher{DWORD(n), (BYTE *)data.data()}, plain{};
    if (!CryptUnprotectData(&cipher, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN,
                            &plain))
      return {};
    data.assign((char *)plain.pbData, plain.cbData);
    SecureZeroMemory(plain.pbData, plain.cbData);
    LocalFree(plain.pbData);
  }
  auto result = J::parse(data, nullptr, false);
  SecureZeroMemory(data.data(), data.size());
  return result;
}
// Each metadata file migrates independently. A failed decrypt must never
// replace an existing record with an empty data set.
set<fs::path> readOnlyRecords;
bool saveRecords(const fs::path &file, const J &value) {
  if (priv || recovery || readOnlyRecords.contains(file))
    return false;
  if (!sealedWrite(file, dump(value))) {
    trace("Falha ao proteger dados locais.");
    return false;
  }
  return true;
}
J loadRecords(const fs::path &file, bool array = false) {
  if (priv || recovery)
    return {};
  error_code ec;
  if (!fs::exists(file, ec) && !ec)
    return {};
  bool legacy = false;
  auto value = readState(file, true, &legacy);
  if (array ? !value.is_array() : !value.is_object()) {
    readOnlyRecords.insert(file);
    trace("Arquivo protegido indisponível. Original preservado.");
    return {};
  }
  if (legacy && !saveRecords(file, value))
    error(L"Não foi possível proteger os dados antigos. Verifique o espaço em disco.");
  return value;
}
bool readOnlyProfile = false, forgetHistory = false;
#include "protected_document.hpp"
#include <future>
string snapshot;
bool sealed = false;
J lastHistory;
bool dbUnavailable = false;
J withoutHistory(const J &state) {
  J stripped = J::object();
  for (auto &[k, v] : state.items())
    if (k != "history")
      stripped[k] = v;
  stripped["history"] = J::array();
  return stripped;
}
bool profileSynced() {
  return snapshot == dump(withoutHistory(saved)) && lastHistory == saved.at("history");
}

void restoreProfile() {
  bool found = false;
  for (auto f : {L"state.json", L"state.bak"}) {
    error_code ec;
    if (!fs::exists(base / f, ec))
      continue;
    found = true;
    auto j = readState(base / f);
    if (validState(j)) {
      ifstream in(base / f, ios::binary);
      sealed = in.peek() == 1;
      saved = move(j);
      snapshot = dump(saved);
      recovered = wstring(f) == L"state.bak";
      break;
    }
    trace("Perfil inválido. Tentando cópia.");
  }
  readOnlyProfile = found && snapshot.empty();
  if (priv) {
    saved = {{"prefs", saved.value("prefs", J::object())}};
    snapshot.clear();
    return;
  }
  if (!readOnlyProfile && !recovery && fs::exists(base / L"history.db")) {
    try {
      ProtectedDocument db;
      db.openFile(base / L"history.db", false);
      auto rows = db.read();
      if (!rows.is_array())
        throw runtime_error("History");
      lastHistory = rows;
      if (validState(saved))
        saved["history"] = move(rows);
    } catch (...) {
      dbUnavailable = true;
      error(english ? L"Cannot open history. Original kept."
                    : L"Histórico indisponível. O arquivo foi preservado.");
    }
  }
  if (readOnlyProfile)
    error(
        L"Não foi possível abrir o perfil. Os arquivos serão preservados e esta sessão não será salva.");
  auto marker = base / L"session.open";
  unclean = fs::exists(marker);
  ofstream(marker) << "1";
}
struct SavedGeneration {
  string state;
  J history;
  bool ok = false;
};
future<SavedGeneration> saving;
void finishProfile() {
  if (!saving.valid())
    return;
  auto result = saving.get();
  if (!result.ok) {
    forgetHistory = true;
    toast(english ? "Could not save profile." : "Não foi possível salvar o perfil.");
    return;
  }
  snapshot = move(result.state);
  lastHistory = move(result.history);
  sealed = true;
  recovered = false;
}
void commitProfile(bool background = false) {
  if (background && saving.valid() && saving.wait_for(chrono::seconds(0)) != future_status::ready) {
    SetTimer(win, 2, 700, nullptr);
    return;
  }
  finishProfile();
  if (priv || recovery || readOnlyProfile || !validState(saved))
    return;
  bool scrub = forgetHistory || prefs.value("clearExit", false) || prefs.value("noHistory", false);
  bool historyChanged = !dbUnavailable && lastHistory != saved.at("history");
  auto state = withoutHistory(saved);
  if (dbUnavailable)
    state["history"] = saved.at("history");
  auto data = dump(state);
  if (data.size() > PROFILE_LIMIT) {
    toast("Perfil acima de 16 MB.");
    return;
  }
  bool writeState =
      !sealed || data != snapshot || forgetHistory || recovered || !fs::exists(base / L"state.bak");
  if (!historyChanged && !writeState)
    return;
  auto prior = snapshot.empty() ? data : snapshot;
  forgetHistory = false;
  saving =
      async(launch::async, [root = base, data = move(data), prior = move(prior),
                            rows = saved.at("history"), historyChanged, writeState, scrub]() mutable {
        try {
          if (historyChanged) {
            auto path = root / L"history.db";
            bool fresh = !fs::exists(path);
            auto work = fresh ? root / L"history.tmp" : path;
            if (fresh)
              fs::remove(work);
            {
              ProtectedDocument db;
              db.openFile(work, true);
              db.exec("PRAGMA secure_delete=ON");
              db.write(rows);
            }
            if (fresh && !MoveFileExW(work.c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH))
              return SavedGeneration{};
          }
          if (writeState) {
            auto j = J::parse(prior);
            if (!dbUnavailable)
              j["history"] = J::array();
            if (scrub) {
              for (auto k : {"session", "workspace", "icons"})
                j.erase(k);
              j["history"] = J::array();
            }
            if (!sealedWrite(root / L"state.bak", dump(j)) || !sealedWrite(root / L"state.json", data))
              return SavedGeneration{};
          }
          return SavedGeneration{move(data), move(rows), true};
        } catch (...) {
          return SavedGeneration{};
        }
      });
  if (!background)
    finishProfile();
  else
    SetTimer(win, 22, 500, nullptr);
}
