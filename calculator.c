/*
 * Arithmetic Expression Calculator — TEAM interpreter
 * Course : CSE 324 Compiler Design (Section 6), BUBT
 * Team   : SAIF SIAM (20244103238), TAMIM MIA (20244103209), Farzana Shanjida Shinzu (20244103115)
 *
 * A small interpreter written in C with the three classic phases
 * of a compiler front end:
 *   1. Lexical analysis  (lexer)   — text  -> tokens
 *   2. Syntax analysis   (parser)  — tokens -> abstract syntax tree (AST)
 *   3. Evaluation        (walker)  — AST   -> numeric result
 *
 * Supported: +  -  *  /  ( )  decimal numbers, unary minus.
 * Operator precedence: ( ) highest, then * /, then + -.
 *
 * Usage:
 *   ./calculator "2+3*4"            evaluate one expression
 *   ./calculator --tokens "2+3*4"   show the token list
 *   ./calculator --tree   "2+3*4"   show the AST
 *   ./calculator --json   "2+3*4"   result + tokens + tree as JSON
 *   ./calculator                    interactive mode (REPL)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ------------------------------------------------------------------ */
/* 1. LEXER — turns the input text into tokens                        */
/* ------------------------------------------------------------------ */

typedef enum {
    TOK_NUM,     /* a number, e.g. 12 or 3.5 */
    TOK_PLUS,    /* + */
    TOK_MINUS,   /* - */
    TOK_STAR,    /* * */
    TOK_SLASH,   /* / */
    TOK_LPAREN,  /* ( */
    TOK_RPAREN,  /* ) */
    TOK_END,     /* end of input */
    TOK_INVALID  /* anything else */
} TokenType;

typedef struct {
    TokenType type;
    double    value;   /* only used when type == TOK_NUM */
    char      text[32];/* the exact characters of the token */
} Token;

#define MAX_TOKENS 512

static Token tokens[MAX_TOKENS];
static int   token_count = 0;
static char  lex_error[128] = "";

/* Read one number (digits with an optional single decimal point). */
static int lex_number(const char *input, int *pos, Token *tok) {
    int start = *pos, len = 0, dots = 0;
    while (isdigit((unsigned char)input[*pos]) || input[*pos] == '.') {
        if (input[*pos] == '.') {
            if (++dots > 1) break;   /* second dot ends the number */
        }
        (*pos)++;
    }
    len = *pos - start;
    if (len == 0 || (len == 1 && input[start] == '.')) return 0;
    if (len >= 31) len = 31;
    memcpy(tok->text, input + start, len);
    tok->text[len] = '\0';
    tok->type = TOK_NUM;
    tok->value = strtod(tok->text, NULL);
    return 1;
}

/* Tokenize the whole input string. Returns 1 on success, 0 on error. */
static int tokenize(const char *input) {
    int pos = 0;
    token_count = 0;
    lex_error[0] = '\0';

    while (input[pos] != '\0') {
        char c = input[pos];
        if (isspace((unsigned char)c)) { pos++; continue; }  /* skip spaces */

        if (token_count >= MAX_TOKENS - 1) {
            snprintf(lex_error, sizeof lex_error,
                     "Expression too long (max %d tokens).", MAX_TOKENS - 1);
            return 0;
        }
        Token *tok = &tokens[token_count];
        tok->value = 0;
        tok->text[0] = '\0';

        if (isdigit((unsigned char)c) || c == '.') {
            if (!lex_number(input, &pos, tok)) {
                snprintf(lex_error, sizeof lex_error,
                         "Invalid number near position %d.", pos + 1);
                return 0;
            }
        } else if (c == '+') { tok->type = TOK_PLUS;   strcpy(tok->text, "+"); pos++; }
        else if (c == '-') { tok->type = TOK_MINUS;  strcpy(tok->text, "-"); pos++; }
        else if (c == '*') { tok->type = TOK_STAR;   strcpy(tok->text, "*"); pos++; }
        else if (c == '/') { tok->type = TOK_SLASH;  strcpy(tok->text, "/"); pos++; }
        else if (c == '(') { tok->type = TOK_LPAREN; strcpy(tok->text, "("); pos++; }
        else if (c == ')') { tok->type = TOK_RPAREN; strcpy(tok->text, ")"); pos++; }
        else {
            snprintf(lex_error, sizeof lex_error,
                     "Invalid character '%c' at position %d.", c, pos + 1);
            return 0;
        }
        token_count++;
    }
    tokens[token_count].type = TOK_END;
    strcpy(tokens[token_count].text, "END");
    return 1;
}

static const char *token_name(TokenType t) {
    switch (t) {
        case TOK_NUM:    return "NUMBER";
        case TOK_PLUS:   return "PLUS";
        case TOK_MINUS:  return "MINUS";
        case TOK_STAR:   return "STAR";
        case TOK_SLASH:  return "SLASH";
        case TOK_LPAREN: return "LPAREN";
        case TOK_RPAREN: return "RPAREN";
        case TOK_END:    return "END";
        default:         return "INVALID";
    }
}

