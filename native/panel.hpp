namespace panel_auth {
bool allowed(const string &url) {
  if (url == "about:blank" || url.empty())
    return true;
  static const set<string> origins = {"https://chatgpt.com",
                                      "https://chat.openai.com",
                                      "https://auth.openai.com",
                                      "https://auth0.openai.com",
                                      "https://accounts.google.com",
                                      "https://login.microsoftonline.com",
                                      "https://login.live.com",
                                      "https://account.live.com",
                                      "https://appleid.apple.com",
                                      "https://account.apple.com",
                                      "https://idmsa.apple.com"};
  return origins.contains(security::origin(url));
}
int popupSpace(const Ref &t) {
  return identities_api::key(t);
}
bool isPanel(const Ref &t) {
  return popupSpace(t) == identities_api::panel;
}
bool live(const Ref &t) {
  return t && t->v && !t->retired && !t->dead && !closing && !exiting;
}
} // namespace panel_auth
