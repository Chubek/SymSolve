#pragma once

#include "../SymSolve-Plugin.hpp"

#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace symsolve {

class PlotStub : public UIPlugin {
public:
  std::string id() const override { return "PlotStub"; }

  std::vector<std::pair<double, double>> sample(const ExprPtr &expr, const std::string &var,
                                                double start, double end, std::size_t points) const {
    std::vector<std::pair<double, double>> out;
    if (points == 0) return out;
    if (points == 1) {
      Env env{{var, start}};
      out.emplace_back(start, evaluate(expr, env));
      return out;
    }
    out.reserve(points);
    const double step = (end - start) / static_cast<double>(points - 1);
    for (std::size_t i = 0; i < points; ++i) {
      double x = start + static_cast<double>(i) * step;
      Env env{{var, x}};
      out.emplace_back(x, evaluate(expr, env));
    }
    return out;
  }

  std::string render_ascii(const std::vector<std::pair<double, double>> &samples) const {
    std::ostringstream out;
    out << "x,y\n";
    for (const auto &p : samples) out << p.first << "," << p.second << "\n";
    return out.str();
  }
};

} // namespace symsolve

PluginName("PlotStub")
PluginSummary("Plot sampling and ASCII export plugin")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::PlotStub)
