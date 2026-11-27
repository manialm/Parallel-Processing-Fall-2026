#include "ttas_backoff.h"

#ifdef USE_PAUSE
#include <immintrin.h>
#define SPIN_HINT() _mm_pause()
#else
#define SPIN_HINT() ((void)0)
#endif

void ttas_backoff_lock(ttas_backoff_lock_t *lock) {
  unsigned delay = 16;
  for (;;) {
    while (atomic_load_explicit(&lock->locked, memory_order_relaxed))
      SPIN_HINT();
    if (!atomic_exchange_explicit(&lock->locked, 1, memory_order_acquire))
      return;
    for (unsigned spin = 0; spin < delay; spin++)
      SPIN_HINT();
    if (delay < 1024)
      delay *= 2;
  }
}

void ttas_backoff_unlock(ttas_backoff_lock_t *lock) {
  atomic_store_explicit(&lock->locked, 0, memory_order_release);
}