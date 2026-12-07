%{
#include "calculator.tab.h"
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
[ \t\n]             { /* ignore spaces */ }
.                   { fprintf(stderr, "Lexical error: Invalid character '%s'\n", yytext); exit(1); }

%%
