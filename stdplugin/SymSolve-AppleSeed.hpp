#pragma once

#include "../SymSolve-Plugin.hpp"

#include <cmath>
#include <limits>

namespace symsolve {

class AppleSeed : public NumericPlugin {
public:
  std::string id() const override { return "AppleSeed"; }

  NumericResult solve_numeric(const ExprPtr &equation, const std::string &var, const NumericOptions &options) override {
    if (!std::holds_alternative<Equation>(equation->node)) {
      return {false, "equation required", std::nullopt, 0};
    }
    auto q = std::get<Equation>(equation->node);
    auto fexpr = simplify(sub(q.lhs, q.rhs));
    auto dfdx = simplify(differentiate(fexpr, var));
    double x = options.initial_guess;
    Env env;
    for (std::size_t i = 0; i < options.max_iterations; ++i) {
      env[var] = x;
      double fx = evaluate(fexpr, env);
      double d = evaluate(dfdx, env);
      if (std::fabs(d) < std::numeric_limits<double>::epsilon()) {
        return {false, "zero derivative encountered", std::nullopt, i};
      }
      double next = x - (fx / d);
      if (std::fabs(next - x) <= options.tolerance) {
        return {true, "converged", next, i + 1};
      }
      x = next;
    }
    return {false, "did not converge within max iterations", std::nullopt, options.max_iterations};
  }
};

} // namespace symsolve

PluginName("AppleSeed")
PluginSummary("Newton-Raphson numeric solver")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::AppleSeed)
