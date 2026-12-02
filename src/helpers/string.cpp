#include "string.hpp"
#include <algorithm>
#include <cctype>
#include <functional>

namespace Wlawnch::Str {

std::string trim(const std::string &str) {
  auto first = std::find_if_not(str.begin(), str.end(),
                                [](unsigned char c) { return std::isspace(c); });
  if (first == str.end())
    return "";
  auto last = std::find_if_not(str.rbegin(), str.rend(),
                               [](unsigned char c) { return std::isspace(c); })
                  .base();
  return std::string(first, last);
}

std::string to_lower_copy(const std::string &str) {
  std::string out = str;
  std::transform(out.begin(), out.end(), out.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return out;
}

std::string replace_all(std::string str, const std::string &from,
                        const std::string &to) {
  if (from.empty())
    return str;
  size_t pos = 0;
  while ((pos = str.find(from, pos)) != std::string::npos) {
    str.replace(pos, from.length(), to);
    pos += to.length();
  }
  return str;
}

bool iequals(std::string_view a, std::string_view b) {
  if (a.size() != b.size())
    return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) !=
        std::tolower(static_cast<unsigned char>(b[i])))
      return false;
  }
  return true;
}

bool is_url(const std::string &str) {
  return str.rfind("https://", 0) == 0 || str.rfind("http://", 0) == 0;
}

size_t hash(const std::string &str) { return std::hash<std::string>{}(str); }

} // namespace Wlawnch::Str
