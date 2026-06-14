#include "SymSolve.hpp"

#include <iostream>

int main() {
  auto expr = symsolve::parse("sin(x) + x^2");
  std::cout << symsolve::to_string(expr) << "\n";
  std::cout << symsolve::to_string(symsolve::simplify(expr)) << "\n";
  std::cout << symsolve::to_string(symsolve::simplify(symsolve::differentiate(expr, "x"))) << "\n";
  return 0;
}
