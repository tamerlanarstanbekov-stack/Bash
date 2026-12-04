#ifndef BUILTINS_H
#define BUILTINS_H

#include "ast.h"
#include "jobs.h"
#include "common.h"

int builtin_exec(const char *cmd, char **argv, int argc, JobTable *jobs, int *status_out);

#endif
