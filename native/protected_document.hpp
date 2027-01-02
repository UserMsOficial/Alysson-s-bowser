// A single DPAPI-protected document. SQLite commits it atomically and never sees plaintext.
struct ProtectedDocument {
  static void ensure(bool ok) {
    if (!ok)
      throw runtime_error("SQLite");
  }
  HMODULE dll = LoadLibraryExW(L"winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  void *db = nullptr, *stmt = nullptr;
  ProtectedDocument() = default;
  ProtectedDocument(const ProtectedDocument &) = delete;
  template <class F> F symbol(const char *name) {
    ensure(dll != nullptr);
    auto f = reinterpret_cast<F>(GetProcAddress(dll, name));
    ensure(f != nullptr);
    return f;
  }
  ~ProtectedDocument() {
    if (stmt)
      finalize(stmt);
    if (db)
      closeDb(db);
    if (dll)
      FreeLibrary(dll);
  }
  int (*closeDb)(void *) = symbol<int (*)(void *)>("sqlite3_close");
  int (*finalize)(void *) = symbol<int (*)(void *)>("sqlite3_finalize");
  void openFile(fs::path p, bool create) {
    if (fs::exists(p))
      ensure(fs::is_regular_file(p) && !(GetFileAttributesW(p.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT));
    auto fn = symbol<int (*)(const char *, void **, int, const char *)>("sqlite3_open_v2");
    ensure(fn(utf(p.wstring()).c_str(), &db, create ? 6 : 2, nullptr) == 0);
    exec("PRAGMA trusted_schema=OFF; PRAGMA synchronous=FULL;");
    if (create)
      exec("CREATE TABLE IF NOT EXISTS catalog(id INTEGER PRIMARY KEY, data BLOB NOT NULL)");
  }
  void exec(const string &s) {
    auto fn =
        symbol<int (*)(void *, const char *, int (*)(void *, int, char **, char **), void *, char **)>(
            "sqlite3_exec");
    ensure(fn(db, s.c_str(), nullptr, nullptr, nullptr) == 0);
  }
  J read() {
    auto prepare =
        symbol<int (*)(void *, const char *, int, void **, const char **)>("sqlite3_prepare_v2");
    ensure(prepare(db, "SELECT data FROM catalog WHERE id=1", -1, &stmt, nullptr) == 0);
    ensure(symbol<int (*)(void *)>("sqlite3_step")(stmt) == 100);
    int size = symbol<int (*)(void *, int)>("sqlite3_column_bytes")(stmt, 0);
    ensure(size > 0 && size <= PROFILE_LIMIT + 4096);
    auto bytes = symbol<const void *(*)(void *, int)>("sqlite3_column_blob")(stmt, 0);
    DATA_BLOB in{DWORD(size), (BYTE *)bytes}, out{};
    ensure(bytes &&
           CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out));
    auto value = J::parse(out.pbData, out.pbData + out.cbData, nullptr, false);
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    ensure(!value.is_discarded());
    return value;
  }
  void write(const J &value) {
    auto raw = dump(value);
    struct Clear {
      string &s;
      ~Clear() {
        SecureZeroMemory(s.data(), s.size());
      }
    } clear{raw};
    ensure(raw.size() <= PROFILE_LIMIT);
    DATA_BLOB in{DWORD(raw.size()), (BYTE *)raw.data()}, out{};
    ensure(CryptProtectData(&in, L"Aether", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out));
    auto prepare =
        symbol<int (*)(void *, const char *, int, void **, const char **)>("sqlite3_prepare_v2");
    int status = prepare(db, "INSERT OR REPLACE INTO catalog(id,data) VALUES(1,?)", -1, &stmt, nullptr);
    if (!status)
      status = symbol<int (*)(void *, int, const void *, int, void (*)(void *))>("sqlite3_bind_blob")(
          stmt, 1, out.pbData, out.cbData, nullptr);
    if (!status)
      status = symbol<int (*)(void *)>("sqlite3_step")(stmt);
    if (stmt) {
      finalize(stmt);
      stmt = nullptr;
    }
    LocalFree(out.pbData);
    ensure(status == 101);
  }
};
