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
