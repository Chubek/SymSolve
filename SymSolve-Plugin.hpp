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

#define PluginName(v) inline const char *SYMSOLVE_PLUGIN_NAME = v;
#define PluginSummary(v) inline const char *SYMSOLVE_PLUGIN_SUMMARY = v;
#define PluginDocumentationFile(v) inline const char *SYMSOLVE_PLUGIN_DOC_FILE = v;
#define PluginDocumentationDir(v) inline const char *SYMSOLVE_PLUGIN_DOC_DIR = v;
#define PluginAuthor(v) inline const char *SYMSOLVE_PLUGIN_AUTHOR = v;
#define PluginMaintainer(v) inline const char *SYMSOLVE_PLUGIN_MAINTAINER = v;
#define PluginLicenseName(v) inline const char *SYMSOLVE_PLUGIN_LICENSE = v;
#define PluginLicenseFile(v) inline const char *SYMSOLVE_PLUGIN_LICENSE_FILE = v;
#define PluginMainClass(v) inline const char *SYMSOLVE_PLUGIN_MAIN_CLASS = #v;
