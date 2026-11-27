#define _GNU_SOURCE

#include "log.h"
#include "peterson.h"
#include "pthread_lock.h"
#include "tas.h"
#include "ticket.h"
#include "ttas.h"
#include "ttas_backoff.h"
#include <bits/time.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const int C = 64;

static int calculate_w(double F) {
  if (F == 0.5) {
    return 1;
  }
  if (F == 0.1) {
    return 8;
  }
  fprintf(stderr, "F must be 0.5 or 0.1\n");
  return -1;
}

int W = 1;

shared_t S;
peterson_plain_lock_t plain_lock;
peterson_volatile_lock_t volatile_lock;
peterson_fixed_lock_t fixed_lock;
tas_lock_t tas_state = {.flag = ATOMIC_FLAG_INIT};
ttas_lock_t ttas_state;
ttas_backoff_lock_t ttas_backoff_state;
ticket_lock_t ticket_state;
pthread_lock_t mutex_state;
pthread_barrier_t start_barrier;

static void *(*selected_worker)(void *);

const int TOTAL_ITERS = 10000000;

struct timespec total_start, total_end;
double shared_ns_elapsed;
double private_ns_elapsed;
static volatile uint64_t measurement_sink;

static long diff_ns(struct timespec start, struct timespec end) {
  return (end.tv_sec - start.tv_sec) * 1000000000L +
         (end.tv_nsec - start.tv_nsec);
}

typedef struct {
  size_t t;
  int n;
} generate_hist_arg_t;

static double measure_private_ns(int W) {
  const uint64_t iters = 2000000;
  uint64_t result = 0;
  struct timespec start, end;

  clock_gettime(CLOCK_MONOTONIC, &start);
  for (uint64_t i = 0; i < iters; i++) {
    result ^= private_work(i, W);
  }
  clock_gettime(CLOCK_MONOTONIC, &end);

  measurement_sink ^= result;
  return (double)diff_ns(start, end) / (double)iters;
}

static double measure_shared_ns(int C) {
  const uint64_t iters = 2000000;
  shared_t calibration = {0};
  struct timespec start, end;

  clock_gettime(CLOCK_MONOTONIC, &start);
  for (uint64_t i = 0; i < iters; i++) {
    shared_work(&calibration, i * 0x9E3779B97F4A7C15ULL, C);
  }
  clock_gettime(CLOCK_MONOTONIC, &end);

  measurement_sink = calibration.total ^ calibration.max_score;
  return (double)diff_ns(start, end) / (double)iters;
}

void *generate_hist_no_lock(void *arguments) {
  generate_hist_arg_t *args = (generate_hist_arg_t *)arguments;
  size_t t = args->t;

  pthread_barrier_wait(&start_barrier);
  for (uint64_t i = t; i < TOTAL_ITERS; i += args->n) {
    uint64_t h = private_work(i, W);

    shared_work(&S, h, C);
  }

  return NULL;
}

static inline void acquire_peterson_plain(size_t tid) {
  peterson_plain_lock(&plain_lock, (int)tid);
}
static inline void release_peterson_plain(size_t tid) {
  peterson_plain_unlock(&plain_lock, (int)tid);
}
static inline void acquire_peterson_volatile(size_t tid) {
  peterson_volatile_lock(&volatile_lock, (int)tid);
}
static inline void release_peterson_volatile(size_t tid) {
  peterson_volatile_unlock(&volatile_lock, (int)tid);
}
static inline void acquire_peterson_fixed(size_t tid) {
  peterson_fixed_lock(&fixed_lock, (int)tid);
}
static inline void release_peterson_fixed(size_t tid) {
  peterson_fixed_unlock(&fixed_lock, (int)tid);
}
static inline void acquire_tas(size_t tid) {
  (void)tid;
  tas_lock(&tas_state);
}
static inline void release_tas(size_t tid) {
  (void)tid;
  tas_unlock(&tas_state);
}
static inline void acquire_ttas(size_t tid) {
  (void)tid;
  ttas_lock(&ttas_state);
}
static inline void release_ttas(size_t tid) {
  (void)tid;
  ttas_unlock(&ttas_state);
}
static inline void acquire_ttas_backoff(size_t tid) {
  (void)tid;
  ttas_backoff_lock(&ttas_backoff_state);
}
static inline void release_ttas_backoff(size_t tid) {
  (void)tid;
  ttas_backoff_unlock(&ttas_backoff_state);
}
static inline void acquire_ticket(size_t tid) {
  (void)tid;
  ticket_lock(&ticket_state);
}
static inline void release_ticket(size_t tid) {
  (void)tid;
  ticket_unlock(&ticket_state);
}
static inline void acquire_mutex(size_t tid) {
  (void)tid;
  pthread_lock_acquire(&mutex_state);
}
static inline void release_mutex(size_t tid) {
  (void)tid;
  pthread_lock_release(&mutex_state);
}

