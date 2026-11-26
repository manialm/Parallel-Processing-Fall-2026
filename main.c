#include "log.h"
#include <stdint.h>
#include <stdio.h>
#include <time.h>

const int C = 64;
const int TOTAL_ITERS = 1000000;

static long diff_ns(struct timespec start, struct timespec end) {
  return (end.tv_sec - start.tv_sec) * 1000000000L +
         (end.tv_nsec - start.tv_nsec);
}

int main() {
  struct timespec total_start, total_end;
  clock_gettime(CLOCK_MONOTONIC, &total_start);

  struct timespec shared_start, shared_end;
  long shared_ns_elapsed = 0;

  shared_t S = {0};
  const int W = 64;
  for (uint64_t i = 0; i < TOTAL_ITERS; i++) {

    uint64_t h = private_work(i, W);

    clock_gettime(CLOCK_MONOTONIC, &shared_start);
    shared_work(&S, h, C);
    clock_gettime(CLOCK_MONOTONIC, &shared_end);
    shared_ns_elapsed += diff_ns(shared_start, shared_end);
  }

  clock_gettime(CLOCK_MONOTONIC, &total_end);

  long total_ns_elapsed = diff_ns(total_start, total_end);
  printf("Total time: %ld ns (%.3f ms)\n", total_ns_elapsed,
         total_ns_elapsed / 1e6);

  printf("Shared time (T_C): %ld ns (%.3f ms)\n", shared_ns_elapsed,
         shared_ns_elapsed / 1e6);

  double F = (double)(shared_ns_elapsed) / total_ns_elapsed;
  printf("F: %lf\n", F);
}
