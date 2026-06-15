#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#if __has_include(<simdette/setup/config.hpp>) && __has_include(<simdette/setup/detect_arch.hpp>) \
    && __has_include(<simdette/core/batch.hpp>)
#define SYMSOLVE_HAS_SIMDETTE 1
#include <simdette/setup/config.hpp>
#include <simdette/setup/detect_arch.hpp>
#include <simdette/core/batch.hpp>
#if (defined(__x86_64__) || defined(__i386__)) && __has_include(<simdette/arch/x86/sse.hpp>)
#include <simdette/arch/x86/sse.hpp>
#define SYMSOLVE_SIMDETTE_HAS_SSE_BACKEND 1
#else
#define SYMSOLVE_SIMDETTE_HAS_SSE_BACKEND 0
#endif
#if (defined(__aarch64__) || defined(__arm__) || defined(_M_ARM64) || defined(_M_ARM)) \
    && __has_include(<simdette/arch/arm/neon.hpp>)
#include <simdette/arch/arm/neon.hpp>
#define SYMSOLVE_SIMDETTE_HAS_NEON_BACKEND 1
#else
#define SYMSOLVE_SIMDETTE_HAS_NEON_BACKEND 0
#endif
#define SYMSOLVE_SIMDETTE_HAS_AVX2_BACKEND 0
#else
#define SYMSOLVE_HAS_SIMDETTE 0
#define SYMSOLVE_SIMDETTE_HAS_SSE_BACKEND 0
#define SYMSOLVE_SIMDETTE_HAS_NEON_BACKEND 0
#define SYMSOLVE_SIMDETTE_HAS_AVX2_BACKEND 0
#endif

