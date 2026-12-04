#include "builtins.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int builtin_cd(char **argv, int argc) {
    char *target = NULL;
    if (argc > 2) {
        fprintf(stderr, "%s: cd: too many arguments\n", SHELL_NAME);
        return 1;
    }
    if (argc == 2) {
        target = argv[1];
    } else {
        target = getenv("HOME");
        if (!target) {
            fprintf(stderr, "%s: cd: HOME not set\n", SHELL_NAME);
            return 1;
        }
    }
    if (chdir(target) != 0) {
        fprintf(stderr, "%s: cd: %s\n", SHELL_NAME, strerror(errno));
        return 1;
    }
    return 0;
}

static int builtin_pwd(void) {
    char buf[PATH_MAX];
    if (getcwd(buf, sizeof(buf)) == NULL) {
        fprintf(stderr, "%s: pwd: %s\n", SHELL_NAME, strerror(errno));
        return 1;
    }
    printf("%s\n", buf);
    return 0;
}

static int builtin_echo(char **argv, int argc) {
    bool suppress_newline = false;
    int arg_start = 1;
    if (argc > 1 && strcmp(argv[1], "-n") == 0) {
        suppress_newline = true;
        arg_start = 2;
    }
    for (int i = arg_start; i < argc; i++) {
        printf("%s", argv[i]);
        if (i + 1 < argc) {
            printf(" ");
        }
    }
    if (!suppress_newline) {
        printf("\n");
    }
    return 0;
}

static int builtin_help(void) {
    printf("Built-ins: cd, pwd, echo, help, exit, jobs, fg, bg, kill, wait\n");
    return 0;
}

static int builtin_jobs(JobTable *jobs) {
    if (jobs) {
        jobs_print(jobs);
    }
    return 0;
}

static int builtin_fg(JobTable *jobs, char **argv, int argc) {
    (void)argv;
    (void)argc;
    if (!jobs) {
        fprintf(stderr, "%s: fg: no job table\n", SHELL_NAME);
        return 1;
    }
    if (jobs->count == 0) {
        fprintf(stderr, "%s: fg: no current job\n", SHELL_NAME);
        return 1;
    }
    Job *job = &jobs->jobs[jobs->count - 1];
    printf("%s\n", job->cmd ? job->cmd : "job");
    return 0;
}

static int builtin_bg(JobTable *jobs, char **argv, int argc) {
    (void)argv;
    (void)argc;
    if (!jobs || jobs->count == 0) {
        fprintf(stderr, "%s: bg: no current job\n", SHELL_NAME);
        return 1;
    }
    jobs->jobs[jobs->count - 1].state = JOB_RUNNING;
    return 0;
}

static int builtin_kill(char **argv, int argc) {
    if (argc < 2) {
        fprintf(stderr, "%s: kill: missing operand\n", SHELL_NAME);
        return 1;
    }
    int sig = SIGTERM;
    int arg_index = 1;
    if ((argc >= 2) && (strncmp(argv[1], "-s", 2) == 0 || argv[1][0] == '-')) {
        if (strcmp(argv[1], "-s") == 0) {
            if (argc < 3) {
                fprintf(stderr, "%s: kill: missing signal\n", SHELL_NAME);
                return 1;
            }
            sig = atoi(argv[2]);
            arg_index = 3;
        } else {
            sig = atoi(argv[1] + 1);
            arg_index = 2;
        }
    }
    for (int i = arg_index; i < argc; i++) {
        pid_t target = (pid_t)atoi(argv[i]);
        if (kill(target, sig) != 0) {
            fprintf(stderr, "%s: kill: %s\n", SHELL_NAME, strerror(errno));
            return 1;
        }
    }
    return 0;
}

static int builtin_wait(JobTable *jobs, char **argv, int argc) {
    (void)jobs;
    if (argc == 1) {
        return 0;
    }
    if (argc > 2) {
        fprintf(stderr, "%s: wait: too many arguments\n", SHELL_NAME);
        return 1;
    }
    int job_num = atoi(argv[1]);
    if (job_num <= 0) {
        fprintf(stderr, "%s: wait: invalid job id\n", SHELL_NAME);
        return 1;
    }
    return 0;
}

int builtin_exec(const char *cmd, char **argv, int argc, JobTable *jobs, int *status_out) {
    int status = 0;

    if (!cmd) {
        return 1;
    }

    if (strcmp(cmd, "cd") == 0) {
        status = builtin_cd(argv, argc);
    } else if (strcmp(cmd, "pwd") == 0) {
        status = builtin_pwd();
    } else if (strcmp(cmd, "echo") == 0) {
        status = builtin_echo(argv, argc);
    } else if (strcmp(cmd, "help") == 0) {
        status = builtin_help();
    } else if (strcmp(cmd, "jobs") == 0) {
        status = builtin_jobs(jobs);
    } else if (strcmp(cmd, "fg") == 0) {
        status = builtin_fg(jobs, argv, argc);
    } else if (strcmp(cmd, "bg") == 0) {
        status = builtin_bg(jobs, argv, argc);
    } else if (strcmp(cmd, "kill") == 0) {
        status = builtin_kill(argv, argc);
    } else if (strcmp(cmd, "wait") == 0) {
        status = builtin_wait(jobs, argv, argc);
    } else if (strcmp(cmd, "exit") == 0) {
        if (argc > 2) {
            fprintf(stderr, "%s: exit: too many arguments\n", SHELL_NAME);
            status = 1;
        } else {
            status = argc == 2 ? atoi(argv[1]) : 0;
            if (status_out) {
                *status_out = status;
            }
            return 2;
        }
    } else {
        return 0;
    }

    if (status_out) {
        *status_out = status;
    }
    return 1;
}