/* ------------------------------------------------------------------ */
/* 2. PARSER — recursive descent, builds an AST                        */
/*    Grammar:                                                         */
/*      expr   -> term (('+' | '-') term)*                             */
/*      term   -> factor (('*' | '/') factor)*                         */
/*      factor -> '-' factor | primary                                 */
/*      primary-> NUMBER | '(' expr ')'                                */
/* ------------------------------------------------------------------ */

typedef enum { NODE_NUM, NODE_ADD, NODE_SUB, NODE_MUL, NODE_DIV, NODE_NEG } NodeType;

typedef struct Node {
    NodeType      type;
    double        value;   /* only used when type == NODE_NUM */
    struct Node  *left;
    struct Node  *right;   /* unused for NODE_NUM and NODE_NEG */
} Node;

static int  cur = 0;                 /* index of current token */
static char parse_error[128] = "";

static Node *new_node(NodeType type, Node *left, Node *right) {
    Node *n = malloc(sizeof(Node));
    if (!n) { fprintf(stderr, "Out of memory.\n"); exit(1); }
    n->type = type; n->value = 0; n->left = left; n->right = right;
    return n;
}

static void free_tree(Node *n) {
    if (!n) return;
    free_tree(n->left);
    free_tree(n->right);
    free(n);
}

static Token *peek(void) { return &tokens[cur]; }

static Node *parse_expr(void);   /* forward declaration */

static Node *parse_primary(void) {
    Token *tok = peek();
    if (tok->type == TOK_NUM) {
        Node *n = new_node(NODE_NUM, NULL, NULL);
        n->value = tok->value;
        cur++;
        return n;
    }
    if (tok->type == TOK_LPAREN) {
        cur++;                       /* eat '(' */
        Node *n = parse_expr();
        if (!n) return NULL;
        if (peek()->type != TOK_RPAREN) {
            snprintf(parse_error, sizeof parse_error,
                     "Expected ')' but found '%s'.", peek()->text);
            free_tree(n);
            return NULL;
        }
        cur++;                       /* eat ')' */
        return n;
    }
    snprintf(parse_error, sizeof parse_error,
             "Unexpected token '%s' — expected a number or '('.", tok->text);
    return NULL;
}

static Node *parse_factor(void) {
    if (peek()->type == TOK_MINUS) { /* unary minus: -x */
        cur++;
        Node *operand = parse_factor();
        if (!operand) return NULL;
        return new_node(NODE_NEG, operand, NULL);
    }
    return parse_primary();
}

static Node *parse_term(void) {
    Node *left = parse_factor();
    if (!left) return NULL;
    while (peek()->type == TOK_STAR || peek()->type == TOK_SLASH) {
        TokenType op = peek()->type;
        cur++;
        Node *right = parse_factor();
        if (!right) { free_tree(left); return NULL; }
        left = new_node(op == TOK_STAR ? NODE_MUL : NODE_DIV, left, right);
    }
    return left;
}

static Node *parse_expr(void) {
    Node *left = parse_term();
    if (!left) return NULL;
    while (peek()->type == TOK_PLUS || peek()->type == TOK_MINUS) {
        TokenType op = peek()->type;
        cur++;
        Node *right = parse_term();
        if (!right) { free_tree(left); return NULL; }
        left = new_node(op == TOK_PLUS ? NODE_ADD : NODE_SUB, left, right);
    }
    return left;
}

/* Parse the full token list. Returns the AST root, or NULL on error. */
static Node *parse(void) {
    cur = 0;
    parse_error[0] = '\0';
    if (peek()->type == TOK_END) {
        snprintf(parse_error, sizeof parse_error, "Empty expression.");
        return NULL;
    }
    Node *root = parse_expr();
    if (!root) return NULL;
    if (peek()->type != TOK_END) {
        snprintf(parse_error, sizeof parse_error,
                 "Unexpected token '%s' after the expression.", peek()->text);
        free_tree(root);
        return NULL;
    }
    return root;
}

/* ------------------------------------------------------------------ */
/* 3. EVALUATOR — walks the AST and computes the result                */
/* ------------------------------------------------------------------ */

static int eval_error = 0;
static char eval_error_msg[128] = "";

