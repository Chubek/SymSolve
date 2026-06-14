#pragma once

#include "../SymSolve-Plugin.hpp"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace symsolve {

struct UnitValue {
  ExprPtr expr;
  std::string unit;
};

class UnitsLite : public IOPlugin {
public:
  std::string id() const override { return "UnitsLite"; }

  UnitValue make(const ExprPtr &expr, std::string unit) const { return {expr, std::move(unit)}; }

  UnitValue add(const UnitValue &lhs, const UnitValue &rhs) const {
    if (lhs.unit != rhs.unit) throw std::runtime_error("unit mismatch in addition");
    return {symsolve::add(lhs.expr, rhs.expr), lhs.unit};
  }

  UnitValue scale(const UnitValue &value, const ExprPtr &factor) const {
    return {symsolve::mul(value.expr, factor), value.unit};
  }

  std::string render(const UnitValue &value) const { return to_string(simplify(value.expr)) + " " + value.unit; }
};

} // namespace symsolve

PluginName("UnitsLite")
PluginSummary("Lightweight unit-tagged quantity plugin")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::UnitsLite)
