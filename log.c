#include "log.h"
// Deterministic random generator (use this instead of rand())
static inline uint64_t splitmix64(uint64_t *s) {
  uint64_t z = (*s += 0x9E3779B97F4A7C15ULL);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}

// PARALLEL PART: build record number i (64 bytes) and hash it W times.
// Touches only local variables, so it needs no lock.
uint64_t private_work(uint64_t i, int W) {
  uint64_t rec[8], seed = i;
  for (int j = 0; j < 8; j++)
    rec[j] = splitmix64(&seed);
  const uint8_t *p = (const uint8_t *)rec;
  uint64_t h = 1469598103934665603ULL;
  for (int r = 0; r < W; r++)
    for (int j = 0; j < 64; j++) {
      h ^= p[j];
      h *= 1099511628211ULL;
    }
  return h; // the "score" of this record
}

// SERIAL PART: add the record's score into the shared table.
// Must run under the lock in the parallel versions.
void shared_work(shared_t *S, uint64_t h, int C) {
  uint64_t x = h;
  for (int k = 0; k < C; k++) { // C updates to the shared histogram
    x = x * 6364136223846793005ULL + 1442695040888963407ULL;
    S->hist[x >> 58]++; // top 6 bits choose one of 64 buckets
  }
  S->total++;
  if (h > S->max_score)
    S->max_score = h;
}
