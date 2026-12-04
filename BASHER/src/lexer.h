#ifndef LEXER_H
#define LEXER_H

#include "common.h"

typedef enum {
    TOK_WORD,
    TOK_OPERATOR,
    TOK_EOF
} TokenType;

typedef struct {
    TokenType type;
    char *value;
} Token;

int lex_line(const char *input, Token **tokens_out, int *count_out);
void free_tokens(Token *tokens, int count);

#endif
