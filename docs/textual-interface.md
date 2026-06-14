# Textual Interface

Input grammar is defined in `docs/SymSolve.ebnf`.

Precedence:
- exponentiation (`^`, right-associative);
- unary minus;
- multiplication/division;
- addition/subtraction;
- equation (`=`).

Unary-minus rule:
- `-x^2` parses as `-(x^2)`.

Safety:
- no assumption-sensitive rewrites;
- no aggressive log/sqrt identities;
- unsupported solve classes return explicit errors.

Numeric literals:
- integer (`42`);
- rational (`3/7`);
- fixed decimal (`12.34`) parsed into exact rational form.
