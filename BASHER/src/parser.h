#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "ast.h"

AstNode *parse_tokens(Token *tokens, int count);

#endif
