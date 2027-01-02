namespace idle {
constexpr ULONGLONG delay = 30 * 60 * 1000ULL;
set<int> pinned;
bool eligible(Ref t, bool manual) {
  if (!t || t->dead || t->retired || t->id <= 0 || t->id >= 1000000000 || !t->v || t->space >= 4 ||
      t->popupGuard || pinned.contains(t->id) || t->id == splitId || t->loading || t->suspending ||
      pendingDownload(t) || presenting == t)
    return false;
  if (!manual && (t->visible || t->id == active || !t->hidden || GetTickCount64() - t->hidden < delay ||
                  !prefs.value("discard", true)))
    return false;
  BOOL sound = TRUE;
  auto audio = AS(t->v, ICoreWebView2_8);
  return audio && SUCCEEDED(audio->get_IsDocumentPlayingAudio(&sound)) && !sound;
}
void release(Ref t, bool manual, const string &url) {
  if (!eligible(t, manual) || !http(url) || READ(t->v, Source) != url) {
    if (manual)
      toast(english ? "This tab is in use." : "Esta aba está em uso.");
    return;
  }
  int id = t->id;
  purgeSite(t);
  t->close();
  tabs.erase(id);
  send({{"event", "discarded"}, {"id", id}});
}
void sweep() {
  for (auto &[id, t] : tabs)
    if (eligible(t, false))
      send({{"event", "idle"}, {"id", id}});
}
} // namespace idle
