#include "logger.hpp"

#include <atomic>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <lawnch/lawnch.h>
#include <mutex>

namespace Wlawnch::Logger {

namespace {

constexpr int WIDTH_LEVEL = 8;
constexpr int WIDTH_NAME = 15;

class LogEngine {
public:
  static LogEngine &instance() {
    static LogEngine eng;
    return eng;
  }

  void configure(const std::string &path, bool verbose, bool print_logs) {
    std::lock_guard<std::mutex> lock(mutex_);
    verbose_ = verbose;
    print_logs_ = print_logs;

    if (file_.is_open()) {
      file_.close();
    }
    if (!print_logs && !path.empty()) {
      file_.open(path, std::ios::out | std::ios::app);
    }
  }

  void write(std::string_view name, LogLevel level, std::string_view message) {
    if (!verbose_.load() && level == LogLevel::DEBUG) {
      return;
    }

    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);

    std::lock_guard<std::mutex> lock(mutex_);
    auto tm_now = *std::localtime(&t);

    bool is_stdout = print_logs_ || !file_.is_open();
    std::ostream &out = is_stdout ? std::cout : file_;

    out << "[" << std::put_time(&tm_now, "%Y-%m-%d %H:%M:%S") << "] "
        << "[" << std::right << std::setw(WIDTH_LEVEL) << level_str(level)
        << "] "
        << "[" << std::right << std::setw(WIDTH_NAME) << name << "] "
        << message << "\n";
    if (is_stdout)
      out.flush();
  }

private:
  const char *level_str(LogLevel level) const {
    switch (level) {
    case LogLevel::DEBUG:
      return "DEBUG";
    case LogLevel::INFO:
      return "INFO";
    case LogLevel::WARNING:
      return "WARNING";
    case LogLevel::ERROR:
      return "ERROR";
    case LogLevel::CRITICAL:
      return "CRITICAL";
    default:
      return "UNKNOWN";
    }
  }

  std::ofstream file_;
  std::mutex mutex_;
  std::atomic<bool> verbose_{false};
  std::atomic<bool> print_logs_{false};
};

} // namespace

void init(const std::string &file_path, bool verbose, bool print_logs) {
  LogEngine::instance().configure(file_path, verbose, print_logs);
  lawnch_set_logging(file_path.c_str(), verbose, print_logs);
}

void log(std::string_view logger_name, LogLevel level,
         std::string_view message) {
  LogEngine::instance().write(logger_name, level, message);
}

} // namespace Wlawnch::Logger
