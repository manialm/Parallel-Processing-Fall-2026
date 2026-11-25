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
  struct timespec tp_start, tp_end;
  clock_gettime(CLOCK_MONOTONIC, &tp_start);

  shared_t S = {0};
  const int W = 64;
  for (uint64_t i = 0; i < TOTAL_ITERS; i++) {
    uint64_t h = private_work(i, W);
    shared_work(&S, h, C);
  }

  clock_gettime(CLOCK_MONOTONIC, &tp_end);

  long ns_elapsed = diff_ns(tp_start, tp_end);
  printf("Total time: %ld ns (%.3f ms)\n", ns_elapsed, ns_elapsed / 1e6);
}
