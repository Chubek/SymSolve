#include "SymSolve.hpp"

#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
using symsolve::ExprPtr;
using symsolve::to_string;
constexpr const char *kSymSolveVersion = "0.1.0";

struct Session {
  symsolve::Env vars{};
  bool highlight{false};
  std::vector<std::string> loaded_plugins{};
};

void print_help() {
  std::cout
      << "symsolve-cli usage:\n"
      << "  symsolve-cli --version\n"
      << "  symsolve-cli -c \"expr\"\n"
      << "  symsolve-cli <scriptfile>\n"
      << "  symsolve-cli plugin --init --name Foo [--derive Numeric]\n"
      << "  symsolve-cli plugin --install <header>\n"
      << "  symsolve-cli plugin --install-stdplugin [--force]\n"
      << "  symsolve-cli plugin --list-installed\n"
      << "  symsolve-cli compile <source.cpp> [compiler flags...]\n"
      << "REPL directive:\n"
      << "  %simd AVX2|SSE4|NEON|off\n"
      << "  %simd list\n";
}

std::string home_dir() {
  if (const char *custom = std::getenv("SYMSOLVE_HOME")) {
    if (std::string(custom).empty()) throw std::runtime_error("SYMSOLVE_HOME is empty");
    return custom;
  }
  const char *home = std::getenv("HOME");
  if (!home || std::string(home).empty()) throw std::runtime_error("HOME is not set");
  return home;
}

std::filesystem::path user_plugin_dir() { return std::filesystem::path(home_dir()) / ".symsolve" / "plugins"; }
std::filesystem::path bundled_stdplugin_dir() {
  if (const char *env = std::getenv("SYMSOLVE_STDPLUGIN_DIR")) {
    if (*env != '\0') return std::filesystem::path(env);
  }
  const auto cwd = std::filesystem::current_path();
  const auto direct = cwd / "stdplugin";
  if (std::filesystem::exists(direct) && std::filesystem::is_directory(direct)) return direct;
  const auto parent = cwd.parent_path() / "stdplugin";
  if (std::filesystem::exists(parent) && std::filesystem::is_directory(parent)) return parent;
  return direct;
}

