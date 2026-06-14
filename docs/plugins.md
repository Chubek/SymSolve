# Plugins

Public API: `SymSolve-Plugin.hpp`.

Types:
- `symsolve::Plugin`;
- `symsolve::IOPlugin`;
- `symsolve::UIPlugin`;
- `symsolve::NumericPlugin`.

Registration:
- header/static registration through `register_plugin(name, factory)`;
- runtime shared-object loading is not implemented in MVP.

Metadata macros:
- `PluginName`;
- `PluginSummary`;
- `PluginDocumentationFile` / `PluginDocumentationDir`;
- `PluginAuthor` / `PluginMaintainer`;
- `PluginLicenseName` / `PluginLicenseFile`;
- `PluginMainClass`.

Standard plugins (`stdplugin/`):
- `SymSolve-AppleSeed.hpp`: Newton-Raphson numeric root solving for equation expressions;
- `SymSolve-FormatterDemo.hpp`: infix and tree renderers (`format_infix`, `format_tree`);
- `SymSolve-CSVIO.hpp`: CSV import/export for `(name,value)` rows;
- `SymSolve-SessionTools.hpp`: environment reports and directive catalog helpers;
- `SymSolve-PlotStub.hpp`: numeric sampling (`sample`) and ASCII/CSV rendering;
- `SymSolve-UnitsLite.hpp`: lightweight unit-tagged quantities with checked add/scale;
- `SymSolve-ExtraTrig.hpp`: `sec/csc/cot` construction, simplification, and evaluation hooks;
- `SymSolve-JSONIO.hpp`: JSON object import/export for `Env`;
- `SymSolve-Explain.hpp`: simplification/derivative explanation traces;
- `SymSolve-PolyTools.hpp`: polynomial degree, coefficient extraction, factor hints.

Install behavior:
- `symsolve-cli` installs bundled `stdplugin/*.hpp` into `~/.symsolve/plugins` (or `SYMSOLVE_HOME/.symsolve/plugins`) by default when plugin paths are initialized;
- opt-out: set `SYMSOLVE_NO_STDPLUGIN_AUTO_INSTALL=1` (also accepts `true`, `on`, `yes`);
- manual install command: `symsolve-cli plugin --install-stdplugin [--force]`.
