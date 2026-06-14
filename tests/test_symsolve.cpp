#include "SymSolve-AppleSeed.hpp"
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
