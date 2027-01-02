void save(bool background=false) {
  if (recovery || !painted || priv || !saved.is_object())
    return;
  if (prefs.value("clearExit", false)) {
    for (auto k : {"history", "session", "workspace", "icons"})
      saved[k] = J::array();
  }
  if (!saved.contains("stars"))
    return;
  commitProfile(background);
}
string stamp() {
  SYSTEMTIME t;
  GetLocalTime(&t);
  char b[40];
  snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
           t.wSecond);
  return b;
}
extern HWND inputBox;
void status(Ref t, bool visit = false) {
  if (!t->v || t->dead || t->retired || t->id == 0)
    return;
  BOOL back = 0, next = 0, mute = 0;
  t->v->get_CanGoBack(&back);
  t->v->get_CanGoForward(&next);
  if (auto a = AS(t->v, ICoreWebView2_8))
    a->get_IsMuted(&mute);
  auto u = READ(t->v, Source);
  if (recovery && GetFocus() != inputBox && http(u))
    SetWindowText(inputBox, wide(u).c_str());
  send({{"event", "tab"},
        {"id", t->id},
        {"url", http(u) ? u : ""},
        {"title", READ(t->v, DocumentTitle)},
        {"loading", t->loading},
        {"visit", visit},
        {"back", bool(back)},
        {"next", bool(next)},
        {"mute", bool(mute)},
        {"sleep", t->sleep}});
}
void layout(Ref t, RECT r, bool show) {
  if (!t || !t->host || !t->c)
    return;
  if (!show && !t->visible && t->hidden)
    return;
  if (show) {
    int w = max(1L, r.right - r.left), h = max(1L, r.bottom - r.top);
    if (t != shell)
      SetWindowPos(t->host, HWND_TOP, r.left, r.top, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    t->c->put_Bounds({0, 0, w, h});
    if (t->low) {
      if (auto api = AS(t->v, ICoreWebView2_19))
        api->put_MemoryUsageTargetLevel(COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);
      t->low = false;
    }
    if (t->sleep) {
      if (auto a = AS(t->v, ICoreWebView2_3))
        a->Resume();
      t->sleep = false;
      status(t);
    }
    t->hidden = 0;
  } else {
    if (!t->hidden)
      t->hidden = GetTickCount64();
    if (t != shell)
      ShowWindow(t->host, SW_HIDE);
  }
  t->visible = show;
  t->c->put_IsVisible(show);
}
int leftPx = 0, splitId = 0;
int active = 0, topPx = 0, sidePx = 0;
#include "media.hpp"
#include "security.hpp"
void resize() {
  if (presenting && (presenting->dead || presenting->retired || locked || presenting->id != active ||
                     !tabs.count(active))) {
    leaveMedia(true);
    return;
  }
  RECT r{};
  GetClientRect(win, &r);
  layout(shell, r, !IsIconic(win));
  int s = full ? 0 : min((long)sidePx, r.right / 2);
  for (auto &[id, t] : tabs) {
    if (t == presenting)
      continue;
    bool side = id == -1;
    LONG left = full ? 0 : leftPx, right = r.right - s, mid = (right + left) / 2;
    bool split =
        !side && !full && !s && active > 0 && splitId != active && tabs.count(splitId) && splitId > 0;
    RECT b = {side                     ? right
              : split && id == splitId ? mid + 2
                                       : left,
              full ? 0L : (LONG)topPx,
              side                    ? r.right
              : split && id == active ? mid - 2
                                      : right,
              r.bottom};
    layout(t, b,
           !locked && !IsIconic(win) &&
               (side ? s > 0 : (id > 0 && (id == active || (split && id == splitId)))));
  }
}
