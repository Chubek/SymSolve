#include "stdplugin/SymSolve-AppleSeed.hpp"
#include "stdplugin/SymSolve-CSVIO.hpp"
#include "stdplugin/SymSolve-Explain.hpp"
#include "stdplugin/SymSolve-ExtraTrig.hpp"
#include "stdplugin/SymSolve-FormatterDemo.hpp"
#include "stdplugin/SymSolve-JSONIO.hpp"
#include "stdplugin/SymSolve-PlotStub.hpp"
#include "stdplugin/SymSolve-PolyTools.hpp"
#include "stdplugin/SymSolve-SessionTools.hpp"
#include "stdplugin/SymSolve-UnitsLite.hpp"
#include "SymSolve.hpp"

#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <filesystem>

static void require(bool cond, const char *msg) {
  if (!cond) throw std::runtime_error(msg);
}

int main() {
  {
    auto expr = symsolve::parse("1 + 2 * 3");
    auto simp = symsolve::simplify(expr);
    require(symsolve::to_string(simp) == "7", "simplify const fold");
  }
  {
    auto expr = symsolve::parse("x + 0");
    auto simp = symsolve::simplify(expr);
    require(symsolve::to_string(simp) == "x", "x+0");
  }
  {
    auto expr = symsolve::parse("x^3");
    auto d = symsolve::simplify(symsolve::differentiate(expr, "x"));
    require(symsolve::to_string(d) == "(3 * (x ^ 2))", "power derivative");
  }
  {
    auto expr = symsolve::parse("-x^2");
    require(symsolve::to_string(expr) == "-((x ^ 2))", "unary minus after power");
  }
  {
    auto expr = symsolve::parse("2^3^2");
    require(symsolve::to_string(expr) == "(2 ^ (3 ^ 2))", "pow right associative");
  }
  {
    auto expr = symsolve::parse("1/2 + 1/3");
    auto simp = symsolve::simplify(expr);
    require(symsolve::to_string(simp) == "5/6", "rational fold");
  }
  {
    auto expr = symsolve::parse("1.25 + 0.75");
    auto simp = symsolve::simplify(expr);
    require(symsolve::to_string(simp) == "2", "decimal parse and fold");
  }
  {
    auto eq = symsolve::parse("x^2 + 1 = 0");
    auto r = symsolve::solve_quadratic(eq, "x");
    require(!r.ok, "negative discriminant rejected");
  }
  {
    auto eq = symsolve::parse("2*x + 4 = 0");
    auto r = symsolve::solve_linear(eq, "x");
    require(r.ok, "linear solve ok");
    require(symsolve::to_string(symsolve::simplify(r.solution)) == "-2", "linear solution");
  }
  {
    auto eq = symsolve::parse("x^2 - 5*x + 6 = 0");
    auto r = symsolve::solve_quadratic(eq, "x");
    require(r.ok, "quadratic solve ok");
    require(r.solutions.size() == 2, "quadratic 2 roots");
  }
  {
    auto expr = symsolve::parse("x + y");
    auto sub = symsolve::substitute(expr, "x", symsolve::num(5));
    symsolve::Env env{{"y", 3.0}};
    require(std::fabs(symsolve::evaluate(sub, env) - 8.0) < 1e-12, "eval");
  }
  {
    auto off = symsolve::enable_simd("off");
    require(off.ok, "simd off accepted");
    require(!symsolve::simd_enabled(), "simd disabled");
    require(symsolve::simd_status() == "off", "simd off status");
    auto bad = symsolve::enable_simd("not-a-mode");
    require(!bad.ok, "simd unknown mode rejected");
    auto modes = symsolve::simd_compiled_modes();
    (void)modes;
  }
  {
    auto expr = symsolve::parse("sqrt(9) + sin(0)");
    auto scalar = symsolve::evaluate(expr, {});
    auto try_avx2 = symsolve::enable_simd("AVX2");
    if (try_avx2.ok) {
      auto simd = symsolve::evaluate(expr, {});
      require(std::fabs(simd - scalar) < 1e-12, "simd avx2 matches scalar");
    }
    auto off = symsolve::enable_simd("off");
    require(off.ok, "simd off after optional enable");
  }
  {
    auto expr = symsolve::parse("log(0)");
    auto ev = symsolve::try_evaluate(expr, {});
    require(!ev.ok, "domain error log");
  }
  {
    auto expr = symsolve::parse("log(0)");
    auto d = symsolve::try_differentiate(expr, "x");
    require(d.ok, "differentiate log(0) should remain symbolic-safe");
  }
  {
    auto parsed = symsolve::try_parse("x + * y");
    require(!parsed.ok, "try_parse error path");
  }
  {
    symsolve::AppleSeed p;
    auto eq = symsolve::parse("x^2 - 2 = 0");
    symsolve::NumericOptions opts;
    opts.initial_guess = 1.0;
    auto nr = p.solve_numeric(eq, "x", opts);
    require(nr.ok, "appleseed converges");
    require(std::fabs(*nr.root - std::sqrt(2.0)) < 1e-6, "appleseed value");
  }
  {
    symsolve::FormatterDemo p;
    auto expr = symsolve::parse("x + 2*y");
    auto infix = p.format_infix(expr);
    auto tree = p.format_tree(expr);
    require(infix.find("x") != std::string::npos, "formatter infix");
    require(tree.find("Binary(Add)") != std::string::npos, "formatter tree");
  }
  {
    symsolve::CSVIO p;
    std::vector<std::pair<std::string, double>> rows{{"x", 1.25}, {"y", -2.0}};
    auto csv = p.export_pairs(rows);
    auto parsed = p.import_pairs(csv);
    require(parsed.size() == 2, "csv rows");
    require(parsed[0].first == "x", "csv first key");
  }
  {
    symsolve::JSONIO p;
    symsolve::Env env{{"x", 1.5}, {"y", -4.0}};
    auto json = p.export_env(env);
    auto round = p.import_env(json);
    require(round.size() == env.size(), "json env size");
    require(std::fabs(round["x"] - 1.5) < 1e-12, "json env x");
  }
  {
    symsolve::SessionTools p;
    symsolve::Env env{{"b", 2.0}, {"a", 1.0}};
    auto report = p.report_vars(env);
    auto dirs = p.directives();
    require(report.find("a=1") != std::string::npos, "session report");
    require(!dirs.empty(), "session directives");
  }
  {
    symsolve::PlotStub p;
    auto expr = symsolve::parse("x^2");
    auto samples = p.sample(expr, "x", 0.0, 2.0, 3);
    require(samples.size() == 3, "plot samples count");
    require(std::fabs(samples[2].second - 4.0) < 1e-12, "plot sample value");
    auto csv = p.render_ascii(samples);
    require(csv.find("x,y") != std::string::npos, "plot csv header");
  }
  {
    symsolve::UnitsLite p;
    auto a = p.make(symsolve::num(2), "m");
    auto b = p.make(symsolve::num(3), "m");
    auto c = p.add(a, b);
    require(p.render(c) == "5 m", "units add render");
  }
  {
    symsolve::ExtraTrig p;
    auto expr = symsolve::fn("sec", {symsolve::num(0)});
    auto simp = p.simplify_extra(expr);
    auto v = p.evaluate_extra(expr, {});
    require(symsolve::to_string(simp).find("cos") != std::string::npos, "extratrig simplify");
    require(std::fabs(v - 1.0) < 1e-12, "extratrig eval");
  }
  {
    symsolve::Explain p;
    auto lines = p.explain_simplify(symsolve::parse("x+0"));
    auto dlines = p.explain_derivative(symsolve::parse("x^2"), "x");
    require(lines.size() >= 2, "explain simplify lines");
    require(dlines.size() >= 3, "explain derivative lines");
  }
  {
    symsolve::PolyTools p;
    auto expr = symsolve::parse("x^2 + 3*x + 2");
    auto deg = p.degree(expr, "x");
    auto coeff = p.coefficients(expr, "x");
    auto hints = p.factor_hints(expr, "x");
    require(deg == 2, "poly degree");
    require(coeff[2].num == 1, "poly coeff x2");
    require(!hints.empty(), "poly hints");
  }
  {
    std::filesystem::create_directories("/tmp/symsolve_test_home_stdplugin");
    const char *cmd = "SYMSOLVE_HOME=/tmp/symsolve_test_home_stdplugin ./symsolve-cli plugin --list-installed > /tmp/symsolve_cli_stdplugin_autoinstall.txt";
    require(std::system(cmd) == 0, "stdplugin autoinstall list exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_stdplugin_autoinstall.txt", "r");
    require(f != nullptr, "stdplugin autoinstall output readable");
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(out.find("SymSolve-AppleSeed.hpp") != std::string::npos, "stdplugin appleseed installed");
  }
  {
    std::filesystem::create_directories("/tmp/symsolve_test_home_stdplugin_optout");
    const char *cmd = "SYMSOLVE_HOME=/tmp/symsolve_test_home_stdplugin_optout SYMSOLVE_NO_STDPLUGIN_AUTO_INSTALL=1 ./symsolve-cli plugin --list-installed > /tmp/symsolve_cli_stdplugin_optout.txt";
    require(std::system(cmd) == 0, "stdplugin optout list exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_stdplugin_optout.txt", "r");
    require(f != nullptr, "stdplugin optout output readable");
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(out.find("SymSolve-AppleSeed.hpp") == std::string::npos, "stdplugin optout respected");
  }
  {
    const char *cmd = "printf '%s\\n' '%plugins' '%plugin load AppleSeed' '%plugins' '%quit' | ./symsolve-cli > /tmp/symsolve_cli_smoke.txt";
    int rc = std::system(cmd);
    require(rc == 0, "cli smoke exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_smoke.txt", "r");
    require(f != nullptr, "cli smoke output readable");
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(out.find("(no plugins loaded)") != std::string::npos, "plugins empty message");
    require(out.find("plugin loaded: AppleSeed") != std::string::npos, "plugin load message");
    require(out.find("AppleSeed") != std::string::npos, "plugins listing");
  }
  {
    const char *cmd = "printf '%s\\n' '%simd' '%simd off' '%simd' '%quit' | ./symsolve-cli > /tmp/symsolve_cli_simd.txt";
    require(std::system(cmd) == 0, "cli simd directive exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_simd.txt", "r");
    require(f != nullptr, "cli simd output readable");
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(out.find("simd: off") != std::string::npos, "simd status/off output");
  }
  {
    const char *cmd = "printf '%s\\n' '%simd list' '%quit' | ./symsolve-cli > /tmp/symsolve_cli_simd_list.txt";
    require(std::system(cmd) == 0, "cli simd list exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_simd_list.txt", "r");
    require(f != nullptr, "cli simd list output readable");
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(!out.empty(), "simd list produced output");
  }
  {
    const char *cmd = "./symsolve-cli --version > /tmp/symsolve_cli_version.txt";
    require(std::system(cmd) == 0, "version exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_version.txt", "r");
    require(f != nullptr, "version output readable");
    std::string out;
    char buf[256];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(out.find("symsolve-cli 0.1.0") != std::string::npos, "version text");
  }
  {
    const char *cmd = "printf '%s\\n' 'x=2' 'x+3' '%quit' | ./symsolve-cli > /tmp/symsolve_cli_assign_eval.txt";
    require(std::system(cmd) == 0, "assignment eval exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_assign_eval.txt", "r");
    require(f != nullptr, "assignment eval output readable");
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(out.find("x = 2") != std::string::npos, "assignment output");
    require(out.find("eval: 5") != std::string::npos, "evaluation output");
  }
  {
    std::filesystem::create_directories("/tmp/symsolve_test_home/.symsolve/plugins");
    const char *prep = "printf '%s\\n' '#pragma once' > /tmp/symsolve_test_home/.symsolve/plugins/TestInstalled.hpp";
    require(std::system(prep) == 0, "prepare installed plugin header");
    const char *cmd = "printf '%s\\n' '%plugin list-installed' '%quit' | SYMSOLVE_HOME=/tmp/symsolve_test_home ./symsolve-cli > /tmp/symsolve_cli_list_installed.txt";
    require(std::system(cmd) == 0, "list installed exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_list_installed.txt", "r");
    require(f != nullptr, "list installed output readable");
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(out.find("TestInstalled.hpp") != std::string::npos, "installed plugin listed");
  }
  {
    std::filesystem::create_directories("/tmp/symsolve_test_home2");
    const char *prep = "printf '%s\\n' '#pragma once' > /tmp/symsolve_tmp_plugin.hpp";
    require(std::system(prep) == 0, "prepare plugin for repl install");
    const char *cmd = "printf '%s\\n' '%plugin install /tmp/symsolve_tmp_plugin.hpp' '%plugin list-installed' '%quit' | SYMSOLVE_HOME=/tmp/symsolve_test_home2 ./symsolve-cli > /tmp/symsolve_cli_repl_install.txt";
    require(std::system(cmd) == 0, "repl install exits");
    FILE *f = std::fopen("/tmp/symsolve_cli_repl_install.txt", "r");
    require(f != nullptr, "repl install output readable");
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) out += buf;
    std::fclose(f);
    require(out.find("symsolve_tmp_plugin.hpp") != std::string::npos, "repl install listed");
  }
  std::cout << "ok\n";
  return EXIT_SUCCESS;
}
