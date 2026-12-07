# Arithmetic Expression Calculator

**Course:** CSE 324 Compiler Design (Section 6), BUBT
**Team:** TEAM interpreter — SAIF SIAM (20244103238), TAMIM MIA (20244103209), Farzana Shanjida Shinzu (20244103115)

A small interpreter that reads an arithmetic expression, turns it into tokens,
builds a parse tree, and evaluates it — the three classic phases of a compiler
front end, plus a Flask web interface for the demo.

## Features

- Operators: `+` `-` `*` `/` `( )`, unary minus, decimal numbers, spaces ignored
- Correct precedence: brackets first, then `*` `/`, then `+` `-`
- Clear errors: division by zero, missing bracket, invalid character, empty input
- Three output modes: result, tokens (`--tokens`), parse tree (`--tree`), JSON (`--json`)
- Interactive mode (REPL) and a Flask web UI showing result + tokens + tree

## Files

| File | What it is |
|---|---|
| `calculator.c` | The interpreter in C: lexer, recursive-descent parser, AST, evaluator |
| `calculator` | Compiled binary (build it with gcc, see below) |
| `app.py` | Flask web app — sends expressions to the C binary, shows results |
| `templates/index.html` | The web page (Jinja template) |
| `venv/` | Python virtual environment with Flask installed |
| `README.md` | This file |

## How the compiler works

```
"2+3*4"  --lexer-->  NUMBER(2) PLUS(+) NUMBER(3) STAR(*) NUMBER(4)
         --parser-->        MUL(*)
                           /      \
                       ADD(+)    NUM(4)
                      /     \
                  NUM(2)  NUM(3)
         --evaluator-->  2 + (3*4) = 14
```

Grammar (recursive descent):

```
expr   -> term (('+' | '-') term)*
term   -> factor (('*' | '/') factor)*
factor -> '-' factor | primary
primary-> NUMBER | '(' expr ')'
```

## Build and run

### 1. The C program only

```bash
gcc -Wall -Wextra -O2 -o calculator calculator.c

./calculator "2+3*4"            # -> 14
./calculator --tokens "2+3*4"   # show the token list
./calculator --tree "(2+3)*4"   # show the parse tree
./calculator --json "2+3*4"     # result + tokens + tree as JSON
./calculator                    # interactive mode (type expressions, Ctrl+D to quit)
```

### 2. The Flask web interface

```bash
./venv/bin/python app.py
# open http://127.0.0.1:5000 in a browser
```

## Test cases (all verified)

| Expression | Expected | Got | Notes |
|---|---|---|---|
| `2+3*4` | 14 | 14 | `*` before `+` |
| `(2+3)*4` | 20 | 20 | brackets first |
| `10/4` | 2.5 | 2.5 | decimal result |
| `2.5*4` | 10 | 10 | decimal input |
| `-5+3` | -2 | -2 | unary minus |
| `-(2+3)` | -5 | -5 | unary minus on brackets |
| `3*-2` | -6 | -6 | minus after `*` |
| `((1+2)*(3+4))/2` | 10.5 | 10.5 | nested brackets |
| `100-25*3` | 25 | 25 | precedence |
| `10/(2+3)` | 2 | 2 | division with brackets |
| `0.1+0.2` | 0.3 | 0.3 | float input |
| `  2  +  3  ` | 5 | 5 | spaces ignored |
| `5` | 5 | 5 | single number |
| `2*(3+(4*5))` | 46 | 46 | deep nesting |

### Error cases (all handled with a clear message, exit code 1)

| Expression | Error shown |
|---|---|
| `10/0` | Evaluation error: Division by zero. |
| `2+` | Syntax error: Unexpected token 'END' — expected a number or '('. |
| `(2+3` | Syntax error: Expected ')' but found 'END'. |
| `2+3abc` | Lexical error: Invalid character 'a' at position 4. |
| `7%3` | Lexical error: Invalid character '%' at position 2. (`%` is not supported) |
| *(empty)* | Syntax error: Empty expression. |

## Team contributions

- **SAIF SIAM** — project design, parser & evaluator (C), report
- **TAMIM MIA** — lexer (C), testing
- **Farzana Shanjida Shinzu (20244103115)** — Flask web interface, documentation

## Flex + Bison version

As required by the course teacher, the `flex-bison/` folder contains the same
calculator built with Flex (lexer, `calculator.l`) and Bison (parser, `calculator.y`).

Run it with one command (Linux lab or MSYS2 on Windows):

```bash
cd flex-bison
bash run.sh
```

Or manually: `bison -d calculator.y && flex calculator.l && gcc calculator.tab.c lex.yy.c -o calculator_fb && ./calculator_fb`

Proposal and viva sheet are in `docs/`.
