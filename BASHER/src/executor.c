#include "executor.h"
#include "common.h"
#include "builtins.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char *join_command(const char *cmd, char **argv, int argc) {
    size_t total = 0;
    for (int i = 0; i < argc; i++) {
        total += strlen(argv[i]) + 1;
    }
    char *buf = calloc(total + 1, sizeof(char));
    if (!buf) {
        return NULL;
    }
    size_t pos = 0;
    for (int i = 0; i < argc; i++) {
        size_t len = strlen(argv[i]);
        memcpy(buf + pos, argv[i], len);
        pos += len;
        if (i + 1 < argc) {
            buf[pos++] = ' ';
        }
    }
    if (cmd && strcmp(cmd, "") != 0) {
        char *combined = calloc(strlen(cmd) + total + 2, sizeof(char));
        if (!combined) {
            free(buf);
            return NULL;
        }
        snprintf(combined, strlen(cmd) + total + 2, "%s %s", cmd, buf);
        free(buf);
        return combined;
    }
    return buf;
}

static int apply_redirections(const Redirection *redirs, int redir_count) {
    for (int i = 0; i < redir_count; i++) {
        int fd = -1;
        if (redirs[i].op == 1) {
            fd = open(redirs[i].file, O_RDONLY, 0666);
        } else if (redirs[i].op == 2) {
            fd = open(redirs[i].file, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        } else if (redirs[i].op == 3) {
            fd = open(redirs[i].file, O_WRONLY | O_CREAT | O_APPEND, 0666);
        }
        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, redirs[i].file ? redirs[i].file : "redirection", strerror(errno));
            return 1;
        }
        if (dup2(fd, redirs[i].op == 1 ? STDIN_FILENO : STDOUT_FILENO) < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, redirs[i].file ? redirs[i].file : "redirection", strerror(errno));
            close(fd);
            return 1;
        }
        close(fd);
    }
    return 0;
}

static int execute_simple_command(AstNode *node, JobTable *jobs, int *last_status) {
    char **argv = node->data.command.argv;
    int argc = node->data.command.argc;
    char *cmd_name = argc > 0 ? argv[0] : "";
    int builtin_result = builtin_exec(cmd_name, argv, argc, jobs, last_status);

    if (builtin_result == 2) {
        return 2;
    }
    if (builtin_result != 0) {
        return *last_status;
    }

    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "%s: fork: %s\n", SHELL_NAME, strerror(errno));
        return 1;
    }
    if (pid == 0) {
        if (apply_redirections(node->data.command.redirs, node->data.command.redir_count) != 0) {
            _exit(1);
        }
        execvp(cmd_name, argv);
        fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd_name, strerror(errno));
        _exit(errno == ENOENT ? 127 : 126);
    }

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        fprintf(stderr, "%s: waitpid: %s\n", SHELL_NAME, strerror(errno));
        return 1;
    }
    if (WIFEXITED(status)) {
        *last_status = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        *last_status = 128 + WTERMSIG(status);
    }
    return *last_status;
}

