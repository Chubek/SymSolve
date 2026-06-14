# SymSolve Guide

This guide is a short, practical introduction to the full SymSolve workflow.

## 1) Core Mental Model

SymSolve expressions are immutable trees:
- literals (integer/rational/decimal-as-rational);
- symbols;
- unary/binary operators;
- function calls;
- equation nodes.

Most APIs consume and return `ExprPtr`.

## 2) Parse, Print, Simplify

```cpp
#include "SymSolve.hpp"
#include <iostream>

int main() {
  auto expr = symsolve::parse("1/2 + x*1 + 0");
  auto simp = symsolve::simplify(expr);
  std::cout << symsolve::to_string(expr) << "\n";
  std::cout << symsolve::to_string(simp) << "\n";
}
```

Use `try_parse(...)` when failure must be handled without exceptions.

## 3) Substitute and Evaluate

```cpp
auto expr = symsolve::parse("x + y");
auto with_x = symsolve::substitute(expr, "x", symsolve::num(5));
symsolve::Env env{{"y", 3.0}};
double v = symsolve::evaluate(with_x, env); // 8
```

Use `try_evaluate(...)` for robust error handling:
- missing symbols;
- domain errors (`log(0)`, `sqrt(-1)`);
- division by zero.

## 4) Differentiate

```cpp
auto expr = symsolve::parse("sin(x) + x^3");
auto d = symsolve::simplify(symsolve::differentiate(expr, "x"));
```

Implemented rules:
- constants/symbols;
- `+ - * /`;
- power with constant exponent;
- `sin`, `cos`, `tan`, `exp`, `log`, `sqrt`.

## 5) Solve

```cpp
auto eq = symsolve::parse("x^2 - 5*x + 6 = 0");
auto r = symsolve::solve(eq, "x");
```

Behavior:
- linear solve first;
- quadratic solve second;
- explicit failure message if unsupported.

## 6) Native DSL Helpers

```cpp
using namespace symsolve::dsl;
auto x = sym("x");
auto expr = sin(x) + x * x;
auto d = diff(expr, x);
```

## 7) Plugins

Include:
- `SymSolve-Plugin.hpp` for API and metadata macros;
- `SymSolve-AppleSeed.hpp` for Newton-Raphson example.

Key interfaces:
- `symsolve::Plugin`;
- `symsolve::IOPlugin`;
- `symsolve::UIPlugin`;
- `symsolve::NumericPlugin`.

Registry:
- `register_plugin(name, factory)`;
- `create_plugin(name)`.

## 8) CLI Workflow

Run:

```bash
symsolve-cli -c "x^2 - 2 = 0"
```

Interactive:

```bash
symsolve-cli
```

Useful directives:
- `%help`, `%quit`;
- `%run <expr>`, `%load <file>`;
- `%vars`, `%plugins`;
- `%plugin install <header>`, `%plugin list-installed`.

Plugin command helpers:

```bash
symsolve-cli plugin --init --name Foo --derive Numeric
symsolve-cli plugin --install Foo-SymSolve.hpp
symsolve-cli plugin --list-installed
```

## 9) Build and Test

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## 10) Limits (Current MVP/Production Scope)

- no CAS-level advanced algebra;
- no symbolic assumptions engine;
- no runtime shared-object plugin loader;
- real-root quadratic solving only.

For grammar and command details:
- `docs/SymSolve.ebnf`
- `docs/textual-interface.md`
- `docs/symsolve-cli.md`
- `docs/plugins.md`
