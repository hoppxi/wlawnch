#pragma once

#include <string>
#include <string_view>

namespace Wlawnch::Str {

std::string trim(const std::string &str);
std::string to_lower_copy(const std::string &str);
std::string replace_all(std::string str, const std::string &from,
                        const std::string &to);
bool iequals(std::string_view a, std::string_view b);
bool is_url(const std::string &str);
size_t hash(const std::string &str);

} // namespace Wlawnch::Str
