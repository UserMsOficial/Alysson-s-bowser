namespace isolated_data {
map<fs::path, Context> waiting;
bool directory(const fs::path &p) {
  DWORD flags = GetFileAttributesW(p.c_str());
  return flags != INVALID_FILE_ATTRIBUTES && (flags & FILE_ATTRIBUTE_DIRECTORY) &&
         !(flags & FILE_ATTRIBUTE_REPARSE_POINT);
}
DWORD owner(const wstring &name) {
  if (name.empty() || name.size() > 52 || name.front() == L'-' || name.back() == L'-' ||
      name.find(L"--") != wstring::npos || count(name.begin(), name.end(), L'-') != 2 ||
      name.find_first_not_of(L"0123456789-") != wstring::npos)
    return 0;
  auto n = wcstoull(name.c_str(), nullptr, 10);
  return n <= MAXDWORD ? DWORD(n) : 0;
}
void removeFolder(fs::path path) {
  for (int i = 0; i < 5 && directory(path.parent_path()) && directory(path); i++) {
    error_code ec;
    fs::remove_all(path, ec);
    if (!ec)
      return;
    Sleep(150 * (i + 1));
  }
}
void sweep(const fs::path &root) {
  if (!directory(root))
    return;
  error_code ec;
  for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
    auto path = it->path();
    auto pid = owner(path.filename().wstring());
    if (!pid)
      continue;
    HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, pid);
    bool gone =
        h ? WaitForSingleObject(h, 0) == WAIT_OBJECT_0 : GetLastError() == ERROR_INVALID_PARAMETER;
    if (h)
      CloseHandle(h);
    if (gone)
      removeFolder(path);
  }
}
void watch(Context ctx, const fs::path &path) {
  if (!ctx)
    return;
  EventRegistrationToken token{};
  if (SUCCEEDED(
          ctx->add_BrowserProcessExited(CB(BrowserProcessExitedEventHandler,
                                           [path](Env *, ICoreWebView2BrowserProcessExitedEventArgs *) {
                                             defer([path] {
                                               waiting.erase(path);
                                               thread(removeFolder, path).detach();
                                             });
                                           }),
                                        &token)))
    waiting[path] = ctx;
}
} // namespace isolated_data
