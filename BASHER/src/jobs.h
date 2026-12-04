#ifndef JOBS_H
#define JOBS_H

#include <stdbool.h>
#include <sys/types.h>

#define MAX_JOBS 128

typedef enum {
    JOB_RUNNING = 0,
    JOB_STOPPED,
    JOB_DONE
} JobState;

typedef struct {
    int id;
    pid_t pgid;
    pid_t pid;
    char *cmd;
    JobState state;
    int status;
} Job;

typedef struct {
    Job jobs[MAX_JOBS];
    int count;
    int current;
    int previous;
} JobTable;

void jobs_init(JobTable *table);
void jobs_add(JobTable *table, pid_t pgid, pid_t pid, const char *cmd);
void jobs_update_status(JobTable *table, pid_t pid, int status, bool exited);
void jobs_remove_done(JobTable *table);
void jobs_print(JobTable *table);
Job *jobs_find_by_id(JobTable *table, int id);
Job *jobs_find_by_pid(JobTable *table, pid_t pid);
int jobs_last_status(JobTable *table, int id);
void jobs_free(JobTable *table);

#endif
