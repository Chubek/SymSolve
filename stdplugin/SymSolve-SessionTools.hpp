#pragma once

#include "../SymSolve-Plugin.hpp"

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace symsolve {

class SessionTools : public UIPlugin {
public:
  std::string id() const override { return "SessionTools"; }

  std::string report_vars(const Env &env) const {
    std::vector<std::pair<std::string, double>> entries(env.begin(), env.end());
    std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    std::ostringstream out;
    for (const auto &it : entries) out << it.first << "=" << it.second << "\n";
    return out.str();
  }

  std::vector<std::string> directives() const {
    return {"%vars", "%save-session <file>", "%load-session <file>", "%plugins"};
  }
};

} // namespace symsolve

PluginName("SessionTools")
PluginSummary("Session utilities and directive listing plugin")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::SessionTools)
