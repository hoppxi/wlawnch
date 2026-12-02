#pragma once

#include <string>
#include <string_view>

namespace Wlawnch::Logger {

enum class LogLevel { CRITICAL, ERROR, WARNING, INFO, DEBUG };

void init(const std::string &file_path, bool verbose = false,
          bool print_logs = false);
void log(std::string_view logger_name, LogLevel level,
         std::string_view message);

} // namespace Wlawnch::Logger
