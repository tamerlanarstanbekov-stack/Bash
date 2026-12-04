#include "common.h"

void shell_error(const char *cmd, const char *message) {
    fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd ? cmd : "shell", message ? message : "error");
}

void shell_error_errno(const char *cmd, const char *message) {
    fprintf(stderr, "%s: %s: %s: %s\n", SHELL_NAME, cmd ? cmd : "shell", message ? message : "error", strerror(errno));
}
