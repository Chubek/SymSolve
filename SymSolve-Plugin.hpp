#pragma once

#include "SymSolve.hpp"

#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace symsolve {

struct PluginMetadata {
  std::string name;
  std::string summary;
  std::string documentation_file;
  std::string documentation_dir;
  std::vector<std::string> authors;
  std::string maintainer;
  std::string license_name;
  std::string license_file;
  std::string main_class;
};

class Plugin {
public:
  virtual ~Plugin() = default;
  virtual std::string id() const = 0;
};

class IOPlugin : public Plugin {};
class UIPlugin : public Plugin {};

struct NumericOptions {
  double tolerance{1e-9};
  std::size_t max_iterations{64};
  double initial_guess{0.0};
};

struct NumericResult {
  bool ok{false};
  std::string message;
  std::optional<double> root;
  std::size_t iterations{0};
};

class NumericPlugin : public Plugin {
public:
  virtual NumericResult solve_numeric(const ExprPtr &equation, const std::string &var, const NumericOptions &options) = 0;
};

using PluginFactory = std::function<std::unique_ptr<Plugin>()>;

inline std::unordered_map<std::string, PluginFactory> &plugin_registry() {
  static std::unordered_map<std::string, PluginFactory> registry;
  return registry;
}

inline void register_plugin(const std::string &name, PluginFactory factory) { plugin_registry()[name] = std::move(factory); }

inline std::unique_ptr<Plugin> create_plugin(const std::string &name) {
  auto it = plugin_registry().find(name);
  if (it == plugin_registry().end()) return nullptr;
  return it->second();
}

} // namespace symsolve

#define SYMSOLVE_PLUGIN_JOIN2(a, b) a##b
#define SYMSOLVE_PLUGIN_JOIN(a, b) SYMSOLVE_PLUGIN_JOIN2(a, b)
#define SYMSOLVE_PLUGIN_UNIQ(prefix) SYMSOLVE_PLUGIN_JOIN(prefix, __COUNTER__)
#define PluginName(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_NAME_) = v;
#define PluginSummary(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_SUMMARY_) = v;
#define PluginDocumentationFile(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_DOC_FILE_) = v;
#define PluginDocumentationDir(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_DOC_DIR_) = v;
#define PluginAuthor(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_AUTHOR_) = v;
#define PluginMaintainer(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_MAINTAINER_) = v;
#define PluginLicenseName(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_LICENSE_) = v;
#define PluginLicenseFile(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_LICENSE_FILE_) = v;
#define PluginMainClass(v) inline constexpr const char *SYMSOLVE_PLUGIN_UNIQ(SYMSOLVE_PLUGIN_MAIN_CLASS_) = #v;
