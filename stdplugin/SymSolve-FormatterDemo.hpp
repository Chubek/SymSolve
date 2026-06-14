#pragma once

#include "../SymSolve-Plugin.hpp"

#include <string>

namespace symsolve {

class FormatterDemo : public IOPlugin {
public:
  std::string id() const override { return "FormatterDemo"; }

  std::string format_infix(const ExprPtr &expr) const { return to_string(simplify(expr)); }

  std::string format_tree(const ExprPtr &expr) const { return render_tree(simplify(expr), 0); }

private:
  static std::string indent(int level) { return std::string(static_cast<std::size_t>(level) * 2U, ' '); }

  static std::string render_tree(const ExprPtr &expr, int level) {
    if (const auto *n = std::get_if<Number>(&expr->node)) return indent(level) + "Number(" + rational_string(n->value) + ")";
    if (const auto *s = std::get_if<Symbol>(&expr->node)) return indent(level) + "Symbol(" + s->name + ")";
    if (const auto *u = std::get_if<UnaryNeg>(&expr->node)) return indent(level) + "UnaryNeg\n" + render_tree(u->value, level + 1);
    if (const auto *b = std::get_if<Binary>(&expr->node)) {
      std::string op = "Add";
      if (b->op == Binary::Op::Sub) op = "Sub";
      if (b->op == Binary::Op::Mul) op = "Mul";
      if (b->op == Binary::Op::Div) op = "Div";
      if (b->op == Binary::Op::Pow) op = "Pow";
      return indent(level) + "Binary(" + op + ")\n" + render_tree(b->lhs, level + 1) + "\n" + render_tree(b->rhs, level + 1);
    }
    if (const auto *f = std::get_if<FunctionCall>(&expr->node)) {
      std::string out = indent(level) + "Function(" + f->name + ")";
      for (const auto &arg : f->args) out += "\n" + render_tree(arg, level + 1);
      return out;
    }
    const auto &q = std::get<Equation>(expr->node);
    return indent(level) + "Equation\n" + render_tree(q.lhs, level + 1) + "\n" + render_tree(q.rhs, level + 1);
  }
};

} // namespace symsolve

PluginName("FormatterDemo")
PluginSummary("Expression formatter plugin")
PluginDocumentationFile("docs/plugins.md")
PluginAuthor("SymSolve")
PluginLicenseName("MIT")
PluginMainClass(symsolve::FormatterDemo)
