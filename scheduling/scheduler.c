#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "number.h"

enum { MAX_JOBS = 10 };
typedef struct {
    int id, arrival, burst, remaining, first_run, completion;
    pid_t pid;
} Job;

static volatile sig_atomic_t interrupted;

static void stop(int sig) {
    interrupted = sig;
}

static int by_arrival(const void *a, const void *b) {
    const Job *left = a, *right = b;
    if (left->arrival != right->arrival) return left->arrival - right->arrival;
    return left->id - right->id;
}

static int read_jobs(const char *path, Job *jobs) {
    FILE *file = fopen(path, "r");
    if (!file) {
        perror(path);
        return 0;
    }
    char line[256], id[32], at[32], bt[32], extra;
    int count = 0;
    while (fgets(line, sizeof(line), file)) {
        int fields = sscanf(line, "%31s %31s %31s %c", id, at, bt, &extra);
        if (fields == EOF) continue;
        if (fields != 3 || count == MAX_JOBS) goto invalid;
        if (!count && !strcmp(id, "idx") && !strcmp(at, "at") && !strcmp(bt, "bt")) continue;
        int idx = number(id, 0, INT_MAX);
        for (int i = 0; i < count; ++i) {
            if (idx == jobs[i].id) goto invalid;
        }
        int burst = number(bt, 1, 100000);
        jobs[count++] = (Job){.id = idx, .arrival = number(at, 0, 100000),
                             .burst = burst, .remaining = burst, .first_run = -1};
    }
    if (ferror(file) || !count) goto invalid;
    fclose(file);
    qsort(jobs, count, sizeof(*jobs), by_arrival);
    return count;

invalid:
    fprintf(stderr, "%s: expected 1-10 unique jobs (id arrival burst)\n", path);
    fclose(file);
    return 0;
}

// A worker stops itself after exec. Wait for that handshake and each later
// suspension before dispatching another job on the simulated single CPU.
static bool wait_stopped(Job *job) {
    int status;
    pid_t pid;
    do {
        pid = waitpid(job->pid, &status, WUNTRACED);
    } while (pid < 0 && errno == EINTR);
    if (pid > 0 && WIFSTOPPED(status)) return true;
    job->pid = 0;
    return false;
}

static void finish(Job *job) {
    if (job->pid <= 0) return;
    kill(job->pid, SIGTERM);
    kill(job->pid, SIGCONT);
    while (waitpid(job->pid, NULL, 0) < 0 && errno == EINTR) {}
    job->pid = 0;
}

static bool run_worker(Job *job, int duration, int tick_ms) {
    if (!job->pid) {
        job->pid = fork();
        if (job->pid < 0) {
            perror("fork");
            return false;
        }
        if (!job->pid) {
            char path[PATH_MAX], id[32];
            ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
            if (len <= 0 || (size_t)len >= sizeof(path) - 1) _exit(1);
            path[len] = '\0';
            char *name = strrchr(path, '/');
            if (!name || (size_t)(name + 1 - path) + sizeof("worker") > sizeof(path)) _exit(1);
            memcpy(name + 1, "worker", sizeof("worker"));
            snprintf(id, sizeof(id), "%d", job->id);
            execl(path, "worker", id, (char *)NULL);
            perror("worker");
            _exit(1);
        }
        if (!wait_stopped(job)) return false;
    }
    if (kill(job->pid, SIGCONT) < 0) return false;
    struct timespec tick = {tick_ms / 1000, (tick_ms % 1000) * 1000000L};
    for (int i = 0; i < duration && !interrupted; ++i) {
        if (nanosleep(&tick, NULL) < 0) return false;
    }
    if (duration == job->remaining) {
        finish(job);
    } else if (kill(job->pid, SIGSTOP) < 0 || !wait_stopped(job)) {
        return false;
    }
    return !interrupted;
}

static void report(const Job *jobs, int count) {
    int total_wait = 0, total_turn = 0, total_response = 0;
    puts("id arrival burst completion turnaround waiting response");
    for (int i = 0; i < count; ++i) {
        const Job *j = &jobs[i];
        int turn = j->completion - j->arrival;
        int wait = turn - j->burst;
        int response = j->first_run - j->arrival;
        printf("%2d %7d %5d %10d %10d %7d %8d\n", j->id, j->arrival, j->burst,
               j->completion, turn, wait, response);
        total_wait += wait;
        total_turn += turn;
        total_response += response;
    }
    printf("Mean turnaround=%.2f waiting=%.2f response=%.2f\n",
           (double)total_turn / count, (double)total_wait / count, (double)total_response / count);
}

int main(int argc, char **argv) {
    int tick_ms = 0;
    if (argc >= 5 && !strcmp(argv[argc - 2], "--tick-ms")) {
        tick_ms = number(argv[argc - 1], 1, 10000);
        argc -= 2;
    }
    bool sjf = argc >= 2 && !strcmp(argv[1], "sjf");
    bool rr = argc >= 2 && !strcmp(argv[1], "rr");
    if (argc != (rr ? 4 : 3) || (!rr && !sjf && strcmp(argv[1], "fcfs"))) {
        fputs("Usage: scheduler {fcfs|sjf|rr} FILE [QUANTUM for rr] [--tick-ms MS]\n", stderr);
        return 1;
    }
    int quantum = rr ? number(argv[3], 1, 100000) : INT_MAX;
    Job jobs[MAX_JOBS], *ready[MAX_JOBS];
    int count = read_jobs(argv[2], jobs);
    if (!count) return 1;
    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    setvbuf(stdout, NULL, _IOLBF, 0);

    int now = 0, next = 0, queued = 0;
    while ((next < count || queued) && !interrupted) {
        if (!queued && jobs[next].arrival > now) {
            printf("[%d,%d) idle\n", now, jobs[next].arrival);
            now = jobs[next].arrival;
        }
        while (next < count && jobs[next].arrival <= now) ready[queued++] = &jobs[next++];

        int pick = 0;
        if (sjf) {
            for (int i = 1; i < queued; ++i) {
                if (ready[i]->burst < ready[pick]->burst) pick = i;
            }
        }
        Job *job = ready[pick];
        --queued;
        memmove(ready + pick, ready + pick + 1, (queued - pick) * sizeof(*ready));

        if (job->first_run < 0) job->first_run = now;
        int duration = job->remaining < quantum ? job->remaining : quantum;
        printf("[%d,%d) P%d\n", now, now + duration, job->id);
        if (tick_ms && !run_worker(job, duration, tick_ms)) {
            fputs("Worker run interrupted or failed\n", stderr);
            interrupted = 1;
            break;
        }
        now += duration;
        job->remaining -= duration;

        // Arrivals at the slice boundary precede the preempted job.
        while (next < count && jobs[next].arrival <= now) ready[queued++] = &jobs[next++];
        if (job->remaining) ready[queued++] = job;
        else job->completion = now;
    }
    for (int i = 0; i < count; ++i) finish(&jobs[i]);
    if (interrupted) return 1;
    report(jobs, count);
    return 0;
}
