#pragma once

#include "../SymSolve-Plugin.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace symsolve {

class CSVIO : public IOPlugin {
public:
  std::string id() const override { return "CSVIO"; }

  std::string export_pairs(const std::vector<std::pair<std::string, double>> &rows) const {
    std::ostringstream out;
    out << "name,value\n";
    for (const auto &row : rows) out << escape(row.first) << "," << row.second << "\n";
    return out.str();
  }

  std::vector<std::pair<std::string, double>> import_pairs(const std::string &csv_text) const {
    std::istringstream in(csv_text);
    std::string line;
    std::vector<std::pair<std::string, double>> rows;
    bool header_seen = false;
    while (std::getline(in, line)) {
      if (line.empty()) continue;
      if (!header_seen) {
        header_seen = true;
        continue;
      }
      auto fields = split_csv_line(line);
      if (fields.size() != 2) throw std::runtime_error("CSVIO expected 2 columns");
      rows.emplace_back(unescape(fields[0]), std::stod(fields[1]));
    }
    return rows;
  }

private:
  static std::string escape(const std::string &s) {
    if (s.find_first_of(",\"\n") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
      if (c == '"') out += "\"\"";
      else out += c;
    }
    out += "\"";
    return out;
  }

  static std::string unescape(const std::string &s) {
    if (s.size() < 2 || s.front() != '"' || s.back() != '"') return s;
    std::string out;
    for (std::size_t i = 1; i + 1 < s.size(); ++i) {
      if (s[i] == '"' && i + 1 < s.size() - 1 && s[i + 1] == '"') {
        out.push_back('"');
        ++i;
      } else {
        out.push_back(s[i]);
      }
    }
    return out;
  }

  static std::vector<std::string> split_csv_line(const std::string &line) {
    std::vector<std::string> out;
    std::string field;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
      char c = line[i];
      if (quoted) {
        if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') {
          field.push_back('"');
          ++i;
        } else if (c == '"') {
          quoted = false;
        } else {
          field.push_back(c);
        }
      } else {
        if (c == ',') {
          out.push_back(field);
          field.clear();
        } else if (c == '"') {
          quoted = true;
        } else {
          field.push_back(c);
        }
      }
    }
    out.push_back(field);
    return out;
  }
};

} // namespace symsolve

PluginName("CSVIO")
PluginSummary("CSV import/export plugin")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::CSVIO)
