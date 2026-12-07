#!/bin/bash
# One-command build + run for Linux lab / MSYS2 / WSL
set -e
if ! command -v flex >/dev/null || ! command -v bison >/dev/null; then
  echo "Flex/Bison nai. Install koro:"
  echo "  Linux lab:  sudo apt install flex bison gcc"
  echo "  MSYS2:      pacman -S flex bison gcc"
  exit 1
fi
bison -d calculator.y
flex calculator.l
gcc calculator.tab.c lex.yy.c -o calculator_fb
echo "Build done. Example test:"
echo "2+3*4" | ./calculator_fb
echo "(2+3)*4" | ./calculator_fb
echo "10/4" | ./calculator_fb
echo ""
echo "Ekhon nije expression likho (Ctrl+C diye ber hou):"
./calculator_fb
