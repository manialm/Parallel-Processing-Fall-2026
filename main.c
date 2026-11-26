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

void time_private_work() {
  struct timespec private_start, private_end;
  const int N = 1000000;
  long ns = 0;
  for (int i = 0; i < N; i++) {
    clock_gettime(CLOCK_MONOTONIC, &private_start);
    volatile uint64_t h = private_work(i, 1);
    clock_gettime(CLOCK_MONOTONIC, &private_end);
    ns += diff_ns(private_start, private_end);
  }

  double a = (double)(ns) / N;
  printf("a: private_work(1) = %lf\n", a);
}

int main() {
  time_private_work();
  return 0;
  //
  // struct timespec total_start, total_end;
  // clock_gettime(CLOCK_MONOTONIC, &total_start);
  //
  // struct timespec shared_start, shared_end;
  // long shared_ns_elapsed = 0;
  //
  // shared_t S = {0};
  // const int W = 64;
  // for (uint64_t i = 0; i < TOTAL_ITERS; i++) {
  //
  //   uint64_t h = private_work(i, W);
  //
  //   clock_gettime(CLOCK_MONOTONIC, &shared_start);
  //   shared_work(&S, h, C);
  //   clock_gettime(CLOCK_MONOTONIC, &shared_end);
  //   shared_ns_elapsed += diff_ns(shared_start, shared_end);
  // }
  //
  // clock_gettime(CLOCK_MONOTONIC, &total_end);
  //
  // long total_ns_elapsed = diff_ns(total_start, total_end);
  // printf("Total time: %ld ns (%.3f ms)\n", total_ns_elapsed,
  //        total_ns_elapsed / 1e6);
  //
  // printf("Shared time (T_C): %ld ns (%.3f ms)\n", shared_ns_elapsed,
  //        shared_ns_elapsed / 1e6);
  //
  // double F = (double)(shared_ns_elapsed) / total_ns_elapsed;
  // printf("F: %lf\n", F);
}
