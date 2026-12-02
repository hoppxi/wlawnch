#pragma once

#include "policy.hpp"

#include <lawnch/lawnch.h>
#include <string>

namespace Wlawnch::Config {

struct BackendState {
  bool history_enable = true;
  int history_max_size = 100;
  bool pins_enable = true;
  ClientPolicy policy;
};

bool apply_backend_config(LawnchContext *ctx, const std::string &path,
                        BackendState &state, bool reset = true);

} // namespace Wlawnch::Config
