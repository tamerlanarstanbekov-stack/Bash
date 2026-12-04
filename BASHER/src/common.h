#ifndef COMMON_H
#define COMMON_H

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdbool.h>

#define SHELL_NAME "basher"
#define MAX_ARGS 256

void shell_error(const char *cmd, const char *message);
void shell_error_errno(const char *cmd, const char *message);

#endif