namespace symsolve {

template <typename T>
struct Result {
  bool ok{false};
  T value{};
  std::string error{};
};

struct Rational {
  std::int64_t num{0};
  std::int64_t den{1};
};

inline std::int64_t gcd64(std::int64_t a, std::int64_t b) {
  a = std::llabs(a);
  b = std::llabs(b);
  while (b != 0) {
    std::int64_t t = a % b;
    a = b;
    b = t;
  }
  return a == 0 ? 1 : a;
}

inline Rational normalize(Rational r) {
  if (r.den == 0) {
    throw std::runtime_error("zero denominator");
  }
  if (r.den < 0) {
    r.num = -r.num;
    r.den = -r.den;
  }
  const auto g = gcd64(r.num, r.den);
  r.num /= g;
  r.den /= g;
  return r;
}

inline Rational make_rational(std::int64_t n, std::int64_t d = 1) {
  return normalize(Rational{n, d});
}

inline double to_double(Rational r) { return static_cast<double>(r.num) / static_cast<double>(r.den); }
inline Rational add(Rational a, Rational b) { return normalize({a.num * b.den + b.num * a.den, a.den * b.den}); }
inline Rational sub(Rational a, Rational b) { return normalize({a.num * b.den - b.num * a.den, a.den * b.den}); }
inline Rational mul(Rational a, Rational b) { return normalize({a.num * b.num, a.den * b.den}); }
inline Rational divr(Rational a, Rational b) {
  if (b.num == 0) throw std::runtime_error("division by zero");
  return normalize({a.num * b.den, a.den * b.num});
}

struct Expr;
using ExprPtr = std::shared_ptr<Expr>;

struct Number { Rational value{}; };
struct Symbol { std::string name; };
struct UnaryNeg { ExprPtr value; };
struct Binary {
  enum class Op { Add, Sub, Mul, Div, Pow };
  Op op{Op::Add};
  ExprPtr lhs;
  ExprPtr rhs;
};
struct FunctionCall {
  std::string name;
  std::vector<ExprPtr> args;
};
struct Equation {
  ExprPtr lhs;
  ExprPtr rhs;
};

struct Expr {
  using Node = std::variant<Number, Symbol, UnaryNeg, Binary, FunctionCall, Equation>;
  Node node;
  explicit Expr(Node n) : node(std::move(n)) {}
};

inline ExprPtr num(std::int64_t n) { return std::make_shared<Expr>(Number{make_rational(n)}); }
inline ExprPtr rat(std::int64_t n, std::int64_t d) { return std::make_shared<Expr>(Number{make_rational(n, d)}); }
inline ExprPtr sym(std::string name) { return std::make_shared<Expr>(Symbol{std::move(name)}); }
inline ExprPtr neg(const ExprPtr &e) { return std::make_shared<Expr>(UnaryNeg{e}); }
inline ExprPtr binary(Binary::Op op, const ExprPtr &lhs, const ExprPtr &rhs) { return std::make_shared<Expr>(Binary{op, lhs, rhs}); }
inline ExprPtr add(const ExprPtr &lhs, const ExprPtr &rhs) { return binary(Binary::Op::Add, lhs, rhs); }
inline ExprPtr sub(const ExprPtr &lhs, const ExprPtr &rhs) { return binary(Binary::Op::Sub, lhs, rhs); }
inline ExprPtr mul(const ExprPtr &lhs, const ExprPtr &rhs) { return binary(Binary::Op::Mul, lhs, rhs); }
inline ExprPtr div(const ExprPtr &lhs, const ExprPtr &rhs) { return binary(Binary::Op::Div, lhs, rhs); }
inline ExprPtr pow(const ExprPtr &lhs, const ExprPtr &rhs) { return binary(Binary::Op::Pow, lhs, rhs); }
inline ExprPtr fn(std::string name, std::vector<ExprPtr> args) { return std::make_shared<Expr>(FunctionCall{std::move(name), std::move(args)}); }
inline ExprPtr eq(const ExprPtr &lhs, const ExprPtr &rhs) { return std::make_shared<Expr>(Equation{lhs, rhs}); }

inline bool is_zero(const ExprPtr &e) {
  if (const auto *n = std::get_if<Number>(&e->node)) return n->value.num == 0;
  return false;
}
inline bool is_one(const ExprPtr &e) {
  if (const auto *n = std::get_if<Number>(&e->node)) return n->value.num == n->value.den;
  return false;
}

inline std::string to_string(const ExprPtr &e);

inline std::string rational_string(Rational r) {
  if (r.den == 1) return std::to_string(r.num);
  return std::to_string(r.num) + "/" + std::to_string(r.den);
}

inline std::string to_string(const ExprPtr &e) {
  if (const auto *n = std::get_if<Number>(&e->node)) return rational_string(n->value);
  if (const auto *s = std::get_if<Symbol>(&e->node)) return s->name;
  if (const auto *u = std::get_if<UnaryNeg>(&e->node)) return "-(" + to_string(u->value) + ")";
  if (const auto *b = std::get_if<Binary>(&e->node)) {
    const char *op = "?";
    switch (b->op) {
    case Binary::Op::Add: op = " + "; break;
    case Binary::Op::Sub: op = " - "; break;
    case Binary::Op::Mul: op = " * "; break;
    case Binary::Op::Div: op = " / "; break;
    case Binary::Op::Pow: op = " ^ "; break;
    }
    return "(" + to_string(b->lhs) + op + to_string(b->rhs) + ")";
  }
  if (const auto *f = std::get_if<FunctionCall>(&e->node)) {
    std::string out = f->name + "(";
    for (std::size_t i = 0; i < f->args.size(); ++i) {
      if (i) out += ", ";
      out += to_string(f->args[i]);
    }
    out += ")";
    return out;
  }
  const auto &x = std::get<Equation>(e->node);
  return to_string(x.lhs) + " = " + to_string(x.rhs);
}

inline ExprPtr simplify(const ExprPtr &e);

inline ExprPtr simplify_binary(const Binary &b) {
  if (b.op == Binary::Op::Mul) {
    if (is_zero(b.lhs) || is_zero(b.rhs)) return num(0);
  }
  auto lhs = simplify(b.lhs);
  auto rhs = simplify(b.rhs);
  const auto *ln = std::get_if<Number>(&lhs->node);
  const auto *rn = std::get_if<Number>(&rhs->node);
  switch (b.op) {
  case Binary::Op::Add:
    if (is_zero(lhs)) return rhs;
    if (is_zero(rhs)) return lhs;
    if (ln && rn) return std::make_shared<Expr>(Number{add(ln->value, rn->value)});
    return add(lhs, rhs);
  case Binary::Op::Sub:
    if (is_zero(rhs)) return lhs;
    if (ln && rn) return std::make_shared<Expr>(Number{sub(ln->value, rn->value)});
    return sub(lhs, rhs);
  case Binary::Op::Mul:
    if (is_zero(lhs) || is_zero(rhs)) return num(0);
    if (is_one(lhs)) return rhs;
    if (is_one(rhs)) return lhs;
    if (ln && rn) return std::make_shared<Expr>(Number{mul(ln->value, rn->value)});
    return mul(lhs, rhs);
  case Binary::Op::Div:
    if (is_zero(lhs)) return num(0);
    if (is_one(rhs)) return lhs;
    if (ln && rn) {
      if (rn->value.num == 0) return div(lhs, rhs);
      return std::make_shared<Expr>(Number{divr(ln->value, rn->value)});
    }
    return div(lhs, rhs);
  case Binary::Op::Pow:
    if (is_zero(rhs)) return num(1);
    if (is_one(rhs)) return lhs;
    if (ln && rn && rn->value.den == 1 && rn->value.num >= 0) {
      Rational acc = make_rational(1);
      for (std::int64_t i = 0; i < rn->value.num; ++i) acc = mul(acc, ln->value);
      return std::make_shared<Expr>(Number{acc});
    }
    return pow(lhs, rhs);
  }
  return binary(b.op, lhs, rhs);
}

inline ExprPtr simplify(const ExprPtr &e) {
  if (std::holds_alternative<Number>(e->node) || std::holds_alternative<Symbol>(e->node)) return e;
  if (const auto *u = std::get_if<UnaryNeg>(&e->node)) {
    auto v = simplify(u->value);
    if (const auto *n = std::get_if<Number>(&v->node)) return std::make_shared<Expr>(Number{make_rational(-n->value.num, n->value.den)});
    if (const auto *uu = std::get_if<UnaryNeg>(&v->node)) return simplify(uu->value);
    return neg(v);
  }
  if (const auto *b = std::get_if<Binary>(&e->node)) return simplify_binary(*b);
  if (const auto *f = std::get_if<FunctionCall>(&e->node)) {
    std::vector<ExprPtr> args;
    args.reserve(f->args.size());
    for (const auto &a : f->args) args.push_back(simplify(a));
    return fn(f->name, std::move(args));
  }
  const auto &q = std::get<Equation>(e->node);
  return eq(simplify(q.lhs), simplify(q.rhs));
}

inline ExprPtr substitute(const ExprPtr &e, const std::string &name, const ExprPtr &value) {
  if (const auto *s = std::get_if<Symbol>(&e->node)) return s->name == name ? value : e;
  if (const auto *u = std::get_if<UnaryNeg>(&e->node)) return neg(substitute(u->value, name, value));
  if (const auto *b = std::get_if<Binary>(&e->node)) return binary(b->op, substitute(b->lhs, name, value), substitute(b->rhs, name, value));
  if (const auto *f = std::get_if<FunctionCall>(&e->node)) {
    std::vector<ExprPtr> args;
    for (const auto &a : f->args) args.push_back(substitute(a, name, value));
    return fn(f->name, std::move(args));
  }
  if (const auto *q = std::get_if<Equation>(&e->node)) return eq(substitute(q->lhs, name, value), substitute(q->rhs, name, value));
  return e;
}

using Env = std::unordered_map<std::string, double>;

enum class SimdMode { Off, AVX2, SSE4, NEON };

struct SimdConfig {
  SimdMode mode{SimdMode::Off};
  bool enabled{false};
  std::string detail{"off"};
};

inline SimdConfig &simd_config() {
  static SimdConfig cfg{};
  return cfg;
}

inline std::string simd_mode_name(SimdMode mode) {
  switch (mode) {
  case SimdMode::Off: return "off";
  case SimdMode::AVX2: return "AVX2";
  case SimdMode::SSE4: return "SSE4";
  case SimdMode::NEON: return "NEON";
  }
  return "off";
}

inline bool simd_runtime_supports_avx2() {
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
  __builtin_cpu_init();
  return __builtin_cpu_supports("avx2");
#else
  return false;
#endif
}

inline bool simd_runtime_supports_sse4() {
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
  __builtin_cpu_init();
  return __builtin_cpu_supports("sse4.1");
#else
  return false;
#endif
}

inline bool simd_runtime_supports_neon() {
#if defined(__aarch64__) || defined(__ARM_NEON) || defined(__ARM_NEON__)
  return true;
#else
  return false;
#endif
}

inline Result<std::string> enable_simd(const std::string &mode_text) {
  std::string text = mode_text;
  std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  auto &cfg = simd_config();
  if (text == "off") {
    cfg = SimdConfig{};
    return {true, "off", {}};
  }

#if !SYMSOLVE_HAS_SIMDETTE
  (void)cfg;
  return {false, {}, "Simdette headers are not available in this build"};
#else
  if (text == "avx2") {
#if SYMSOLVE_SIMDETTE_HAS_AVX2_BACKEND
    if (!simd_runtime_supports_avx2()) return {false, {}, "AVX2 requested but CPU/OS support is unavailable"};
    cfg.mode = SimdMode::AVX2;
    cfg.enabled = true;
    cfg.detail = "AVX2";
    return {true, "AVX2", {}};
#else
    return {false, {}, "AVX2 backend was not compiled into this build"};
#endif
  }
  if (text == "sse4" || text == "sse4.1" || text == "sse") {
#if SYMSOLVE_SIMDETTE_HAS_SSE_BACKEND
    if (!simd_runtime_supports_sse4()) return {false, {}, "SSE4 requested but CPU/OS support is unavailable"};
    cfg.mode = SimdMode::SSE4;
    cfg.enabled = true;
    cfg.detail = "SSE4";
    return {true, "SSE4", {}};
#else
    return {false, {}, "SSE backend was not compiled into this build"};
#endif
  }
  if (text == "neon") {
#if SYMSOLVE_SIMDETTE_HAS_NEON_BACKEND
    if (!simd_runtime_supports_neon()) return {false, {}, "NEON requested but CPU/OS support is unavailable"};
    cfg.mode = SimdMode::NEON;
    cfg.enabled = true;
    cfg.detail = "NEON";
    return {true, "NEON", {}};
#else
    return {false, {}, "NEON backend was not compiled into this build"};
#endif
  }
  return {false, {}, "unknown SIMD mode; use AVX2, SSE4, NEON, or off"};
#endif
}

inline void disable_simd() {
  simd_config() = SimdConfig{};
}

inline bool simd_enabled() {
  return simd_config().enabled;
}

inline std::string simd_status() {
  const auto &cfg = simd_config();
  if (!cfg.enabled) return "off";
  return cfg.detail;
}

inline std::vector<std::string> simd_compiled_modes() {
  std::vector<std::string> modes;
#if SYMSOLVE_SIMDETTE_HAS_AVX2_BACKEND
  modes.push_back("AVX2");
#endif
#if SYMSOLVE_SIMDETTE_HAS_SSE_BACKEND
  modes.push_back("SSE4");
#endif
#if SYMSOLVE_SIMDETTE_HAS_NEON_BACKEND
  modes.push_back("NEON");
#endif
  return modes;
}

#if SYMSOLVE_HAS_SIMDETTE
template <typename Arch>
inline double simd_eval_binary(const Binary::Op op, double l, double r) {
  using Batch = simdette::batch<float, Arch>;
  std::array<float, Batch::width> left{};
  std::array<float, Batch::width> right{};
  left.fill(static_cast<float>(l));
  right.fill(static_cast<float>(r));
  const auto lv = Batch::load_unaligned(left.data());
  const auto rv = Batch::load_unaligned(right.data());
  Batch out{};
  switch (op) {
  case Binary::Op::Add: out = lv + rv; break;
  case Binary::Op::Sub: out = lv - rv; break;
  case Binary::Op::Mul: out = lv * rv; break;
  case Binary::Op::Div:
    if (r == 0.0) throw std::runtime_error("division by zero");
    out = lv / rv;
    break;
  case Binary::Op::Pow: return std::pow(l, r);
  }
  std::array<float, Batch::width> lanes{};
  out.store_unaligned(lanes.data());
  return static_cast<double>(lanes[0]);
}
#endif

inline double evaluate(const ExprPtr &e, const Env &env) {
  if (const auto *n = std::get_if<Number>(&e->node)) return to_double(n->value);
  if (const auto *s = std::get_if<Symbol>(&e->node)) {
    auto it = env.find(s->name);
    if (it == env.end()) throw std::runtime_error("missing symbol: " + s->name);
    return it->second;
  }
  if (const auto *u = std::get_if<UnaryNeg>(&e->node)) return -evaluate(u->value, env);
  if (const auto *b = std::get_if<Binary>(&e->node)) {
    double l = evaluate(b->lhs, env);
    double r = evaluate(b->rhs, env);
#if SYMSOLVE_HAS_SIMDETTE
    const auto &cfg = simd_config();
    if (cfg.enabled) {
      double out = 0.0;
      switch (cfg.mode) {
#if SYMSOLVE_SIMDETTE_HAS_AVX2_BACKEND
      case SimdMode::AVX2: out = simd_eval_binary<simdette::avx2>(b->op, l, r); break;
#endif
#if SYMSOLVE_SIMDETTE_HAS_SSE_BACKEND
      case SimdMode::SSE4: out = simd_eval_binary<simdette::sse>(b->op, l, r); break;
#endif
#if SYMSOLVE_SIMDETTE_HAS_NEON_BACKEND
      case SimdMode::NEON: out = simd_eval_binary<simdette::neon>(b->op, l, r); break;
#endif
      case SimdMode::Off: break;
      }
      if (cfg.mode != SimdMode::Off) {
        if (!std::isfinite(out)) throw std::runtime_error("operation produced non-finite value");
        return out;
      }
    }
#endif
    switch (b->op) {
    case Binary::Op::Add: return l + r;
    case Binary::Op::Sub: return l - r;
    case Binary::Op::Mul: return l * r;
    case Binary::Op::Div:
      if (r == 0.0) throw std::runtime_error("division by zero");
      return l / r;
    case Binary::Op::Pow: {
      const double out = std::pow(l, r);
      if (!std::isfinite(out)) throw std::runtime_error("pow produced non-finite value");
      return out;
    }
    }
  }
  if (const auto *f = std::get_if<FunctionCall>(&e->node)) {
    if (f->args.size() != 1) throw std::runtime_error("only unary functions are supported");
    double v = evaluate(f->args[0], env);
    if (f->name == "sin") return std::sin(v);
    if (f->name == "cos") return std::cos(v);
    if (f->name == "tan") return std::tan(v);
    if (f->name == "exp") return std::exp(v);
    if (f->name == "log") {
      if (v <= 0.0) throw std::runtime_error("log domain error");
      return std::log(v);
    }
    if (f->name == "sqrt") {
      if (v < 0.0) throw std::runtime_error("sqrt domain error");
      return std::sqrt(v);
    }
    throw std::runtime_error("unsupported function: " + f->name);
  }
  throw std::runtime_error("cannot numerically evaluate equation");
}

inline ExprPtr differentiate(const ExprPtr &e, const std::string &with_respect_to) {
  if (std::holds_alternative<Number>(e->node)) return num(0);
  if (const auto *s = std::get_if<Symbol>(&e->node)) return num(s->name == with_respect_to ? 1 : 0);
  if (const auto *u = std::get_if<UnaryNeg>(&e->node)) return simplify(neg(differentiate(u->value, with_respect_to)));
  if (const auto *b = std::get_if<Binary>(&e->node)) {
    auto dl = differentiate(b->lhs, with_respect_to);
    auto dr = differentiate(b->rhs, with_respect_to);
    switch (b->op) {
    case Binary::Op::Add: return simplify(add(dl, dr));
    case Binary::Op::Sub: return simplify(sub(dl, dr));
    case Binary::Op::Mul: return simplify(add(mul(dl, b->rhs), mul(b->lhs, dr)));
    case Binary::Op::Div: return simplify(div(sub(mul(dl, b->rhs), mul(b->lhs, dr)), pow(b->rhs, num(2))));
    case Binary::Op::Pow: {
      if (const auto *n = std::get_if<Number>(&b->rhs->node)) {
        return simplify(mul(mul(std::make_shared<Expr>(Number{n->value}), pow(b->lhs, std::make_shared<Expr>(Number{sub(n->value, make_rational(1))}))), dl));
      }
      return num(0);
    }
    }
  }
  if (const auto *f = std::get_if<FunctionCall>(&e->node)) {
    if (f->args.size() != 1) return num(0);
    auto x = f->args[0];
    auto dx = differentiate(x, with_respect_to);
    if (f->name == "sin") return simplify(mul(fn("cos", {x}), dx));
    if (f->name == "cos") return simplify(mul(neg(fn("sin", {x})), dx));
    if (f->name == "tan") return simplify(mul(div(num(1), pow(fn("cos", {x}), num(2))), dx));
    if (f->name == "exp") return simplify(mul(fn("exp", {x}), dx));
    if (f->name == "log") return simplify(mul(div(num(1), x), dx));
    if (f->name == "sqrt") return simplify(mul(div(num(1), mul(num(2), fn("sqrt", {x}))), dx));
    return num(0);
  }
  return num(0);
}

struct SolveResult {
  bool ok{false};
  std::string message;
  ExprPtr solution;
  std::vector<ExprPtr> solutions;
};

inline SolveResult solve_linear(const ExprPtr &equation, const std::string &var) {
  if (!std::holds_alternative<Equation>(equation->node)) return {false, "expected equation", {}};
  auto q = std::get<Equation>(equation->node);
  auto expr = simplify(sub(q.lhs, q.rhs));
  auto a = simplify(differentiate(expr, var));
  auto b = simplify(substitute(expr, var, num(0)));
  if (!std::holds_alternative<Number>(a->node) || !std::holds_alternative<Number>(b->node)) {
    return {false, "only linear equations are supported", {}};
  }
  auto an = std::get<Number>(a->node).value;
  auto bn = std::get<Number>(b->node).value;
  if (an.num == 0) return {false, "coefficient is zero", {}};
  return {true, "ok", simplify(div(neg(std::make_shared<Expr>(Number{bn})), std::make_shared<Expr>(Number{an})))};
}

inline SolveResult solve_quadratic(const ExprPtr &equation, const std::string &var) {
  if (!std::holds_alternative<Equation>(equation->node)) return {false, "expected equation", {}};
  auto q = std::get<Equation>(equation->node);
  auto expr = simplify(sub(q.lhs, q.rhs));
  auto a = simplify(mul(rat(1, 2), substitute(differentiate(differentiate(expr, var), var), var, num(0))));
  auto b = simplify(substitute(differentiate(expr, var), var, num(0)));
  auto c = simplify(substitute(expr, var, num(0)));
  if (!std::holds_alternative<Number>(a->node) || !std::holds_alternative<Number>(b->node) || !std::holds_alternative<Number>(c->node)) {
    return {false, "quadratic coefficients are not constant", {}};
  }
  auto an = std::get<Number>(a->node).value;
  auto bn = std::get<Number>(b->node).value;
  auto cn = std::get<Number>(c->node).value;
  if (an.num == 0) return {false, "not quadratic (a == 0)", {}};
  auto disc = sub(mul(bn, bn), mul(make_rational(4), mul(an, cn)));
  if (disc.num < 0) return {false, "negative discriminant", {}};
  double disc_d = std::sqrt(to_double(disc));
  double a_d = to_double(an);
  double b_d = to_double(bn);
  double x1 = (-b_d + disc_d) / (2.0 * a_d);
  double x2 = (-b_d - disc_d) / (2.0 * a_d);
  SolveResult r{true, "ok", {}, {}};
  auto to_expr = [](double v) -> ExprPtr {
    const auto scaled = static_cast<std::int64_t>(std::llround(v * 1000000.0));
    return std::make_shared<Expr>(Number{make_rational(scaled, 1000000)});
  };
  r.solutions.push_back(to_expr(x1));
  r.solutions.push_back(to_expr(x2));
  if (!r.solutions.empty()) r.solution = r.solutions.front();
  return r;
}

inline SolveResult solve(const ExprPtr &equation, const std::string &var) {
  auto linear = solve_linear(equation, var);
  if (linear.ok) return linear;
  auto quad = solve_quadratic(equation, var);
  if (quad.ok) return quad;
  return {false, "unsupported equation class: " + linear.message + "; " + quad.message, {}};
}

class Parser {
public:
  explicit Parser(std::string input) : in_(std::move(input)) {}
  ExprPtr parse() {
    auto left = parse_expr();
    skip_ws();
    if (match('=')) {
      auto right = parse_expr();
      skip_ws();
      if (!eof()) error("unexpected trailing input");
      return eq(left, right);
    }
    skip_ws();
    if (!eof()) error("unexpected trailing input");
    return left;
  }

private:
  std::string in_;
  std::size_t pos_{0};

