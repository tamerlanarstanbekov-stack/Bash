#ifndef AST_H
#define AST_H

#include <stdbool.h>

#define MAX_REDIRS 32

typedef struct {
    char *file;
    int op;
} Redirection;

typedef enum {
    NODE_LIST,
    NODE_AND_OR,
    NODE_PIPE,
    NODE_COMMAND,
    NODE_SUBSHELL
} NodeType;

typedef struct AstNode AstNode;

struct AstNode {
    NodeType type;
    union {
        struct {
            AstNode *left;
            AstNode *right;
            int op;
        } list;
        struct {
            AstNode *left;
            AstNode *right;
            int op;
        } and_or;
        struct {
            AstNode **items;
            int count;
        } pipeline;
        struct {
            char **argv;
            int argc;
            Redirection redirs[MAX_REDIRS];
            int redir_count;
            bool background;
        } command;
        struct {
            AstNode *child;
            Redirection redirs[MAX_REDIRS];
            int redir_count;
        } subshell;
    } data;
};

AstNode *ast_new_list(AstNode *left, AstNode *right, int op);
AstNode *ast_new_and_or(AstNode *left, AstNode *right, int op);
AstNode *ast_new_pipeline(AstNode **items, int count);
AstNode *ast_new_command(char **argv, int argc, Redirection *redirs, int redir_count, bool background);
AstNode *ast_new_subshell(AstNode *child, Redirection *redirs, int redir_count);
void ast_free(AstNode *node);

#endif