bool stdplugin_auto_install_enabled() {
  const char *skip = std::getenv("SYMSOLVE_NO_STDPLUGIN_AUTO_INSTALL");
  if (!skip) return true;
  std::string v(skip);
  std::transform(v.begin(), v.end(), v.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return !(v == "1" || v == "true" || v == "on" || v == "yes");
}

void install_stdplugin_headers(bool force_overwrite = false) {
  const auto src_dir = bundled_stdplugin_dir();
  if (!std::filesystem::exists(src_dir) || !std::filesystem::is_directory(src_dir)) return;
  for (const auto &entry : std::filesystem::directory_iterator(src_dir)) {
    if (!entry.is_regular_file()) continue;
    if (entry.path().extension() != ".hpp") continue;
    const auto dst = user_plugin_dir() / entry.path().filename();
    if (!force_overwrite && std::filesystem::exists(dst)) continue;
    std::filesystem::copy_file(entry.path(), dst, force_overwrite ? std::filesystem::copy_options::overwrite_existing
                                                                   : std::filesystem::copy_options::none);
  }
}

void ensure_user_paths() {
  std::filesystem::create_directories(user_plugin_dir());
  if (stdplugin_auto_install_enabled()) install_stdplugin_headers(false);
}

std::string trim_copy(const std::string &x) {
  auto p = x.find_first_not_of(" \t\r\n");
  auto q = x.find_last_not_of(" \t\r\n");
  if (p == std::string::npos) return {};
  return x.substr(p, q - p + 1);
}

bool valid_identifier(const std::string &name) {
  if (name.empty()) return false;
  if (!(std::isalpha(static_cast<unsigned char>(name.front())) || name.front() == '_')) return false;
  for (char c : name) {
    if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_')) return false;
  }
  return true;
}

std::string plugin_boilerplate(const std::string &name, const std::string &derive) {
  std::ostringstream out;
  out << "#pragma once\n"
      << "#include \"SymSolve-Plugin.hpp\"\n\n"
      << "namespace symsolve {\n"
      << "class " << name << " : public " << derive << "Plugin {\n"
      << "public:\n"
      << "  std::string id() const override { return \"" << name << "\"; }\n";
  if (derive == "Numeric") {
    out << "  NumericResult solve_numeric(const ExprPtr &equation, const std::string &var,\n"
        << "                             const NumericOptions &) override {\n"
        << "    return {false, \"not implemented\", std::nullopt, 0};\n"
        << "  }\n";
  }
  out << "};\n"
      << "} // namespace symsolve\n\n"
      << "PluginName(\"" << name << "\")\n"
      << "PluginSummary(\"Generated plugin\")\n"
      << "PluginMainClass(symsolve::" << name << ")\n";
  return out.str();
}

void cmd_plugin(const std::vector<std::string> &args) {
  ensure_user_paths();
  if (args.size() >= 3 && args[0] == "--init" && args[1] == "--name") {
    std::string name = trim_copy(args[2]);
    if (!valid_identifier(name)) throw std::runtime_error("invalid plugin name: " + name);
    std::string derive = "Plugin";
    for (std::size_t i = 3; i + 1 < args.size(); ++i) {
      if (args[i] == "--derive") derive = args[i + 1];
    }
    const std::filesystem::path out = name + "-SymSolve.hpp";
    if (std::filesystem::exists(out)) throw std::runtime_error("refusing to overwrite " + out.string());
    std::ofstream os(out);
    if (!os) throw std::runtime_error("failed to open " + out.string());
    os << plugin_boilerplate(name, derive);
    std::cout << "initialized " << out.string() << "\n";
    return;
  }
  if (args.size() == 2 && args[0] == "--install") {
    std::filesystem::path src = args[1];
    if (!std::filesystem::exists(src)) throw std::runtime_error("missing plugin header: " + src.string());
    std::filesystem::path dst = user_plugin_dir() / src.filename();
    if (std::filesystem::exists(dst)) throw std::runtime_error("refusing to overwrite " + dst.string());
    std::filesystem::copy_file(src, dst);
    std::cout << "installed " << dst.string() << "\n";
    return;
  }
  if ((args.size() == 1 && args[0] == "--install-stdplugin")
      || (args.size() == 2 && args[0] == "--install-stdplugin" && args[1] == "--force")) {
    install_stdplugin_headers(args.size() == 2);
    std::cout << "installed stdplugin headers into " << user_plugin_dir().string() << "\n";
    return;
  }
  if (args.size() == 1 && args[0] == "--list-installed") {
    ensure_user_paths();
    std::vector<std::string> entries;
    for (const auto &it : std::filesystem::directory_iterator(user_plugin_dir())) {
      if (it.is_regular_file()) entries.push_back(it.path().filename().string());
    }
    std::sort(entries.begin(), entries.end());
    if (entries.empty()) {
      std::cout << "(no installed plugin headers)\n";
      return;
    }
    for (const auto &name : entries) std::cout << name << "\n";
    return;
  }
  throw std::runtime_error("invalid plugin command");
}

void cmd_compile(const std::vector<std::string> &args) {
  if (args.empty()) throw std::runtime_error("compile requires a source file");
  std::string compiler = std::getenv("CXX") ? std::getenv("CXX") : "c++";
  std::filesystem::path root = std::filesystem::current_path();
  if (args[0].find('"') != std::string::npos) throw std::runtime_error("invalid source path");
  std::ostringstream cmd;
  cmd << compiler << " -std=c++20 -I\"" << root.string() << "\" -I\"" << user_plugin_dir().string() << "\"";
  const auto simdette_include = root / "Simdette" / "include";
  if (std::filesystem::exists(simdette_include) && std::filesystem::is_directory(simdette_include)) {
    cmd << " -I\"" << simdette_include.string() << "\"";
  }
  cmd << " \"" << args[0] << "\"";
  for (std::size_t i = 1; i < args.size(); ++i) {
    if (args[i].find('"') != std::string::npos) throw std::runtime_error("unsupported quote in compile flags");
    cmd << " " << args[i];
  }
  int rc = std::system(cmd.str().c_str());
  if (rc != 0) throw std::runtime_error("compile command failed");
}

void run_text(const std::string &line, Session &session) {
  const auto assign = line.find('=');
  if (assign != std::string::npos && line.find("==") == std::string::npos && line.find("!=") == std::string::npos) {
    const std::string lhs = line.substr(0, assign);
    const std::string rhs = line.substr(assign + 1);
    const auto var = trim_copy(lhs);
    if (valid_identifier(var)) {
      auto parsed = symsolve::try_parse(rhs);
      if (!parsed.ok) throw std::runtime_error(parsed.error);
      auto eval = symsolve::try_evaluate(parsed.value, session.vars);
      if (!eval.ok) throw std::runtime_error(eval.error);
      double value = eval.value;
      session.vars[var] = value;
      std::cout << var << " = " << value << "\n";
      return;
    }
  }
  auto parsed = symsolve::try_parse(line);
  if (!parsed.ok) throw std::runtime_error(parsed.error);
  auto expr = parsed.value;
  std::cout << "parsed: " << to_string(expr) << "\n";
  auto simp = symsolve::simplify(expr);
  std::cout << "simplified: " << to_string(simp) << "\n";
  if (std::holds_alternative<symsolve::Equation>(simp->node)) {
    auto solved = symsolve::solve(simp, "x");
    if (solved.ok) {
      std::cout << "solve x:";
      if (!solved.solutions.empty()) {
        for (const auto &s : solved.solutions) std::cout << " " << to_string(s);
      } else if (solved.solution) {
        std::cout << " " << to_string(solved.solution);
      }
      std::cout << "\n";
    } else {
      std::cout << "solve: " << solved.message << "\n";
    }
  } else {
    auto d = symsolve::try_differentiate(simp, "x");
    if (!d.ok) throw std::runtime_error(d.error);
    std::cout << "d/dx: " << to_string(symsolve::simplify(d.value)) << "\n";
    auto ev = symsolve::try_evaluate(simp, session.vars);
    if (ev.ok) std::cout << "eval: " << ev.value << "\n";
  }
}

void handle_directive(const std::string &line, Session &session) {
  if (line == "%help") {
    std::cout << "%help %quit %vars %plugins %highlight on|off %simd AVX2|SSE4|NEON|off|list %load <file> %run <expr> %save-session <file> %load-session <file> %plugin load|unload <name> %plugin list-installed %plugin install <header>\n";
    return;
  }
  if (line == "%simd list") {
    const auto modes = symsolve::simd_compiled_modes();
    if (modes.empty()) {
      std::cout << "(no SIMD backends compiled)\n";
      return;
    }
    for (const auto &mode : modes) std::cout << mode << "\n";
    return;
  }
  if (line == "%simd" || line == "%simd status") {
    std::cout << "simd: " << symsolve::simd_status() << "\n";
    return;
  }
  if (line.rfind("%simd ", 0) == 0) {
    const auto mode = trim_copy(line.substr(6));
    auto set = symsolve::enable_simd(mode);
    if (!set.ok) throw std::runtime_error(set.error);
    std::cout << "simd: " << symsolve::simd_status() << "\n";
    return;
  }
  if (line == "%plugins") {
    if (session.loaded_plugins.empty()) {
      std::cout << "(no plugins loaded)\n";
      return;
    }
    for (const auto &name : session.loaded_plugins) {
      std::cout << name << "\n";
    }
    return;
  }
  if (line == "%vars") {
    for (const auto &[k, v] : session.vars) std::cout << k << "=" << v << "\n";
    return;
  }
  if (line == "%highlight on") {
    session.highlight = true;
    std::cout << "highlight: on\n";
    return;
  }
  if (line == "%highlight off") {
    session.highlight = false;
    std::cout << "highlight: off\n";
    return;
  }
  if (line.rfind("%run ", 0) == 0) {
    run_text(line.substr(5), session);
    return;
  }
  if (line.rfind("%load ", 0) == 0) {
    std::ifstream in(line.substr(6));
    if (!in) throw std::runtime_error("cannot open file");
    std::string l;
    while (std::getline(in, l)) if (!l.empty()) run_text(l, session);
    return;
  }
  if (line.rfind("%save-session ", 0) == 0) {
    std::ofstream out(line.substr(14));
    if (!out) throw std::runtime_error("cannot write session file");
    for (const auto &[k, v] : session.vars) out << k << "=" << v << "\n";
    return;
  }
  if (line.rfind("%load-session ", 0) == 0) {
    std::ifstream in(line.substr(14));
    if (!in) throw std::runtime_error("cannot read session file");
    std::string l;
    while (std::getline(in, l)) {
      auto p = l.find('=');
      if (p != std::string::npos) session.vars[l.substr(0, p)] = std::stod(l.substr(p + 1));
    }
    return;
  }
  if (line.rfind("%plugin load ", 0) == 0 || line.rfind("%plugin unload ", 0) == 0) {
    if (line.rfind("%plugin load ", 0) == 0) {
      const auto name = trim_copy(line.substr(13));
      if (name.empty()) throw std::runtime_error("missing plugin name");
      if (std::find(session.loaded_plugins.begin(), session.loaded_plugins.end(), name) == session.loaded_plugins.end()) {
        session.loaded_plugins.push_back(name);
      }
      std::cout << "plugin loaded: " << name << "\n";
      return;
    }
    const auto name = trim_copy(line.substr(15));
    if (name.empty()) throw std::runtime_error("missing plugin name");
    auto it = std::find(session.loaded_plugins.begin(), session.loaded_plugins.end(), name);
    if (it == session.loaded_plugins.end()) {
      std::cout << "plugin not loaded: " << name << "\n";
      return;
    }
    session.loaded_plugins.erase(it);
    std::cout << "plugin unloaded: " << name << "\n";
    return;
  }
  if (line == "%plugin list-installed") {
    ensure_user_paths();
    std::vector<std::string> entries;
    for (const auto &it : std::filesystem::directory_iterator(user_plugin_dir())) {
      if (it.is_regular_file()) entries.push_back(it.path().filename().string());
    }
    std::sort(entries.begin(), entries.end());
    if (entries.empty()) {
      std::cout << "(no installed plugin headers)\n";
      return;
    }
    for (const auto &name : entries) std::cout << name << "\n";
    return;
  }
  if (line.rfind("%plugin install ", 0) == 0) {
    ensure_user_paths();
    std::filesystem::path src = trim_copy(line.substr(16));
    if (!std::filesystem::exists(src)) throw std::runtime_error("missing plugin header: " + src.string());
    std::filesystem::path dst = user_plugin_dir() / src.filename();
    if (std::filesystem::exists(dst)) throw std::runtime_error("refusing to overwrite " + dst.string());
    std::filesystem::copy_file(src, dst);
    std::cout << "installed " << dst.string() << "\n";
    return;
  }
  if (line == "%quit") throw std::runtime_error("__quit__");
  throw std::runtime_error("unknown directive");
}

void repl() {
  Session session;
  std::string line;
  std::cout << "symsolve-cli repl. %help for directives.\n";
  while (true) {
    std::cout << "symsolve> " << std::flush;
    if (!std::getline(std::cin, line)) break;
    if (line.empty()) continue;
    try {
      if (line[0] == '%') handle_directive(line, session);
      else run_text(line, session);
    } catch (const std::exception &e) {
      if (std::string(e.what()) == "__quit__") break;
      std::cerr << "error: " << e.what() << "\n";
    }
  }
}

} // namespace

int main(int argc, char **argv) {
  try {
    if (argc == 1) {
      repl();
      return 0;
    }
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args[0] == "-h" || args[0] == "--help") {
      print_help();
      return 0;
    }
    if (args[0] == "--version") {
      std::cout << "symsolve-cli " << kSymSolveVersion << "\n";
      return 0;
    }
    if (args[0] == "-c") {
      if (args.size() < 2) throw std::runtime_error("-c requires an expression");
      Session s;
      run_text(args[1], s);
      return 0;
    }
    if (args[0] == "plugin") {
      cmd_plugin(std::vector<std::string>(args.begin() + 1, args.end()));
      return 0;
    }
    if (args[0] == "compile") {
      cmd_compile(std::vector<std::string>(args.begin() + 1, args.end()));
      return 0;
    }
    if (std::filesystem::exists(args[0])) {
      Session s;
      std::ifstream in(args[0]);
      std::string line;
      while (std::getline(in, line)) if (!line.empty()) run_text(line, s);
      return 0;
    }
    Session s;
    run_text(args[0], s);
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "symsolve-cli: " << e.what() << "\n";
    return 1;
  }
}