#define DEFINE_LOCKED_WORKER(name, acquire, release)                         \
  static void *name(void *arguments) {                                       \
    generate_hist_arg_t *args = (generate_hist_arg_t *)arguments;            \
    size_t t = args->t;                                                       \
    pthread_barrier_wait(&start_barrier);                                    \
    for (uint64_t i = t; i < TOTAL_ITERS; i += args->n) {                     \
      uint64_t h = private_work(i, W);                                        \
      acquire(t);                                                             \
      shared_work(&S, h, C);                                                  \
      release(t);                                                             \
    }                                                                         \
    return NULL;                                                              \
  }

DEFINE_LOCKED_WORKER(generate_hist_peterson_plain, acquire_peterson_plain,
                     release_peterson_plain)
DEFINE_LOCKED_WORKER(generate_hist_peterson_volatile, acquire_peterson_volatile,
                     release_peterson_volatile)
DEFINE_LOCKED_WORKER(generate_hist_peterson_fixed, acquire_peterson_fixed,
                     release_peterson_fixed)
DEFINE_LOCKED_WORKER(generate_hist_tas, acquire_tas, release_tas)
DEFINE_LOCKED_WORKER(generate_hist_ttas, acquire_ttas, release_ttas)
DEFINE_LOCKED_WORKER(generate_hist_ttas_backoff, acquire_ttas_backoff,
                     release_ttas_backoff)
DEFINE_LOCKED_WORKER(generate_hist_ticket, acquire_ticket, release_ticket)
DEFINE_LOCKED_WORKER(generate_hist_mutex, acquire_mutex, release_mutex)

static int select_lock(const char *name) {
  if (strcmp(name, "no_lock") == 0) {
    selected_worker = generate_hist_no_lock;
    return 0;
  }
  if (strcmp(name, "peterson_plain") == 0) {
    selected_worker = generate_hist_peterson_plain;
  } else if (strcmp(name, "peterson_volatile") == 0) {
    selected_worker = generate_hist_peterson_volatile;
  } else if (strcmp(name, "peterson_fixed") == 0) {
    selected_worker = generate_hist_peterson_fixed;
  } else if (strcmp(name, "tas") == 0) {
    selected_worker = generate_hist_tas;
  } else if (strcmp(name, "ttas") == 0) {
    selected_worker = generate_hist_ttas;
  } else if (strcmp(name, "ttas_backoff") == 0) {
    selected_worker = generate_hist_ttas_backoff;
  } else if (strcmp(name, "ticket") == 0) {
    selected_worker = generate_hist_ticket;
  } else if (strcmp(name, "pthread_mutex") == 0) {
    selected_worker = generate_hist_mutex;
    return pthread_lock_init(&mutex_state);
  } else {
    return -1;
  }
  return 0;
}

void generate_hist_serial() {
  for (uint64_t i = 0; i < TOTAL_ITERS; i++) {
    uint64_t h = private_work(i, W);
    shared_work(&S, h, C);
  }
}

