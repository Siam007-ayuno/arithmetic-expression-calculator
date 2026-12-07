# Flex + Bison version

- `calculator.l` — Flex lexer: turns characters into tokens (NUMBER, PLUS, MINUS, STAR, SLASH, LPAREN, RPAREN)
- `calculator.y` — Bison parser: grammar with precedence (+ - lower, * / higher, unary minus highest), evaluates while parsing

## Build and run (Linux / WSL / Git Bash with flex+bison installed)

```bash
bison -d calculator.y        # creates calculator.tab.c and calculator.tab.h
flex calculator.l            # creates lex.yy.c
gcc calculator.tab.c lex.yy.c -o calculator_fb
./calculator_fb
# Enter an arithmetic expression: 2+3*4
# Result: 14
```

Windows: install flex/bison via MSYS2 (`pacman -S flex bison gcc`) or use WSL, then the same commands.

Test: `2+3*4` -> 14, `(2+3)*4` -> 20, `10/4` -> 2.5, `-5+3` -> -2, `10/0` -> Division by zero error.
