#include "fs.hpp"
#include <cstdlib>
#include <lawnch/lawnch.h>
#include <pwd.h>
#include <stdexcept>
#include <unistd.h>

namespace Wlawnch::Fs {

std::filesystem::path get_home_path() {
  if (const char *home = std::getenv("HOME")) {
    return std::filesystem::path(home);
  }
  if (struct passwd *pwd = getpwuid(getuid())) {
    return std::filesystem::path(pwd->pw_dir);
  }
  return std::filesystem::path("/");
}

std::filesystem::path expand_tilde(const std::string &path_str) {
  if (path_str.empty())
    return "";
  if (path_str[0] == '~') {
    auto home = get_home_path();
    if (path_str.length() == 1)
      return home;
    if (path_str[1] == '/')
      return home / path_str.substr(2);
  }
  return std::filesystem::path(path_str);
}

std::filesystem::path get_config_home() {
  char *p = lawnch_get_config_home();
  std::filesystem::path res = p ? p : "";
  lawnch_free_string(p);
  return res;
}

std::filesystem::path get_data_home() {
  char *p = lawnch_get_data_home();
  std::filesystem::path res = p ? p : "";
  lawnch_free_string(p);
  return res;
}

std::filesystem::path get_cache_home() {
  char *p = lawnch_get_cache_home();
  std::filesystem::path res = p ? p : "";
  lawnch_free_string(p);
  return res;
}

std::filesystem::path get_log_path(const std::string &app_name) {
  auto path = get_cache_home() / app_name;
  std::filesystem::create_directories(path);
  return path / (app_name + ".log");
}

std::filesystem::path get_socket_path(const std::string &filename) {
  const char *xdg = std::getenv("XDG_RUNTIME_DIR");
  std::filesystem::path base = (xdg && *xdg) ? xdg : "/tmp";
  return base / filename;
}

std::vector<std::string> get_data_dirs() {
  std::vector<std::string> dirs;
  int count = 0;
  char **raw = lawnch_get_data_dirs(&count);
  if (raw) {
    dirs.reserve(count);
    for (int i = 0; i < count; ++i) {
      if (raw[i])
        dirs.emplace_back(raw[i]);
    }
    lawnch_free_string_array(raw, count);
  }
  return dirs;
}

std::string make_temp_dir(const std::string &prefix) {
  std::filesystem::path temp_base = std::filesystem::temp_directory_path();
  std::string tmpl = (temp_base / (prefix + "-XXXXXX")).string();
  if (mkdtemp(tmpl.data()) == nullptr) {
    throw std::runtime_error(
        "Failed to create temporary directory with prefix: " + prefix);
  }
  return tmpl;
}

} // namespace Wlawnch::Fs
