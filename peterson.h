#pragma once

#include <stdbool.h>
#include <immintrin.h>
#include <stdatomic.h>

#define YIELD _mm_pause()

typedef struct {
  bool occupied[2];
  int last;
} peterson_plain_lock_t;

typedef struct {
  volatile bool occupied[2];
  volatile int last;
} peterson_volatile_lock_t;

typedef struct {
  atomic_bool occupied[2];
  atomic_int last;
} peterson_fixed_lock_t;

void peterson_plain_lock(peterson_plain_lock_t *lock, int me);
void peterson_plain_unlock(peterson_plain_lock_t *lock, int me);
void peterson_volatile_lock(peterson_volatile_lock_t *lock, int me);
void peterson_volatile_unlock(peterson_volatile_lock_t *lock, int me);
void peterson_fixed_lock(peterson_fixed_lock_t *lock, int me);
void peterson_fixed_unlock(peterson_fixed_lock_t *lock, int me);
