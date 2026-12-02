#include "modifiers.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace Wlawnch::Core::Window::Input {

namespace {

bool matches_scope(const std::vector<std::string> &scopes,
                   const std::string &active_scope) {
  if (scopes.empty())
    return true;
  for (const auto &s : scopes) {
    if (s == "*" || s == active_scope)
      return true;
  }
  return false;
}

} // namespace

void ModifierEngine::set_rules(
    std::vector<Wlawnch::Config::ModifierRule> rules) {
  rules_ = std::move(rules);
}

void ModifierEngine::clear() { rules_.clear(); }

std::string ModifierEngine::expand_abbr(const std::string &word,
                                        const std::string &scope) const {
  if (word.empty())
    return word;
  for (const auto &rule : rules_) {
    if (rule.type == "abbr" && rule.trigger == word &&
        matches_scope(rule.scopes, scope)) {
      return rule.expanded;
    }
  }
  return word;
}

std::string ModifierEngine::expand_alias(const std::string &text,
                                         const std::string &scope) const {
  if (text.empty() || rules_.empty())
    return text;

  std::string out;
  out.reserve(text.size());

  size_t i = 0;
  while (i < text.size()) {
    if (std::isspace(static_cast<unsigned char>(text[i]))) {
      out += text[i++];
      continue;
    }
    size_t start = i;
    while (i < text.size() &&
           !std::isspace(static_cast<unsigned char>(text[i]))) {
      ++i;
    }
    std::string tok = text.substr(start, i - start);
    bool replaced = false;
    for (const auto &rule : rules_) {
      if (rule.type == "alias" && rule.trigger == tok &&
          matches_scope(rule.scopes, scope)) {
        out += rule.expanded;
        replaced = true;
        break;
      }
    }
    if (!replaced) {
      out += tok;
    }
  }
  return out;
}

} // namespace Wlawnch::Core::Window::Input
