#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "ast.h"
#include "jobs.h"

int execute_ast(AstNode *node, JobTable *jobs, int *last_status);

#endif
