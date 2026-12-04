#include "ast.h"

#include <stdlib.h>

static void free_node(AstNode *node) {
    if (!node) {
        return;
    }

    switch (node->type) {
        case NODE_LIST:
            free_node(node->data.list.left);
            free_node(node->data.list.right);
            break;
        case NODE_AND_OR:
            free_node(node->data.and_or.left);
            free_node(node->data.and_or.right);
            break;
        case NODE_PIPE:
            for (int i = 0; i < node->data.pipeline.count; i++) {
                free_node(node->data.pipeline.items[i]);
            }
            free(node->data.pipeline.items);
            break;
        case NODE_COMMAND:
            for (int i = 0; i < node->data.command.argc; i++) {
                free(node->data.command.argv[i]);
            }
            free(node->data.command.argv);
            break;
        case NODE_SUBSHELL:
            free_node(node->data.subshell.child);
            break;
    }

    free(node);
}

AstNode *ast_new_list(AstNode *left, AstNode *right, int op) {
    AstNode *node = calloc(1, sizeof(*node));
    if (!node) {
        return NULL;
    }
    node->type = NODE_LIST;
    node->data.list.left = left;
    node->data.list.right = right;
    node->data.list.op = op;
    return node;
}

AstNode *ast_new_and_or(AstNode *left, AstNode *right, int op) {
    AstNode *node = calloc(1, sizeof(*node));
    if (!node) {
        return NULL;
    }
    node->type = NODE_AND_OR;
    node->data.and_or.left = left;
    node->data.and_or.right = right;
    node->data.and_or.op = op;
    return node;
}

AstNode *ast_new_pipeline(AstNode **items, int count) {
    AstNode *node = calloc(1, sizeof(*node));
    if (!node) {
        return NULL;
    }
    node->type = NODE_PIPE;
    node->data.pipeline.items = items;
    node->data.pipeline.count = count;
    return node;
}

AstNode *ast_new_command(char **argv, int argc, Redirection *redirs, int redir_count, bool background) {
    AstNode *node = calloc(1, sizeof(*node));
    if (!node) {
        return NULL;
    }
    node->type = NODE_COMMAND;
    node->data.command.argv = argv;
    node->data.command.argc = argc;
    node->data.command.background = background;
    for (int i = 0; i < redir_count && i < MAX_REDIRS; i++) {
        node->data.command.redirs[i] = redirs[i];
    }
    node->data.command.redir_count = redir_count;
    return node;
}

AstNode *ast_new_subshell(AstNode *child, Redirection *redirs, int redir_count) {
    AstNode *node = calloc(1, sizeof(*node));
    if (!node) {
        return NULL;
    }
    node->type = NODE_SUBSHELL;
    node->data.subshell.child = child;
    for (int i = 0; i < redir_count && i < MAX_REDIRS; i++) {
        node->data.subshell.redirs[i] = redirs[i];
    }
    node->data.subshell.redir_count = redir_count;
    return node;
}

void ast_free(AstNode *node) {
    free_node(node);
}