static int execute_pipeline(AstNode *node, JobTable *jobs, int *last_status) {
    int n = node->data.pipeline.count;
    int pipes[2][2] = {{-1, -1}, {-1, -1}};
    pid_t pids[64];
    int pid_count = 0;
    char *cmd_text = NULL;

    for (int i = 0; i < n; i++) {
        int prev_read = i > 0 ? pipes[(i - 1) % 2][0] : -1;
        int next_write = i + 1 < n ? pipes[i % 2][1] : -1;
        if (i + 1 < n) {
            if (pipe(pipes[i % 2]) < 0) {
                fprintf(stderr, "%s: pipe: %s\n", SHELL_NAME, strerror(errno));
                return 1;
            }
        }

        pid_t pid = fork();
        if (pid < 0) {
            fprintf(stderr, "%s: fork: %s\n", SHELL_NAME, strerror(errno));
            return 1;
        }
        if (pid == 0) {
            if (prev_read >= 0) {
                dup2(prev_read, STDIN_FILENO);
                close(prev_read);
            }
            if (next_write >= 0) {
                dup2(next_write, STDOUT_FILENO);
                close(next_write);
            }
            for (int j = 0; j < n - 1; j++) {
                if (pipes[j][0] >= 0) {
                    close(pipes[j][0]);
                }
                if (pipes[j][1] >= 0) {
                    close(pipes[j][1]);
                }
            }
            if (node->data.pipeline.items[i]->type == NODE_COMMAND) {
                AstNode *cmd = node->data.pipeline.items[i];
                char **argv = cmd->data.command.argv;
                int argc = cmd->data.command.argc;
                char *cmd_name = argc > 0 ? argv[0] : "";
                int builtin_result = builtin_exec(cmd_name, argv, argc, jobs, last_status);
                if (builtin_result == 2) {
                    _exit(*last_status);
                }
                if (builtin_result != 0) {
                    if (apply_redirections(cmd->data.command.redirs, cmd->data.command.redir_count) != 0) {
                        _exit(1);
                    }
                    if (strcmp(cmd_name, "") != 0) {
                        execvp(cmd_name, argv);
                        fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd_name, strerror(errno));
                        _exit(errno == ENOENT ? 127 : 126);
                    }
                    _exit(127);
                }
                if (apply_redirections(cmd->data.command.redirs, cmd->data.command.redir_count) != 0) {
                    _exit(1);
                }
                if (strcmp(cmd_name, "") != 0) {
                    execvp(cmd_name, argv);
                    fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd_name, strerror(errno));
                    _exit(errno == ENOENT ? 127 : 126);
                }
                _exit(127);
            }
            _exit(127);
        }

        pids[pid_count++] = pid;

        if (prev_read >= 0) {
            close(prev_read);
        }
        if (next_write >= 0) {
            close(next_write);
        }

        if (i == 0) {
            char **argv = node->data.pipeline.items[i]->data.command.argv;
            if (argv && argv[0]) {
                cmd_text = join_command(argv[0], argv, node->data.pipeline.items[i]->data.command.argc);
            }
        }
    }

    int final_status = 0;
    for (int i = 0; i < pid_count; i++) {
        int status = 0;
        if (waitpid(pids[i], &status, 0) < 0) {
            fprintf(stderr, "%s: waitpid: %s\n", SHELL_NAME, strerror(errno));
            return 1;
        }
        if (WIFEXITED(status)) {
            final_status = WEXITSTATUS(status);
        } else if (WIFSIGNALED(status)) {
            final_status = 128 + WTERMSIG(status);
        }
    }
    free(cmd_text);
    *last_status = final_status;
    return final_status;
}

static int execute_and_or(AstNode *node, JobTable *jobs, int *last_status) {
    int left_status = execute_ast(node->data.and_or.left, jobs, last_status);
    if (node->data.and_or.op == 1 && left_status == 0 && node->data.and_or.right) {
        return execute_ast(node->data.and_or.right, jobs, last_status);
    }
    if (node->data.and_or.op == 2 && left_status != 0 && node->data.and_or.right) {
        return execute_ast(node->data.and_or.right, jobs, last_status);
    }
    return left_status;
}

static int execute_list(AstNode *node, JobTable *jobs, int *last_status) {
    int left_status = execute_ast(node->data.list.left, jobs, last_status);
    if (!node->data.list.right) {
        return left_status;
    }
    if (node->data.list.op == 1) {
        return execute_ast(node->data.list.right, jobs, last_status);
    }
    if (node->data.list.op == 2) {
        return execute_ast(node->data.list.right, jobs, last_status);
    }
    return left_status;
}

int execute_ast(AstNode *node, JobTable *jobs, int *last_status) {
    if (!node) {
        return 1;
    }
    switch (node->type) {
        case NODE_COMMAND:
            return execute_simple_command(node, jobs, last_status);
        case NODE_PIPE:
            return execute_pipeline(node, jobs, last_status);
        case NODE_AND_OR:
            return execute_and_or(node, jobs, last_status);
        case NODE_LIST:
            return execute_list(node, jobs, last_status);
        case NODE_SUBSHELL:
            if (node->data.subshell.child) {
                return execute_ast(node->data.subshell.child, jobs, last_status);
            }
            return 1;
        default:
            return 1;
    }
}
