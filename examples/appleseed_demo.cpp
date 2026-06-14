#include "stdplugin/SymSolve-AppleSeed.hpp"

#include <iostream>

int main() {
  symsolve::AppleSeed plugin;
  auto equation = symsolve::parse("x^2 - 2 = 0");
  symsolve::NumericOptions opts;
  opts.initial_guess = 1.0;
  auto result = plugin.solve_numeric(equation, "x", opts);
  if (!result.ok) {
    std::cerr << result.message << "\n";
    return 1;
  }
  std::cout << *result.root << "\n";
  return 0;
}
