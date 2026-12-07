%{
#include "calculator.tab.h"
#include <stdio.h>
#include <stdlib.h>
%}

%option noyywrap

%%

[0-9]+(\.[0-9]+)?   { yylval = atof(yytext); return NUMBER; }
"+"                 { return PLUS; }
"-"                 { return MINUS; }
"*"                 { return STAR; }
"/"                 { return SLASH; }
"("                 { return LPAREN; }
")"                 { return RPAREN; }
[ \t]               { /* ignore spaces */ }
\n                  { return '\n'; }
.                   { fprintf(stderr, "Lexical error: Invalid character '%s'\n", yytext); exit(1); }

%%
