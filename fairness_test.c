#define _POSIX_C_SOURCE 200809L

#include "log.h"
#include "pthread_lock.h"
#include "tas.h"
#include "ticket.h"
#include "ttas.h"
#include "ttas_backoff.h"

#include <errno.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum {
    LOCK_TAS,
    LOCK_TTAS,
    LOCK_TTAS_BACKOFF,
    LOCK_TICKET,
    LOCK_PTHREAD_MUTEX
} lock_kind_t;

typedef struct {
    tas_lock_t tas;
    ttas_lock_t ttas;
    ttas_backoff_lock_t ttas_backoff;
    ticket_lock_t ticket;
    pthread_lock_t pthread_mutex;
} locks_t;

typedef struct {
    int tid;
    int C;
    locks_t *locks;
    shared_t *shared;
    pthread_barrier_t *start;
    atomic_bool *stop;
    uint64_t *counts;
} thread_arg_t;

static void *(*selected_worker)(void *);

static int parse_lock(const char *name, lock_kind_t *kind) {
    if (strcmp(name, "tas") == 0)
        *kind = LOCK_TAS;
    else if (strcmp(name, "ttas") == 0)
        *kind = LOCK_TTAS;
    else if (strcmp(name, "ttas_backoff") == 0)
        *kind = LOCK_TTAS_BACKOFF;
    else if (strcmp(name, "ticket") == 0)
        *kind = LOCK_TICKET;
    else if (strcmp(name, "pthread_mutex") == 0)
        *kind = LOCK_PTHREAD_MUTEX;
    else
        return -1;
    return 0;
}

#define DEFINE_WORKER(name, member, acquire, release)                         \
    static void *run_##name(void *arg_ptr) {                                    \
        thread_arg_t *arg = arg_ptr;                                              \
        uint64_t count = 0;                                                       \
        pthread_barrier_wait(arg->start);                                         \
        while (!atomic_load_explicit(arg->stop, memory_order_relaxed)) {          \
            acquire(&arg->locks->member);                                           \
            shared_work(arg->shared, 0, arg->C);                                    \
            release(&arg->locks->member);                                           \
            count++;                                                                \
        }                                                                         \
        arg->counts[arg->tid] = count;                                            \
        return NULL;                                                              \
    }

DEFINE_WORKER(tas, tas, tas_lock, tas_unlock)
DEFINE_WORKER(ttas, ttas, ttas_lock, ttas_unlock)
DEFINE_WORKER(ttas_backoff, ttas_backoff, ttas_backoff_lock,
                            ttas_backoff_unlock)
DEFINE_WORKER(ticket, ticket, ticket_lock, ticket_unlock)
DEFINE_WORKER(pthread_mutex, pthread_mutex, pthread_lock_acquire,
                            pthread_lock_release)

static int select_worker(lock_kind_t kind) {
    switch (kind) {
        case LOCK_TAS: selected_worker = run_tas; break;
        case LOCK_TTAS: selected_worker = run_ttas; break;
        case LOCK_TTAS_BACKOFF: selected_worker = run_ttas_backoff; break;
        case LOCK_TICKET: selected_worker = run_ticket; break;
        case LOCK_PTHREAD_MUTEX: selected_worker = run_pthread_mutex; break;
        default: return -1;
    }
    return 0;
}

static int parse_positive(const char *text, const char *label, int *value) {
    char *end = NULL;
    long parsed = strtol(text, &end, 10);
    if (*text == '\0' || *end != '\0' || parsed <= 0 || parsed > 1000000) {
        fprintf(stderr, "%s must be a positive integer\n", label);
        return -1;
    }
    *value = (int)parsed;
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <lock> <N> <C> <duration_seconds>\n", argv[0]);
        return EXIT_FAILURE;
    }

    lock_kind_t kind;
    int n, C, duration;
    if (parse_lock(argv[1], &kind) != 0) {
        fprintf(stderr, "Unknown lock: %s\n", argv[1]);
        return EXIT_FAILURE;
    }
    if (select_worker(kind) != 0)
        return EXIT_FAILURE;
    if (parse_positive(argv[2], "N", &n) != 0 ||
            parse_positive(argv[3], "C", &C) != 0 ||
            parse_positive(argv[4], "duration", &duration) != 0)
        return EXIT_FAILURE;

    pthread_t *threads = calloc((size_t)n, sizeof(*threads));
    thread_arg_t *args = calloc((size_t)n, sizeof(*args));
    uint64_t *counts = calloc((size_t)n, sizeof(*counts));
    if (!threads || !args || !counts) {
        perror("calloc");
        free(threads);
        free(args);
        free(counts);
        return EXIT_FAILURE;
    }

    locks_t locks = {.tas = {.flag = ATOMIC_FLAG_INIT}};
    atomic_init(&locks.ttas.locked, 0);
    atomic_init(&locks.ttas_backoff.locked, 0);
    atomic_init(&locks.ticket.next_ticket, 0);
    atomic_init(&locks.ticket.now_serving, 0);
    if (pthread_lock_init(&locks.pthread_mutex) != 0) {
        fprintf(stderr, "Could not initialize pthread mutex\n");
        free(threads);
        free(args);
        free(counts);
        return EXIT_FAILURE;
    }

    pthread_barrier_t start;
    if (pthread_barrier_init(&start, NULL, (unsigned)n + 1) != 0) {
        fprintf(stderr, "Could not initialize start barrier\n");
        pthread_lock_destroy(&locks.pthread_mutex);
        free(threads);
        free(args);
        free(counts);
        return EXIT_FAILURE;
    }

    atomic_bool stop;
    atomic_init(&stop, false);
    shared_t shared = {0};
    for (int tid = 0; tid < n; tid++) {
        args[tid] = (thread_arg_t){
                .tid = tid,
                .C = C,
                .locks = &locks,
                .shared = &shared,
                .start = &start,
                .stop = &stop,
                .counts = counts,
        };
        if (pthread_create(&threads[tid], NULL, selected_worker, &args[tid]) != 0) {
            fprintf(stderr, "Could not create worker thread\n");
            exit(EXIT_FAILURE);
        }
    }

    pthread_barrier_wait(&start);
    struct timespec remaining = {.tv_sec = duration, .tv_nsec = 0};
    while (nanosleep(&remaining, &remaining) != 0 && errno == EINTR) {
    }
    atomic_store_explicit(&stop, true, memory_order_relaxed);

    for (int tid = 0; tid < n; tid++)
        pthread_join(threads[tid], NULL);

    uint64_t min = counts[0], max = counts[0];
    long double sum = 0.0L, sum_squares = 0.0L;
    printf("lock=%s N=%d counts=", argv[1], n);
    for (int tid = 0; tid < n; tid++) {
        printf("%s%" PRIu64, tid == 0 ? "" : ",", counts[tid]);
        if (counts[tid] < min)
            min = counts[tid];
        if (counts[tid] > max)
            max = counts[tid];
        sum += counts[tid];
        sum_squares += (long double)counts[tid] * counts[tid];
    }

    double max_min_ratio = min == 0 ? (max == 0 ? 0.0 : __builtin_huge_val())
                                    : (double)max / (double)min;
    double jain = sum_squares == 0.0L
                                        ? 0.0
                                        : (double)(sum * sum / ((long double)n * sum_squares));
    printf(" max_min_ratio=%.6f jain=%.6f total=%" PRIu64 "\n",
                 max_min_ratio, jain, shared.total);

    pthread_barrier_destroy(&start);
    pthread_lock_destroy(&locks.pthread_mutex);
    free(threads);
    free(args);
    free(counts);
    return EXIT_SUCCESS;
}
