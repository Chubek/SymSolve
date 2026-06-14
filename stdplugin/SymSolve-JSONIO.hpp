#pragma once

#include "../SymSolve-Plugin.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace symsolve {

class JSONIO : public IOPlugin {
public:
  std::string id() const override { return "JSONIO"; }

  std::string export_env(const Env &env) const {
    std::ostringstream out;
    out << "{";
    bool first = true;
    for (const auto &it : env) {
      if (!first) out << ",";
      first = false;
      out << "\"" << escape(it.first) << "\":" << it.second;
    }
    out << "}";
    return out.str();
  }

  Env import_env(const std::string &json) const {
    const auto t = trim(json);
    if (t.size() < 2 || t.front() != '{' || t.back() != '}') throw std::runtime_error("JSONIO expected object");
    Env env;
    std::size_t i = 1;
    while (i + 1 < t.size()) {
      while (i + 1 < t.size() && std::isspace(static_cast<unsigned char>(t[i]))) ++i;
      if (i + 1 >= t.size() || t[i] == '}') break;
      if (t[i] != '"') throw std::runtime_error("JSONIO expected key");
      ++i;
      std::string key;
      while (i + 1 < t.size() && t[i] != '"') {
        if (t[i] == '\\' && i + 2 < t.size()) {
          key.push_back(t[i + 1]);
          i += 2;
        } else {
          key.push_back(t[i++]);
        }
      }
      if (i + 1 >= t.size() || t[i] != '"') throw std::runtime_error("JSONIO unterminated key");
      ++i;
      while (i + 1 < t.size() && std::isspace(static_cast<unsigned char>(t[i]))) ++i;
      if (i + 1 >= t.size() || t[i] != ':') throw std::runtime_error("JSONIO expected ':'");
      ++i;
      while (i + 1 < t.size() && std::isspace(static_cast<unsigned char>(t[i]))) ++i;
      std::size_t v0 = i;
      while (i + 1 < t.size() && t[i] != ',' && t[i] != '}') ++i;
      env[key] = std::stod(t.substr(v0, i - v0));
      while (i + 1 < t.size() && std::isspace(static_cast<unsigned char>(t[i]))) ++i;
      if (i + 1 < t.size() && t[i] == ',') ++i;
    }
    return env;
  }

private:
  static std::string trim(const std::string &s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
  }

  static std::string escape(const std::string &s) {
    std::string out;
    for (char c : s) {
      if (c == '"' || c == '\\') out.push_back('\\');
      out.push_back(c);
    }
    return out;
  }
};

} // namespace symsolve

PluginName("JSONIO")
PluginSummary("JSON environment import/export plugin")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::JSONIO)
