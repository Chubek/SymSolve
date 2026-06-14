#pragma once

#include "../SymSolve-Plugin.hpp"

#include <cmath>
#include <stdexcept>
#include <string>

namespace symsolve {

class ExtraTrig : public Plugin {
public:
  std::string id() const override { return "ExtraTrig"; }

  ExprPtr sec(const ExprPtr &x) const { return div(num(1), fn("cos", {x})); }
  ExprPtr csc(const ExprPtr &x) const { return div(num(1), fn("sin", {x})); }
  ExprPtr cot(const ExprPtr &x) const { return div(fn("cos", {x}), fn("sin", {x})); }

  ExprPtr simplify_extra(const ExprPtr &expr) const {
    if (const auto *f = std::get_if<FunctionCall>(&expr->node)) {
      if (f->args.size() == 1 && f->name == "sec") return simplify(sec(f->args[0]));
      if (f->args.size() == 1 && f->name == "csc") return simplify(csc(f->args[0]));
      if (f->args.size() == 1 && f->name == "cot") return simplify(cot(f->args[0]));
    }
    return simplify(expr);
  }

  double evaluate_extra(const ExprPtr &expr, const Env &env) const {
    if (const auto *f = std::get_if<FunctionCall>(&expr->node)) {
      if (f->args.size() != 1) throw std::runtime_error("ExtraTrig expects unary calls");
      const double x = evaluate(f->args[0], env);
      if (f->name == "sec") return 1.0 / std::cos(x);
      if (f->name == "csc") return 1.0 / std::sin(x);
      if (f->name == "cot") return std::cos(x) / std::sin(x);
    }
    return evaluate(expr, env);
  }
};

} // namespace symsolve

PluginName("ExtraTrig")
PluginSummary("Extra trigonometric function plugin")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::ExtraTrig)
