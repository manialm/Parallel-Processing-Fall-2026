#pragma once
#include <stdint.h>

#define NBUCKETS 64

typedef struct {
  volatile uint64_t hist[NBUCKETS]; // shared histogram: 512 bytes = 8 cache lines
  volatile uint64_t total;          // number of records processed
  volatile uint64_t max_score;      // largest record score seen
} shared_t;

uint64_t private_work(uint64_t i, int W);

void shared_work(shared_t *S, uint64_t h, int C);
