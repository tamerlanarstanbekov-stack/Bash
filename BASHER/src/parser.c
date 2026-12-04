#include "parser.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    Token *tokens;
    int count;
    int pos;
} Parser;

static AstNode *parse_list(Parser *p);

static void parser_init(Parser *p, Token *tokens, int count) {
    p->tokens = tokens;
    p->count = count;
    p->pos = 0;
}

static Token *peek(Parser *p) {
    if (p->pos >= p->count) {
        return NULL;
    }
    return &p->tokens[p->pos];
}

static Token *advance(Parser *p) {
    if (p->pos >= p->count) {
        return NULL;
    }
    return &p->tokens[p->pos++];
}

static bool match_operator(Parser *p, const char *value) {
    Token *tok = peek(p);
    if (!tok || tok->type != TOK_OPERATOR || strcmp(tok->value, value) != 0) {
        return false;
    }
    advance(p);
    return true;
}

static bool is_word(Token *tok) {
    return tok && tok->type == TOK_WORD;
}

static Redirection parse_redirection(Parser *p) {
    Redirection redir = {0};
    Token *op = advance(p);
    if (!op || op->type != TOK_OPERATOR) {
        return redir;
    }
    if (strcmp(op->value, "<") == 0) {
        redir.op = 1;
    } else if (strcmp(op->value, ">") == 0) {
        redir.op = 2;
    } else if (strcmp(op->value, ">>") == 0) {
        redir.op = 3;
    } else {
        return redir;
    }
    Token *target = advance(p);
    if (!target || target->type != TOK_WORD) {
        fprintf(stderr, "%s: syntax error: missing redirection target\n", SHELL_NAME);
        return redir;
    }
    redir.file = strdup(target->value);
    return redir;
}

static AstNode *parse_simple(Parser *p) {
    Redirection redirs[MAX_REDIRS] = {0};
    int redir_count = 0;
    char **argv = NULL;
    int argc = 0;
    int cap = 0;

    while (peek(p) && peek(p)->type == TOK_OPERATOR &&
           (strcmp(peek(p)->value, "<") == 0 || strcmp(peek(p)->value, ">") == 0 || strcmp(peek(p)->value, ">>") == 0)) {
        if (redir_count >= MAX_REDIRS) {
            fprintf(stderr, "%s: too many redirections\n", SHELL_NAME);
            return NULL;
        }
        redirs[redir_count++] = parse_redirection(p);
    }

    while (peek(p) && is_word(peek(p))) {
        if (argc + 1 >= cap) {
            cap = cap == 0 ? 8 : cap * 2;
            char **new_argv = realloc(argv, cap * sizeof(*new_argv));
            if (!new_argv) {
                free(argv);
                return NULL;
            }
            argv = new_argv;
        }
        argv[argc++] = strdup(advance(p)->value);
    }

    while (peek(p) && peek(p)->type == TOK_OPERATOR &&
           (strcmp(peek(p)->value, "<") == 0 || strcmp(peek(p)->value, ">") == 0 || strcmp(peek(p)->value, ">>") == 0)) {
        if (redir_count >= MAX_REDIRS) {
            fprintf(stderr, "%s: too many redirections\n", SHELL_NAME);
            for (int i = 0; i < argc; i++) {
                free(argv[i]);
            }
            free(argv);
            return NULL;
        }
        redirs[redir_count++] = parse_redirection(p);
    }

    if (argc == 0) {
        for (int i = 0; i < redir_count; i++) {
            free(redirs[i].file);
        }
        fprintf(stderr, "%s: syntax error: missing command name\n", SHELL_NAME);
        return NULL;
    }

    argv[argc] = NULL;
    return ast_new_command(argv, argc, redirs, redir_count, false);
}

