#pragma once

#include <string>

namespace Wlawnch::Proc {

std::string exec(const char *cmd);
void exec_detached(const std::string &cmd);

} // namespace Wlawnch::Proc
