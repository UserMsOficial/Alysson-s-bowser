#pragma once
#include <algorithm>
#include <string>
#include <string_view>
namespace filters {
inline std::string_view registrable(std::string_view host) {
  using namespace std;
  static constexpr string_view rules[] = {
#include "suffixes.inc"
  };
  auto has = [](string_view v) { return binary_search(begin(rules), end(rules), v); };
  if (host.find(':') != host.npos || host.find_first_not_of("0123456789.") == host.npos)
    return host;
  auto part = host, previous = host, prior = host;
  while (true) {
    auto dot = part.find('.');
    if (has("!" + string(part)))
      return part;
    if (has(part))
      return previous;
    if (previous != part && has("*." + string(part)))
      return prior;
    if (dot == part.npos)
      return previous;
    prior = previous;
    previous = part;
    part.remove_prefix(dot + 1);
  }
}
} // namespace filters