static double evaluate(Node *n) {
    if (!n || eval_error) return 0;
    switch (n->type) {
        case NODE_NUM: return n->value;
        case NODE_NEG: return -evaluate(n->left);
        case NODE_ADD: return evaluate(n->left) + evaluate(n->right);
        case NODE_SUB: return evaluate(n->left) - evaluate(n->right);
        case NODE_MUL: return evaluate(n->left) * evaluate(n->right);
        case NODE_DIV: {
            double rhs = evaluate(n->right);
            if (rhs == 0) {
                eval_error = 1;
                snprintf(eval_error_msg, sizeof eval_error_msg,
                         "Division by zero.");
                return 0;
            }
            return evaluate(n->left) / rhs;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Output helpers: tokens, AST, JSON                                   */
/* ------------------------------------------------------------------ */

static const char *node_label(NodeType t) {
    switch (t) {
        case NODE_NUM: return "NUM";
        case NODE_ADD: return "ADD (+)";
        case NODE_SUB: return "SUB (-)";
        case NODE_MUL: return "MUL (*)";
        case NODE_DIV: return "DIV (/)";
        case NODE_NEG: return "NEG (unary -)";
    }
    return "?";
}

static void print_tokens(void) {
    printf("Tokens:\n");
    for (int i = 0; i < token_count; i++) {
        if (tokens[i].type == TOK_NUM)
            printf("  %-7s %s\n", token_name(tokens[i].type), tokens[i].text);
        else
            printf("  %-7s %s\n", token_name(tokens[i].type), tokens[i].text);
    }
}

static void print_tree(Node *n, int depth) {
    if (!n) return;
    for (int i = 0; i < depth; i++) printf("    ");
    if (n->type == NODE_NUM) printf("%s %g\n", node_label(n->type), n->value);
    else                      printf("%s\n", node_label(n->type));
    print_tree(n->left, depth + 1);
    print_tree(n->right, depth + 1);
}

static void print_tree_json(Node *n, int depth) {
    if (!n) { printf("null"); return; }
    printf("{\"type\": \"%s\"", node_label(n->type));
    if (n->type == NODE_NUM) printf(", \"value\": %g", n->value);
    if (n->left)  { printf(", \"left\": ");  print_tree_json(n->left, depth + 1); }
    if (n->right) { printf(", \"right\": "); print_tree_json(n->right, depth + 1); }
    printf("}");
}

static void print_json(const char *expr, Node *root, double result) {
    printf("{\"expression\": \"");
    for (const char *p = expr; *p; p++) {
        if (*p == '"' || *p == '\\') putchar('\\');
        putchar(*p);
    }
    printf("\", \"tokens\": [");
    for (int i = 0; i < token_count; i++) {
        printf("%s{\"type\": \"%s\", \"text\": \"%s\"}",
               i ? ", " : "", token_name(tokens[i].type), tokens[i].text);
    }
    printf("], \"tree\": ");
    print_tree_json(root, 0);
    printf(", \"result\": %g}", result);
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s [--tokens|--tree|--json] \"expression\"\n"
        "       %s                (interactive mode)\n", prog, prog);
}

static int run_one(const char *expr, int mode) {
    /* mode: 0 = result only, 1 = tokens, 2 = tree, 3 = json */
    if (!tokenize(expr)) {
        fprintf(stderr, "Lexical error: %s\n", lex_error);
        return 1;
    }
    Node *root = parse();
    if (!root) {
        fprintf(stderr, "Syntax error: %s\n", parse_error);
        return 1;
    }
    eval_error = 0;
    double result = evaluate(root);
    if (eval_error) {
        fprintf(stderr, "Evaluation error: %s\n", eval_error_msg);
        free_tree(root);
        return 1;
    }

    if (mode == 1) {
        print_tokens();
    } else if (mode == 2) {
        printf("Parse tree:\n");
        print_tree(root, 0);
        printf("Result: %g\n", result);
    } else if (mode == 3) {
        print_json(expr, root, result);
        printf("\n");
    } else {
        printf("%g\n", result);
    }
    free_tree(root);
    return 0;
}

int main(int argc, char *argv[]) {
    int mode = 0;
    const char *expr = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0) mode = 1;
        else if (strcmp(argv[i], "--tree") == 0) mode = 2;
        else if (strcmp(argv[i], "--json") == 0) mode = 3;
        else if (strcmp(argv[i], "--help") == 0) { usage(argv[0]); return 0; }
        else if (strncmp(argv[i], "--", 2) == 0) {
            /* A double-dash word that is not a known flag is an error.
               A single dash followed by a digit/dot/'(' is an expression
               starting with unary minus, e.g. "-5+3" — not an option. */
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            usage(argv[0]);
            return 1;
        } else if (!expr) expr = argv[i];
        else {
            fprintf(stderr, "Too many expressions — give one, in quotes.\n");
            usage(argv[0]);
            return 1;
        }
    }

    if (expr) return run_one(expr, mode);

    /* Interactive mode: read one expression per line until EOF. */
    printf("Arithmetic Expression Calculator (type an expression, Ctrl+D to quit)\n");
    char line[1024];
    while (printf("> "), fflush(stdout), fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0') continue;
        run_one(line, 0);
    }
    printf("\nBye!\n");
    return 0;
}
