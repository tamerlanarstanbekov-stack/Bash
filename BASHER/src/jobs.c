#include "jobs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void job_reset(Job *job) {
    if (!job) {
        return;
    }
    job->id = 0;
    job->pgid = 0;
    job->pid = 0;
    job->cmd = NULL;
    job->state = JOB_DONE;
    job->status = 0;
}

void jobs_init(JobTable *table) {
    if (!table) {
        return;
    }
    memset(table, 0, sizeof(*table));
    table->count = 0;
    table->current = 0;
    table->previous = 0;
}

void jobs_add(JobTable *table, pid_t pgid, pid_t pid, const char *cmd) {
    if (!table || !cmd) {
        return;
    }
    if (table->count >= MAX_JOBS) {
        return;
    }
    Job *job = &table->jobs[table->count];
    job->id = table->count + 1;
    job->pgid = pgid;
    job->pid = pid;
    job->cmd = strdup(cmd);
    job->state = JOB_RUNNING;
    job->status = 0;
    table->current = job->id;
    table->previous = (table->count > 0) ? table->jobs[table->count - 1].id : 0;
    table->count++;
}

void jobs_update_status(JobTable *table, pid_t pid, int status, bool exited) {
    if (!table) {
        return;
    }
    for (int i = 0; i < table->count; i++) {
        if (table->jobs[i].pid == pid || table->jobs[i].pgid == pid) {
            table->jobs[i].status = status;
            table->jobs[i].state = exited ? JOB_DONE : JOB_RUNNING;
            if (exited) {
                table->jobs[i].pid = 0;
            }
            return;
        }
    }
}

void jobs_remove_done(JobTable *table) {
    if (!table) {
        return;
    }
    for (int i = 0; i < table->count; i++) {
        if (table->jobs[i].state == JOB_DONE) {
            free(table->jobs[i].cmd);
            job_reset(&table->jobs[i]);
            for (int j = i; j + 1 < table->count; j++) {
                table->jobs[j] = table->jobs[j + 1];
            }
            table->count--;
            i--;
        }
    }
    if (table->count > 0) {
        table->current = table->jobs[table->count - 1].id;
        table->previous = table->count > 1 ? table->jobs[table->count - 2].id : 0;
    } else {
        table->current = 0;
        table->previous = 0;
    }
}

void jobs_print(JobTable *table) {
    if (!table) {
        return;
    }
    for (int i = 0; i < table->count; i++) {
        const char *state = table->jobs[i].state == JOB_RUNNING ? "Running" : "Stopped";
        const char *marker = (table->jobs[i].id == table->current) ? "+" : (table->jobs[i].id == table->previous ? "-" : " ");
        printf("[%d]%s  %s  %s\n", table->jobs[i].id, marker, state, table->jobs[i].cmd ? table->jobs[i].cmd : "");
    }
}

Job *jobs_find_by_id(JobTable *table, int id) {
    if (!table) {
        return NULL;
    }
    for (int i = 0; i < table->count; i++) {
        if (table->jobs[i].id == id) {
            return &table->jobs[i];
        }
    }
    return NULL;
}

Job *jobs_find_by_pid(JobTable *table, pid_t pid) {
    if (!table) {
        return NULL;
    }
    for (int i = 0; i < table->count; i++) {
        if (table->jobs[i].pid == pid || table->jobs[i].pgid == pid) {
            return &table->jobs[i];
        }
    }
    return NULL;
}

int jobs_last_status(JobTable *table, int id) {
    Job *job = jobs_find_by_id(table, id);
    if (!job) {
        return 1;
    }
    return job->status;
}

void jobs_free(JobTable *table) {
    if (!table) {
        return;
    }
    for (int i = 0; i < table->count; i++) {
        free(table->jobs[i].cmd);
    }
    memset(table, 0, sizeof(*table));
}