int main(int argc, char **argv) {
  int N = 16;
  double F = 0.5;

  if (argc > 1) {
    char *end = NULL;
    N = (int)strtol(argv[1], &end, 10);
    if (argv[1][0] == '\0' || *end != '\0' || N <= 0) {
      fprintf(stderr, "usage: %s N [F] [LOCK]\n", argv[0]);
      return EXIT_FAILURE;
    }
  }

  if (argc > 2) {
    char *end = NULL;
    F = strtod(argv[2], &end);
    if (argv[2][0] == '\0' || *end != '\0') {
      fprintf(stderr, "usage: %s N [F] [LOCK]\n", argv[0]);
      return EXIT_FAILURE;
    }
  }

  const char *lock_name = argc > 3 ? argv[3] : "no_lock";
  if (select_lock(lock_name) != 0) {
    fprintf(stderr, "LOCK must be no_lock, peterson_plain, peterson_volatile, "
                    "peterson_fixed, tas, ttas, ttas_backoff, ticket, or "
                    "pthread_mutex (and mutex initialization must succeed): "
                    "%s\n",
            lock_name);
    return EXIT_FAILURE;
  }
  if (strstr(lock_name, "peterson") != NULL && N != 2) {
    fprintf(stderr, "%s requires N=2\n", lock_name);
    return EXIT_FAILURE;
  }

  W = calculate_w(F);
  if (W < 0) {
    fprintf(stderr, "usage: %s N [F] (F=0.5 or F=0.1)\n", argv[0]);
    return EXIT_FAILURE;
  }

  private_ns_elapsed = measure_private_ns(W);
  shared_ns_elapsed = measure_shared_ns(C);

  S = (shared_t){0};
  plain_lock = (peterson_plain_lock_t){0};
  volatile_lock = (peterson_volatile_lock_t){0};
  fixed_lock = (peterson_fixed_lock_t){0};
  atomic_store_explicit(&ttas_state.locked, 0, memory_order_relaxed);
  atomic_store_explicit(&ttas_backoff_state.locked, 0, memory_order_relaxed);
  atomic_store_explicit(&ticket_state.next_ticket, 0, memory_order_relaxed);
  atomic_store_explicit(&ticket_state.now_serving, 0, memory_order_relaxed);

  if (pthread_barrier_init(&start_barrier, NULL, (unsigned)(N + 1)) != 0) {
    perror("pthread_barrier_init");
    return EXIT_FAILURE;
  }

  pthread_t threads[N];
  generate_hist_arg_t args[N];

  for (size_t i = 0; i < (size_t)N; i++) {
    args[i].t = i;
    args[i].n = N;
    if (pthread_create(&threads[i], NULL, selected_worker, &args[i]) != 0) {
      perror("pthread_create");
      return EXIT_FAILURE;
    }
  }

  pthread_barrier_wait(&start_barrier);
  clock_gettime(CLOCK_MONOTONIC, &total_start);

  for (int i = 0; i < N; i++) {
    pthread_join(threads[i], NULL);
  }

  clock_gettime(CLOCK_MONOTONIC, &total_end);
  pthread_barrier_destroy(&start_barrier);
  if (strcmp(lock_name, "pthread_mutex") == 0)
    pthread_lock_destroy(&mutex_state);

  printf("parallel total = %" PRIu64 "\n", S.total);
  printf("parallel max_score = %" PRIu64 "\n", S.max_score);

  long total_ns_elapsed = diff_ns(total_start, total_end);
  printf("Total time (parallel): %ld ns (%.3f ms)\n", total_ns_elapsed,
         total_ns_elapsed / 1e6);
  printf("RESULT parallel_ns=%ld total=%" PRIu64 " max_score=%" PRIu64 " hist=",
         total_ns_elapsed, S.total, S.max_score);
  for (int i = 0; i < NBUCKETS; i++) {
    printf("%s%" PRIu64, i == 0 ? "" : ",", S.hist[i]);
  }
  printf("\n");

  clock_gettime(CLOCK_MONOTONIC, &total_start);

  // reset shared S
  S = (shared_t){0};

  generate_hist_serial();

  clock_gettime(CLOCK_MONOTONIC, &total_end);

  printf("serial total = %" PRIu64 "\n", S.total);
  printf("serial max_score = %" PRIu64 "\n", S.max_score);

  printf("SERIAL_RESULT total=%" PRIu64 " max_score=%" PRIu64 " hist=", S.total,
         S.max_score);
  for (int i = 0; i < NBUCKETS; i++) {
    printf("%s%" PRIu64, i == 0 ? "" : ",", S.hist[i]);
  }
  printf("\n");

  total_ns_elapsed = diff_ns(total_start, total_end);
  printf("Total time (serial): %ld ns (%.3f ms)\n", total_ns_elapsed,
         total_ns_elapsed / 1e6);

  printf("Private time (T_W): %.3f ns per private_work(W)\n",
         private_ns_elapsed);
  printf("Shared time (T_C): %.3f ns per shared_work(C)\n", shared_ns_elapsed);
  double measured_F =
      shared_ns_elapsed / (private_ns_elapsed + shared_ns_elapsed);
  printf("Measured F: %.6f (target F: %.1f, W: %d, C: %d)\n", measured_F, F, W,
         C);
}
