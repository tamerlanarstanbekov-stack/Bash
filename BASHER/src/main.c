#include "common.h"
#include "lexer.h"
#include "parser.h"
#include "executor.h"
#include "jobs.h"

static void print_tokens(Token *tokens, int count) {
    for (int i = 0; i < count; i++) {
        printf("[%d] type=%d value=%s\n", i, tokens[i].type, tokens[i].value ? tokens[i].value : "(null)");
    }
}

static void print_ast(AstNode *node, int level) {
    if (!node) {
        return;
    }
    for (int i = 0; i < level; i++) {
        printf("  ");
    }
    switch (node->type) {
        case NODE_COMMAND:
            printf("COMMAND");
            for (int i = 0; i < node->data.command.argc; i++) {
                printf(" %s", node->data.command.argv[i]);
            }
            printf("\n");
            break;
        case NODE_PIPE:
            printf("PIPE\n");
            for (int i = 0; i < node->data.pipeline.count; i++) {
                print_ast(node->data.pipeline.items[i], level + 1);
            }
            break;
        case NODE_AND_OR:
            printf("AND_OR op=%d\n", node->data.and_or.op);
            print_ast(node->data.and_or.left, level + 1);
            print_ast(node->data.and_or.right, level + 1);
            break;
        case NODE_LIST:
            printf("LIST op=%d\n", node->data.list.op);
            print_ast(node->data.list.left, level + 1);
            if (node->data.list.right) {
                print_ast(node->data.list.right, level + 1);
            }
            break;
        case NODE_SUBSHELL:
            printf("SUBSHELL\n");
            print_ast(node->data.subshell.child, level + 1);
            break;
        default:
            printf("UNKNOWN\n");
            break;
    }
}

static int run_single_line(const char *line, JobTable *jobs) {
    Token *tokens = NULL;
    int count = 0;
    int status = 0;
    AstNode *tree = NULL;

    if (lex_line(line, &tokens, &count) != 0) {
        fprintf(stderr, "%s: syntax error\n", SHELL_NAME);
        free_tokens(tokens, count);
        return 2;
    }

    if (strcmp(line, "") == 0) {
        free_tokens(tokens, count);
        return 0;
    }

    for (int i = 0; i < count; i++) {
        if (tokens[i].type == TOK_OPERATOR && strcmp(tokens[i].value, "&&") == 0) {
            ;
        }
    }

    tree = parse_tokens(tokens, count);
    if (!tree) {
        fprintf(stderr, "%s: syntax error\n", SHELL_NAME);
        free_tokens(tokens, count);
        return 2;
    }

    status = execute_ast(tree, jobs, &status);
    ast_free(tree);
    free_tokens(tokens, count);
    return status;
}

int main(int argc, char **argv) {
    JobTable jobs;
    jobs_init(&jobs);
    int last_status = 0;

    if (argc >= 2 && strcmp(argv[1], "--dump-tokens") == 0) {
        char *line = NULL;
        size_t cap = 0;
        if (getline(&line, &cap, stdin) == -1) {
            free(line);
            return 0;
        }
        Token *tokens = NULL;
        int count = 0;
        if (lex_line(line, &tokens, &count) == 0) {
            print_tokens(tokens, count);
        }
        free_tokens(tokens, count);
        free(line);
        return 0;
    }

    if (argc >= 2 && strcmp(argv[1], "--dump-ast") == 0) {
        char *line = NULL;
        size_t cap = 0;
        if (getline(&line, &cap, stdin) == -1) {
            free(line);
            return 0;
        }
        Token *tokens = NULL;
        int count = 0;
        if (lex_line(line, &tokens, &count) == 0) {
            AstNode *tree = parse_tokens(tokens, count);
            if (tree) {
                print_ast(tree, 0);
                ast_free(tree);
            }
        }
        free_tokens(tokens, count);
        free(line);
        return 0;
    }

    if (argc >= 3 && strcmp(argv[1], "-c") == 0) {
        int status = run_single_line(argv[2], &jobs);
        jobs_free(&jobs);
        return status;
    }

    if (isatty(STDIN_FILENO)) {
        printf("basher> ");
    }

    while (1) {
        char *line = NULL;
        size_t cap = 0;
        ssize_t nread = getline(&line, &cap, stdin);
        if (nread == -1) {
            if (isatty(STDIN_FILENO)) {
                printf("\n");
            }
            free(line);
            break;
        }

        if (line[nread - 1] == '\n') {
            line[nread - 1] = '\0';
        }

        if (line[0] == '\0') {
            free(line);
            if (isatty(STDIN_FILENO)) {
                printf("basher> ");
            }
            continue;
        }

        last_status = run_single_line(line, &jobs);
        free(line);

        if (last_status == 2) {
            last_status = 2;
        }

        if (isatty(STDIN_FILENO)) {
            printf("basher> ");
        }
    }

    jobs_free(&jobs);
    return last_status;
}
