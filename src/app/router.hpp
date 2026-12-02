#pragma once

#include "../config/policy.hpp"

#include <string>
#include <vector>

namespace Wlawnch::App {

struct QueryRoute {
  std::vector<std::string> modules; // empty = all enabled ABI-compatible modules
  std::string effective_term;
  std::string active_scope = "*";
};

QueryRoute resolve_query_route(const std::string &context_scope,
                               const std::string &raw_term,
                               const Wlawnch::Config::RoutingPolicy &policy);

} // namespace Wlawnch::App