static AstNode *parse_subshell(Parser *p) {
    if (!match_operator(p, "(")) {
        fprintf(stderr, "%s: syntax error: expected '('\n", SHELL_NAME);
        return NULL;
    }

    AstNode *body = parse_list(p);
    if (!body) {
        fprintf(stderr, "%s: syntax error in subshell\n", SHELL_NAME);
        return NULL;
    }
    if (!match_operator(p, ")")) {
        fprintf(stderr, "%s: syntax error: missing ')'\n", SHELL_NAME);
        ast_free(body);
        return NULL;
    }

    Redirection redirs[MAX_REDIRS] = {0};
    int redir_count = 0;
    while (peek(p) && peek(p)->type == TOK_OPERATOR &&
           (strcmp(peek(p)->value, "<") == 0 || strcmp(peek(p)->value, ">") == 0 || strcmp(peek(p)->value, ">>") == 0)) {
        if (redir_count >= MAX_REDIRS) {
            fprintf(stderr, "%s: too many redirections\n", SHELL_NAME);
            ast_free(body);
            return NULL;
        }
        redirs[redir_count++] = parse_redirection(p);
    }
    return ast_new_subshell(body, redirs, redir_count);
}

static AstNode *parse_command(Parser *p) {
    if (!peek(p)) {
        return NULL;
    }
    if (peek(p)->type == TOK_OPERATOR && strcmp(peek(p)->value, "(") == 0) {
        return parse_subshell(p);
    }
    if (peek(p)->type == TOK_WORD) {
        return parse_simple(p);
    }
    return NULL;
}

static AstNode *parse_pipeline(Parser *p) {
    AstNode **items = NULL;
    int count = 0;
    int cap = 0;

    while (peek(p) && !(peek(p)->type == TOK_OPERATOR && (strcmp(peek(p)->value, ";") == 0 || strcmp(peek(p)->value, "&") == 0 || strcmp(peek(p)->value, "&&") == 0 || strcmp(peek(p)->value, "||") == 0 || strcmp(peek(p)->value, ")") == 0 || strcmp(peek(p)->value, "|") == 0 || strcmp(peek(p)->value, "EOF") == 0))) {
        AstNode *node = parse_command(p);
        if (!node) {
            for (int i = 0; i < count; i++) {
                ast_free(items[i]);
            }
            free(items);
            return NULL;
        }
        if (count + 1 >= cap) {
            cap = cap == 0 ? 8 : cap * 2;
            AstNode **new_items = realloc(items, cap * sizeof(*new_items));
            if (!new_items) {
                free(items);
                ast_free(node);
                return NULL;
            }
            items = new_items;
        }
        items[count++] = node;
        if (!peek(p) || !(peek(p)->type == TOK_OPERATOR && strcmp(peek(p)->value, "|") == 0)) {
            break;
        }
        advance(p);
    }

    if (count == 0) {
        free(items);
        return NULL;
    }

    return ast_new_pipeline(items, count);
}

static AstNode *parse_and_or(Parser *p) {
    AstNode *left = parse_pipeline(p);
    if (!left) {
        return NULL;
    }
    while (peek(p) && peek(p)->type == TOK_OPERATOR &&
           (strcmp(peek(p)->value, "&&") == 0 || strcmp(peek(p)->value, "||") == 0)) {
        int op = strcmp(peek(p)->value, "&&") == 0 ? 1 : 2;
        advance(p);
        AstNode *right = parse_pipeline(p);
        if (!right) {
            ast_free(left);
            return NULL;
        }
        left = ast_new_and_or(left, right, op);
    }
    return left;
}

static AstNode *parse_list(Parser *p) {
    AstNode *left = parse_and_or(p);
    if (!left) {
        return NULL;
    }
    while (peek(p) && peek(p)->type == TOK_OPERATOR &&
           (strcmp(peek(p)->value, ";") == 0 || strcmp(peek(p)->value, "&") == 0)) {
        int op = strcmp(peek(p)->value, ";") == 0 ? 1 : 2;
        advance(p);
        AstNode *right = parse_and_or(p);
        if (right) {
            left = ast_new_list(left, right, op);
        } else {
            ast_free(left);
            return NULL;
        }
    }
    return left;
}

AstNode *parse_tokens(Token *tokens, int count) {
    Parser p;
    parser_init(&p, tokens, count);
    AstNode *node = parse_list(&p);
    if (!node) {
        return NULL;
    }
    if (peek(&p) && peek(&p)->type == TOK_EOF) {
        return node;
    }
    return node;
}
