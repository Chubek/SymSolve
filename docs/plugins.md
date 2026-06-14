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

Example:
- `SymSolve-AppleSeed.hpp` implements Newton-Raphson root approximation.
