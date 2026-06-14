#include "SymSolve.hpp"

#include <iostream>

int main() {
  using namespace symsolve::dsl;
  auto x = sym("x");
  auto expr = sin(x) + x * x;
  auto d = diff(expr, x);
  std::cout << symsolve::to_string(expr) << "\n";
  std::cout << symsolve::to_string(symsolve::simplify(d)) << "\n";
  return 0;
}
