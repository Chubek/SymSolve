# Native DSL

`SymSolve.hpp` exports `symsolve::dsl`.

Core helpers:
- `symsolve::dsl::sym("x")`;
- `symsolve::dsl::sin(x)`, `cos(x)`, `exp(x)`, `log(x)`, `sqrt(x)`;
- `symsolve::dsl::diff(expr, x)`.

Production API wrappers:
- `symsolve::try_parse(text)` -> `Result<ExprPtr>`;
- `symsolve::try_evaluate(expr, env)` -> `Result<double>`;
- `symsolve::try_differentiate(expr, var)` -> `Result<ExprPtr>`.

Operators on `ExprPtr`:
- `+`, `-`, `*`, `/`.
