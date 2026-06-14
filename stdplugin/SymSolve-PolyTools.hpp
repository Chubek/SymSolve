#pragma once

#include "../SymSolve-Plugin.hpp"

#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace symsolve {

class PolyTools : public Plugin {
public:
  std::string id() const override { return "PolyTools"; }

  int degree(const ExprPtr &expr, const std::string &var) const { return degree_impl(simplify(expr), var); }

  std::map<int, Rational> coefficients(const ExprPtr &expr, const std::string &var) const {
    std::map<int, Rational> out;
    collect_coeffs(simplify(expr), var, out, make_rational(1), 0);
    return out;
  }

  std::vector<std::string> factor_hints(const ExprPtr &expr, const std::string &var) const {
    std::vector<std::string> hints;
    const auto coeffs = coefficients(expr, var);
    const auto it0 = coeffs.find(0);
    if (it0 != coeffs.end() && it0->second.num == 0) hints.push_back("has factor " + var);
    int deg = -1;
    for (const auto &it : coeffs) deg = std::max(deg, it.first);
    hints.push_back("degree=" + std::to_string(deg));
    return hints;
  }

private:
  static int degree_impl(const ExprPtr &expr, const std::string &var) {
    if (std::holds_alternative<Number>(expr->node)) return 0;
    if (const auto *s = std::get_if<Symbol>(&expr->node)) return s->name == var ? 1 : 0;
    if (const auto *u = std::get_if<UnaryNeg>(&expr->node)) return degree_impl(u->value, var);
    if (const auto *b = std::get_if<Binary>(&expr->node)) {
      int l = degree_impl(b->lhs, var);
      int r = degree_impl(b->rhs, var);
      switch (b->op) {
      case Binary::Op::Add:
      case Binary::Op::Sub: return std::max(l, r);
      case Binary::Op::Mul: return l + r;
      case Binary::Op::Div: return r == 0 ? l : -1;
      case Binary::Op::Pow:
        if (const auto *n = std::get_if<Number>(&b->rhs->node)) {
          if (n->value.den == 1 && n->value.num >= 0) return l * static_cast<int>(n->value.num);
        }
        return -1;
      }
    }
    return -1;
  }

  static void collect_coeffs(const ExprPtr &expr, const std::string &var, std::map<int, Rational> &out,
                             Rational scale, int shift_degree) {
    if (const auto *n = std::get_if<Number>(&expr->node)) {
      out[shift_degree] = add(out[shift_degree], mul(scale, n->value));
      return;
    }
    if (const auto *s = std::get_if<Symbol>(&expr->node)) {
      out[shift_degree + (s->name == var ? 1 : 0)] = add(out[shift_degree + (s->name == var ? 1 : 0)], scale);
      return;
    }
    if (const auto *u = std::get_if<UnaryNeg>(&expr->node)) {
      collect_coeffs(u->value, var, out, make_rational(-scale.num, scale.den), shift_degree);
      return;
    }
    if (const auto *b = std::get_if<Binary>(&expr->node)) {
      if (b->op == Binary::Op::Add) {
        collect_coeffs(b->lhs, var, out, scale, shift_degree);
        collect_coeffs(b->rhs, var, out, scale, shift_degree);
        return;
      }
      if (b->op == Binary::Op::Sub) {
        collect_coeffs(b->lhs, var, out, scale, shift_degree);
        collect_coeffs(b->rhs, var, out, make_rational(-scale.num, scale.den), shift_degree);
        return;
      }
      if (b->op == Binary::Op::Mul) {
        if (const auto *ln = std::get_if<Number>(&b->lhs->node)) {
          collect_coeffs(b->rhs, var, out, mul(scale, ln->value), shift_degree);
          return;
        }
        if (const auto *rn = std::get_if<Number>(&b->rhs->node)) {
          collect_coeffs(b->lhs, var, out, mul(scale, rn->value), shift_degree);
          return;
        }
      }
      if (b->op == Binary::Op::Pow) {
        if (const auto *base = std::get_if<Symbol>(&b->lhs->node)) {
          if (base->name == var) {
            if (const auto *pn = std::get_if<Number>(&b->rhs->node)) {
              if (pn->value.den == 1 && pn->value.num >= 0) {
                out[shift_degree + static_cast<int>(pn->value.num)] = add(out[shift_degree + static_cast<int>(pn->value.num)], scale);
                return;
              }
            }
          }
        }
      }
    }
    throw std::runtime_error("PolyTools coefficients unsupported for expression: " + to_string(expr));
  }
};

} // namespace symsolve

PluginName("PolyTools")
PluginSummary("Polynomial helpers: degree, coefficients, factor hints")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::PolyTools)
