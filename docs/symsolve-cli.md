# symsolve-cli

Modes:
- REPL (default);
- `--version`;
- `-c "<expr>"`;
- file execution;
- `plugin` scaffolding/install;
- `compile` wrapper.

Evaluation/session:
- `name = expr` assigns numeric session variables;
- plain expressions attempt numeric evaluation using session variables;
- equations use `solve(...)` (`x`) with linear then quadratic fallback.

Directives:
- `%help`;
- `%quit`;
- `%vars`;
- `%plugins`;
- `%load <file>`;
- `%run <expr>`;
- `%save-session <file>`;
- `%load-session <file>`;
- `%highlight on|off`;
- `%simd AVX2|SSE4|NEON|off`;
- `%simd list`;
- `%plugin load <name>`;
- `%plugin unload <name>`.
- `%plugin list-installed`.
- `%plugin install <header>`.
- `%plugin install-stdplugin`.

Plugin directive semantics:
- session-level tracking only;
- no runtime shared-object loading in current MVP.

Environment:
- `SYMSOLVE_HOME` overrides `$HOME` for plugin install/list path resolution.
- `SYMSOLVE_NO_STDPLUGIN_AUTO_INSTALL=1` disables default stdplugin header copy into the user plugin dir.

SIMD directive semantics:
- `%simd AVX2` enables AVX2 evaluation path when available and supported by the current CPU/OS.
- `%simd SSE4` enables SSE4 evaluation path when available and supported.
- `%simd NEON` enables NEON evaluation path when available and supported.
- `%simd off` disables SIMD and returns to scalar execution.
- `%simd` or `%simd status` prints current SIMD mode.
- `%simd list` prints SIMD modes compiled into the current build.
- If the requested mode is not compiled in or not supported at runtime, the command fails clearly and keeps current mode unchanged.
