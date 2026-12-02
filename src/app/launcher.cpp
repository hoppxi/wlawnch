#include "launcher.hpp"
#include "../helpers/logger.hpp"

#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

namespace Wlawnch::App {

namespace {

bool binary_in_path(const std::string &name) {
  if (name.find('/') != std::string::npos)
    return ::access(name.c_str(), X_OK) == 0;

  const char *path_env = std::getenv("PATH");
  if (!path_env)
    return false;

  std::stringstream ss(path_env);
  std::string dir;
  while (std::getline(ss, dir, ':')) {
    if (dir.empty())
      continue;
    if (::access((fs::path(dir) / name).c_str(), X_OK) == 0)
      return true;
  }
  return false;
}

std::vector<std::string> build_argv(const LawnchAction &action,
                                    const Wlawnch::Config::LaunchPolicy &policy) {
  std::vector<std::string> argv;
  if (!policy.wrapper.empty() && !action.in_terminal) {
    argv.insert(argv.end(), policy.wrapper.begin(), policy.wrapper.end());
  }

  if (action.in_terminal) {
    std::string term = (policy.terminal.empty() || policy.terminal == "auto")
                           ? Launcher::detect_terminal()
                           : policy.terminal;
    argv.push_back(std::move(term));
    if (!policy.terminal_flag.empty())
      argv.push_back(policy.terminal_flag);
  }

  if (action.argv) {
    for (size_t i = 0; i < action.argc; ++i) {
      if (action.argv[i])
        argv.emplace_back(action.argv[i]);
    }
  }
  return argv;
}

bool spawn_detached_argv(const std::vector<std::string> &argv,
                       const std::string &cwd) {
  if (argv.empty())
    return false;

  pid_t pid = ::fork();
  if (pid < 0)
    return false;

  if (pid == 0) {
    ::setsid();
    pid_t pid2 = ::fork();
    if (pid2 < 0)
      ::_exit(1);
    if (pid2 > 0)
      ::_exit(0);

    if (!cwd.empty()) {
      if (::chdir(cwd.c_str()) != 0) {
        // Best-effort cwd change.
      }
    }

    std::vector<char *> c_args;
    c_args.reserve(argv.size() + 1);
    for (const auto &s : argv)
      c_args.push_back(const_cast<char *>(s.c_str()));
    c_args.push_back(nullptr);

    ::execvp(c_args[0], c_args.data());
    ::_exit(127);
  }

  int status = 0;
  ::waitpid(pid, &status, 0);
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

} // namespace

std::string Launcher::detect_terminal() {
  if (const char *env = std::getenv("TERMINAL");
      env && *env && binary_in_path(env)) {
    return env;
  }
  const char *candidates[] = {"foot",           "alacritty",      "kitty",
                              "wezterm",        "ghostty",        "gnome-terminal",
                              "konsole",        "xfce4-terminal", "xterm"};
  for (const char *t : candidates) {
    if (binary_in_path(t))
      return t;
  }
  return "xterm";
}

bool Launcher::spawn_exec(const LawnchAction &action,
                          const Wlawnch::Config::LaunchPolicy &policy,
                          std::string &out_error) {
  out_error.clear();
  auto argv = build_argv(action, policy);
  if (argv.empty()) {
    out_error = "LAWNCH_ACTION_EXEC has empty argv";
    return false;
  }
  std::string cwd = action.working_dir ? action.working_dir : "";
  if (!spawn_detached_argv(argv, cwd)) {
    out_error = "Failed to execute process";
    return false;
  }
  return true;
}

void Launcher::run_replace(const LawnchAction &action,
                           const Wlawnch::Config::LaunchPolicy &policy) {
  auto argv = build_argv(action, policy);
  if (argv.empty())
    ::_exit(127);

  if (action.working_dir && *action.working_dir) {
    if (::chdir(action.working_dir) != 0) {
      // Best-effort cwd change.
    }
  }

  std::vector<char *> c_args;
  c_args.reserve(argv.size() + 1);
  for (const auto &s : argv)
    c_args.push_back(const_cast<char *>(s.c_str()));
  c_args.push_back(nullptr);

  ::execvp(c_args[0], c_args.data());
  ::_exit(127);
}

bool Launcher::copy_to_clipboard(const std::string &text) {
  int pipefd[2];
  if (::pipe(pipefd) != 0)
    return false;

  pid_t pid = ::fork();
  if (pid < 0) {
    ::close(pipefd[0]);
    ::close(pipefd[1]);
    return false;
  }

  if (pid == 0) {
    ::close(pipefd[1]);
    ::dup2(pipefd[0], STDIN_FILENO);
    ::close(pipefd[0]);
    char *const argv[] = {const_cast<char *>("wl-copy"), nullptr};
    ::execvp("wl-copy", argv);
    ::_exit(127);
  }

  ::close(pipefd[0]);
  size_t off = 0;
  while (off < text.size()) {
    ssize_t n = ::write(pipefd[1], text.data() + off, text.size() - off);
    if (n > 0)
      off += static_cast<size_t>(n);
    else
      break;
  }
  ::close(pipefd[1]);

  int status = 0;
  ::waitpid(pid, &status, 0);
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

CustomOutcome Launcher::dispatch_custom(const std::string &kind,
                                        const std::string &payload,
                                        const CustomCallbacks &callbacks) {
  if (kind == "copy" || kind == "clipboard.copy") {
    if (!copy_to_clipboard(payload)) {
      Logger::log("Launcher", Logger::LogLevel::ERROR,
                  "Failed to copy custom payload via wl-copy");
    }
    return CustomOutcome::Done;
  }

  if (kind == "wlawnch.requery" || kind == "requery") {
    if (callbacks.on_requery)
      callbacks.on_requery(payload);
    return CustomOutcome::KeepOpen;
  }

  if (kind == "wlawnch.switch_module" || kind == "switch_module") {
    if (callbacks.on_switch_module)
      callbacks.on_switch_module(payload);
    return CustomOutcome::KeepOpen;
  }

  if (kind == "wlawnch.open_url" || kind == "open_url") {
    if (!payload.empty())
      spawn_detached_argv({"xdg-open", payload}, "");
    return CustomOutcome::Done;
  }

  if (kind == "notify") {
    if (!payload.empty())
      spawn_detached_argv({"notify-send", "wlawnch", payload}, "");
    return CustomOutcome::Done;
  }

  Logger::log("Launcher", Logger::LogLevel::WARNING,
              "Unhandled custom action kind '" + kind + "' (payload: '" +
                  payload + "')");
  return CustomOutcome::Unhandled;
}

} // namespace Wlawnch::App