  bool eof() const { return pos_ >= in_.size(); }
  char peek() const { return eof() ? '\0' : in_[pos_]; }
  void skip_ws() { while (!eof() && std::isspace(static_cast<unsigned char>(in_[pos_]))) ++pos_; }
  bool match(char c) {
    skip_ws();
    if (!eof() && in_[pos_] == c) { ++pos_; return true; }
    return false;
  }
  [[noreturn]] void error(const std::string &msg) const {
    throw std::runtime_error(msg + " at column " + std::to_string(pos_ + 1));
  }
  ExprPtr parse_expr() {
    auto node = parse_term();
    while (true) {
      if (match('+')) node = add(node, parse_term());
      else if (match('-')) node = sub(node, parse_term());
      else break;
    }
    return node;
  }
  ExprPtr parse_term() {
    auto node = parse_unary();
    while (true) {
      if (match('*')) node = mul(node, parse_unary());
      else if (match('/')) node = div(node, parse_unary());
      else break;
    }
    return node;
  }
  ExprPtr parse_power() {
    auto node = parse_primary();
    if (match('^')) node = pow(node, parse_unary());
    return node;
  }
  ExprPtr parse_unary() {
    if (match('-')) return neg(parse_unary());
    return parse_power();
  }
  ExprPtr parse_primary() {
    skip_ws();
    if (match('(')) {
      auto x = parse_expr();
      if (!match(')')) error("expected ')'");
      return x;
    }
    if (std::isdigit(static_cast<unsigned char>(peek()))) return parse_number();
    if (std::isalpha(static_cast<unsigned char>(peek())) || peek() == '_') return parse_identifier_or_call();
    error("unexpected token");
  }
  ExprPtr parse_number() {
    skip_ws();
    std::size_t start = pos_;
    while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
    if (start == pos_) error("expected number");
    std::int64_t n = std::stoll(in_.substr(start, pos_ - start));
    if (match('.')) {
      std::size_t frac_start = pos_;
      while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
      if (frac_start == pos_) error("expected fractional digits");
      std::string frac = in_.substr(frac_start, pos_ - frac_start);
      std::int64_t den = 1;
      for (std::size_t i = 0; i < frac.size(); ++i) den *= 10;
      std::int64_t nume = n * den + std::stoll(frac);
      return rat(nume, den);
    }
    if (match('/')) {
      skip_ws();
      std::size_t d0 = pos_;
      while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
      if (d0 == pos_) error("expected denominator digits");
      std::int64_t d = std::stoll(in_.substr(d0, pos_ - d0));
      return rat(n, d);
    }
    return num(n);
  }
  ExprPtr parse_identifier_or_call() {
    skip_ws();
    std::size_t start = pos_;
    while (!eof() && (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')) ++pos_;
    std::string id = in_.substr(start, pos_ - start);
    if (id == "pi") return std::make_shared<Expr>(Number{make_rational(355, 113)});
    if (id == "e") return std::make_shared<Expr>(Number{make_rational(271828, 100000)});
    skip_ws();
    if (!match('(')) return sym(id);
    std::vector<ExprPtr> args;
    skip_ws();
    if (!match(')')) {
      while (true) {
        args.push_back(parse_expr());
        skip_ws();
        if (match(')')) break;
        if (!match(',')) error("expected ','");
      }
    }
    return fn(id, std::move(args));
  }
};

inline ExprPtr parse(const std::string &text) { return Parser(text).parse(); }

inline Result<ExprPtr> try_parse(const std::string &text) {
  try {
    return {true, parse(text), {}};
  } catch (const std::exception &e) {
    return {false, {}, e.what()};
  }
}

inline Result<double> try_evaluate(const ExprPtr &expr, const Env &env) {
  try {
    return {true, evaluate(expr, env), {}};
  } catch (const std::exception &e) {
    return {false, {}, e.what()};
  }
}

inline Result<ExprPtr> try_differentiate(const ExprPtr &expr, const std::string &var) {
  try {
    return {true, differentiate(expr, var), {}};
  } catch (const std::exception &e) {
    return {false, {}, e.what()};
  }
}

namespace dsl {
inline ExprPtr sym(const std::string &name) { return symsolve::sym(name); }
inline ExprPtr diff(const ExprPtr &e, const ExprPtr &x) {
  if (const auto *s = std::get_if<Symbol>(&x->node)) return symsolve::differentiate(e, s->name);
  throw std::runtime_error("diff expects symbol expression");
}
inline ExprPtr sin(const ExprPtr &x) { return fn("sin", {x}); }
inline ExprPtr cos(const ExprPtr &x) { return fn("cos", {x}); }
inline ExprPtr exp(const ExprPtr &x) { return fn("exp", {x}); }
inline ExprPtr log(const ExprPtr &x) { return fn("log", {x}); }
inline ExprPtr sqrt(const ExprPtr &x) { return fn("sqrt", {x}); }
} // namespace dsl

inline ExprPtr operator+(const ExprPtr &a, const ExprPtr &b) { return add(a, b); }
inline ExprPtr operator-(const ExprPtr &a, const ExprPtr &b) { return sub(a, b); }
inline ExprPtr operator*(const ExprPtr &a, const ExprPtr &b) { return mul(a, b); }
inline ExprPtr operator/(const ExprPtr &a, const ExprPtr &b) { return div(a, b); }

} // namespace symsolve
