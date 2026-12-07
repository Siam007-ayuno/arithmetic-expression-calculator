%{
#include <stdio.h>
#include <stdlib.h>
int yylex(void);
void yyerror(const char *s);
%}

%define api.value.type {double}
%token NUMBER PLUS MINUS STAR SLASH LPAREN RPAREN
%left PLUS MINUS
%left STAR SLASH
%precedence UMINUS

%%

input:
    /* empty */
  | input line
    ;

line:
    '\n'            { printf("Enter an arithmetic expression: ");
                      fflush(stdout); }
  | expr '\n'       { printf("Result: %g\n", $1);
                      printf("Enter an arithmetic expression: ");
                      fflush(stdout); }
    ;

expr:
    expr PLUS expr          { $$ = $1 + $3; }
  | expr MINUS expr         { $$ = $1 - $3; }
  | expr STAR expr          { $$ = $1 * $3; }
  | expr SLASH expr         {
                                if ($3 == 0) {
                                    fprintf(stderr, "Evaluation error: Division by zero.\n");
                                    exit(1);
                                }
                                $$ = $1 / $3;
                            }
  | MINUS expr %prec UMINUS { $$ = -$2; }
  | LPAREN expr RPAREN      { $$ = $2; }
  | NUMBER                  { $$ = $1; }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax error: %s\n", s);
}

int main(void) {
    printf("Enter an arithmetic expression: ");
    fflush(stdout);
    return yyparse();
}
