#include "log.h"
#include <bits/time.h>
#include <stdio.h>
#include <time.h>

const int C = 64;
const int TOTAL_ITERS = 128;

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

  long ns_elapsed = tp_end.tv_nsec - tp_start.tv_nsec;
  printf("Total time: %ld\n", ns_elapsed);
}
