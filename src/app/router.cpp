#include "router.hpp"

#include <cctype>

namespace Wlawnch::App {

namespace {

bool is_word_trigger(const std::string &t) {
  for (unsigned char c : t) {
    if (std::isalnum(c))
      return true;
  }
  return false;
}

bool match_prefix(const std::string &term, const std::string &trig,
                  std::string &out_rest) {
  if (term.size() < trig.size() || term.compare(0, trig.size(), trig) != 0)
    return false;

  if (term.size() == trig.size()) {
    out_rest.clear();
    return true;
  }

  char next = term[trig.size()];
  if (is_word_trigger(trig) &&
      !std::isspace(static_cast<unsigned char>(next))) {
    return false;
  }

  size_t pos = trig.size();
  while (pos < term.size() &&
         std::isspace(static_cast<unsigned char>(term[pos]))) {
    ++pos;
  }
  out_rest = term.substr(pos);
  return true;
}

} // namespace

QueryRoute resolve_query_route(const std::string &context_scope,
                               const std::string &raw_term,
                               const Wlawnch::Config::RoutingPolicy &policy) {
  QueryRoute route;
  route.effective_term = raw_term;

  // trigger prefixes override default/forced scopes if user types one
  // explicitly.
  for (const auto &[trig, mod_id] : policy.triggers) {
    std::string rest;
    if (match_prefix(raw_term, trig, rest)) {
      route.modules.push_back(mod_id);
      route.effective_term = std::move(rest);
      route.active_scope = mod_id;
      return route;
    }
  }

  if (!context_scope.empty() && context_scope != "*") {
    route.modules.push_back(context_scope);
    route.active_scope = context_scope;
    return route;
  }

  if (!policy.forced_modules.empty()) {
    route.modules = policy.forced_modules;
    if (policy.forced_modules.size() == 1)
      route.active_scope = policy.forced_modules.front();
    return route;
  }

  if (!policy.default_modules.empty()) {
    route.modules = policy.default_modules;
    if (policy.default_modules.size() == 1)
      route.active_scope = policy.default_modules.front();
    return route;
  }

  return route;
}

} // namespace Wlawnch::App
