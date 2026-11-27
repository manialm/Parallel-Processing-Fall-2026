#include "log.h"
#include <bits/time.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

const int C = 64;
const int W = 1;

// number of threads
const int N = 16;

shared_t S;

const int TOTAL_ITERS = 100000;

struct timespec total_start, total_end;
struct timespec shared_start, shared_end;
long shared_ns_elapsed;

static long diff_ns(struct timespec start, struct timespec end) {
  return (end.tv_sec - start.tv_sec) * 1000000000L +
         (end.tv_nsec - start.tv_nsec);
}

typedef struct {
  size_t t;
} generate_hist_arg_t;

void *generate_hist_parallel(void *arguments) {
  generate_hist_arg_t *args = (generate_hist_arg_t *)arguments;
  size_t t = args->t;

  for (uint64_t i = t; i < TOTAL_ITERS; i += N) {

    uint64_t h = private_work(i, W);

    shared_work(&S, h, C);
  }

  return NULL;
}

void generate_hist_serial() {
  for (uint64_t i = 0; i < TOTAL_ITERS; i++) {
    uint64_t h = private_work(i, W);
    shared_work(&S, h, C);
  }
}

int main() {
  pthread_t threads[N];
  generate_hist_arg_t args[N];

  for (size_t i = 0; i < N; i++) {
    args[i].t = i;
    if (pthread_create(&threads[i], NULL, generate_hist_parallel, &args[i]) !=
        0) {
      perror("pthread_create");
      return EXIT_FAILURE;
    }
  }

  clock_gettime(CLOCK_MONOTONIC, &total_start);

  for (int i = 0; i < N; i++) {
    pthread_join(threads[i], NULL);
  }

  clock_gettime(CLOCK_MONOTONIC, &total_end);


  printf("parallel histogram:\n");
  for (int i = 0; i < NBUCKETS; i++) {
    printf("hist[%d] = %lu\n", i, S.hist[i]);
  }
  printf("total = %lu\n", S.total);

  long total_ns_elapsed = diff_ns(total_start, total_end);
  printf("Total time (parallel): %ld ns (%.3f ms)\n", total_ns_elapsed,
         total_ns_elapsed / 1e6);

  clock_gettime(CLOCK_MONOTONIC, &total_start);

  // reset shared S
  S = (shared_t){0};

  generate_hist_serial();

  clock_gettime(CLOCK_MONOTONIC, &total_end);

  printf("serial histogram:\n");
  for (int i = 0; i < NBUCKETS; i++) {
    printf("hist[%d] = %lu\n", i, S.hist[i]);
  }
  printf("total = %lu\n", S.total);

  total_ns_elapsed = diff_ns(total_start, total_end);
  printf("Total time: %ld ns (%.3f ms)\n", total_ns_elapsed,
         total_ns_elapsed / 1e6);

  printf("Shared time (T_C): %ld ns (%.3f ms)\n", shared_ns_elapsed,
         shared_ns_elapsed / 1e6);

  double F = (double)(shared_ns_elapsed) / total_ns_elapsed;
  printf("F: %lf\n", F);
}
