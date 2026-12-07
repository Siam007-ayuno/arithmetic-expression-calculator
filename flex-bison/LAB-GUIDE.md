# Lab Guide — Flex + Bison Calculator (step by step)

Flex and Bison are already installed in the lab. Follow these steps in order.

## Step 1 — Open the terminal
Press `Ctrl + Alt + T`.

## Step 2 — Download the project
```bash
git clone https://github.com/Siam007-ayuno/arithmetic-expression-calculator.git
cd arithmetic-expression-calculator/flex-bison
```
No git? Copy the zip from a pendrive, extract it, and open a terminal inside the `flex-bison` folder.

## Step 3 — Run (one command)
```bash
bash run.sh
```
It builds the program and runs 3 example tests by itself:
`2+3*4 = 14`, `(2+3)*4 = 20`, `10/4 = 2.5`.
Then a prompt appears — type your own expression and press Enter.

## Step 4 — Demo for the teacher (type each, press Enter)
1. `2+3*4`   -> Result: 14   (precedence: * before +)
2. `(2+3)*4` -> Result: 20   (brackets first)
3. `-5+3`    -> Result: -2   (unary minus)
4. `10/0`    -> Division by zero error (no crash)

Stop the program with `Ctrl + C`.

## If run.sh does not work — manual build
```bash
bison -d calculator.y
flex calculator.l
gcc calculator.tab.c lex.yy.c -o calculator_fb
./calculator_fb
```

## What to say in the viva (3 lines)
- Flex (`calculator.l`) reads characters and makes tokens: NUMBER, PLUS, MINUS, STAR, SLASH, brackets.
- Bison (`calculator.y`) matches the grammar and calculates; `*` and `/` have higher precedence than `+` and `-`, so multiplication happens first.
- Division by zero is checked, so the program shows an error instead of crashing.

## Files
- `calculator.l` — Flex lexer (token rules)
- `calculator.y` — Bison parser (grammar + evaluation)
- `run.sh` — one-command build + test + run
- `Makefile` — `make` also builds it
