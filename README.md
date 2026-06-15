# SymSolve

`SymSolve` is a compact symbolic math toolkit in modern C++20 with:
- a header-only core API (`SymSolve.hpp`);
- a lightweight plugin API (`SymSolve-Plugin.hpp`);
- bundled standard plugins (`stdplugin/*.hpp`, including `SymSolve-AppleSeed.hpp`);
- a CLI (`symsolve-cli`).

It targets practical symbolic workflows: parse, simplify, substitute, evaluate, differentiate, and solve small equation classes.

## Feature Set

Core expression model:
- numbers (integer, rational, decimal-to-rational);
- symbols;
- unary negation;
- binary `+ - * / ^`;
- function calls (`sin`, `cos`, `tan`, `exp`, `log`, `sqrt`);
- equations (`lhs = rhs`).

Core operations:
- `parse` / `try_parse`;
- `to_string`;
- `simplify` (conservative, assumption-safe);
- `substitute`;
- `evaluate` / `try_evaluate`;
- `differentiate` / `try_differentiate`;
- `solve_linear`, `solve_quadratic`, `solve`.

Solver scope:
- linear equations in one variable;
- quadratic equations in one variable (real roots only);
- unsupported classes fail explicitly.

## Layout

- `SymSolve.hpp` — header-only symbolic core.
- `SymSolve-Plugin.hpp` — plugin interfaces, metadata macros, static registry.
- `stdplugin/` — bundled standard plugin headers.
- `symsolve-cli.cpp` — CLI and REPL.
- `examples/` — focused usage samples.
- `tests/test_symsolve.cpp` — regression and CLI smoke tests.
- `docs/` — grammar, DSL, plugins, and CLI docs.

## Build

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Install

```bash
cmake --install build --prefix /your/prefix
```

Installed artifacts:
- headers (`SymSolve.hpp`, `SymSolve-Plugin.hpp`);
- standard plugins under `${CMAKE_INSTALL_INCLUDEDIR}/stdplugin` (toggle: `SYMSOLVE_INSTALL_STDPLUGIN`);
- `symsolve-cli`;
- pkg-config file (`symsolve.pc`);
- docs/syntax files (configurable in CMake options).

## Quick C++ Usage

```cpp
#include "SymSolve.hpp"
#include <iostream>

int main() {
  auto e = symsolve::parse("sin(x) + x^2");
  auto s = symsolve::simplify(e);
  auto d = symsolve::simplify(symsolve::differentiate(s, "x"));
  std::cout << symsolve::to_string(s) << "\n";
  std::cout << symsolve::to_string(d) << "\n";
}
```

Non-throwing wrappers:

```cpp
auto p = symsolve::try_parse("x + 1");
if (!p.ok) { /* p.error */ }
```

## CLI

Common commands:

```bash
symsolve-cli --help
symsolve-cli --version
symsolve-cli -c "x^2 - 5*x + 6 = 0"
symsolve-cli script.txt
```

REPL directives:
- `%help`, `%quit`;
- `%vars`, `%plugins`;
- `%run <expr>`, `%load <file>`;
- `%save-session <file>`, `%load-session <file>`;
- `%highlight on|off`;
- `%simd AVX2|SSE4|NEON|off` (optional, runtime toggle when supported);
- `%plugin load|unload <name>`;
- `%plugin list-installed`;
- `%plugin install <header>`.
- `%plugin install-stdplugin`.

Plugin helper commands:

```bash
symsolve-cli plugin --init --name Foo --derive Numeric
symsolve-cli plugin --install Foo-SymSolve.hpp
symsolve-cli plugin --install-stdplugin
symsolve-cli plugin --list-installed
```

Compile helper:

```bash
symsolve-cli compile my_tool.cpp -O2 -o my_tool
```

## Plugin Model (MVP)

- registration is header/static (`register_plugin`, `create_plugin`);
- no runtime shared-object loading in current MVP;
- plugin metadata macros are provided for authoring.

## Environment

- `SYMSOLVE_HOME` overrides `$HOME` for plugin install/list resolution.
- `SYMSOLVE_NO_STDPLUGIN_AUTO_INSTALL=1` disables default bundled-stdplugin auto-copy to user plugin dir.

## Optional SIMD Runtime Toggle

- SymSolve keeps scalar evaluation as default.
- If Simdette headers are available at build time, users can enable SIMD at runtime:
  - C++ API: `symsolve::enable_simd("AVX2" | "SSE4" | "NEON" | "off")`
  - C++ API status: `symsolve::simd_status()`, `symsolve::simd_enabled()`, `symsolve::disable_simd()`
  - CLI directive: `%simd AVX2|SSE4|NEON|off`, `%simd` for current status, `%simd list` for compiled modes.
- Enabling is validated against both compiled backend availability and runtime architecture support. Unsupported requests fail safely and keep current mode.

## Stability Notes

- simplification is intentionally conservative; no assumption-sensitive rewrites by default;
- parser precedence is documented in `docs/SymSolve.ebnf`;
- exponentiation is right-associative;
- unary minus binds after exponentiation (`-x^2` parses as `-(x^2)`).

## License

Repository-local policy applies.
