#pragma once

#include "../SymSolve-Plugin.hpp"

#include <string>
#include <vector>

namespace symsolve {

class Explain : public UIPlugin {
public:
  std::string id() const override { return "Explain"; }

  std::vector<std::string> explain_simplify(const ExprPtr &expr) const {
    std::vector<std::string> out;
    out.push_back("input: " + to_string(expr));
    auto s = simplify(expr);
    out.push_back("simplified: " + to_string(s));
    if (is_zero(s)) out.push_back("classification: zero");
    else if (is_one(s)) out.push_back("classification: one");
    else out.push_back("classification: symbolic");
    return out;
  }

  std::vector<std::string> explain_derivative(const ExprPtr &expr, const std::string &var) const {
    std::vector<std::string> out;
    out.push_back("input: " + to_string(expr));
    out.push_back("variable: " + var);
    auto d = differentiate(expr, var);
    out.push_back("raw derivative: " + to_string(d));
    out.push_back("simplified derivative: " + to_string(simplify(d)));
    return out;
  }
};

} // namespace symsolve

PluginName("Explain")
PluginSummary("Parse/simplification/derivative explanation plugin")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::Explain)
