#include "ttas.h"

#ifdef USE_PAUSE
#include <immintrin.h>
#define SPIN_HINT() _mm_pause()
#else
#define SPIN_HINT() ((void)0)
#endif

void ttas_lock(ttas_lock_t *lock) {
  for (;;) {
    while (atomic_load_explicit(&lock->locked, memory_order_relaxed))
      SPIN_HINT();
    if (!atomic_exchange_explicit(&lock->locked, 1, memory_order_acquire))
      return;
    SPIN_HINT();
  }
}

void ttas_unlock(ttas_lock_t *lock) {
  atomic_store_explicit(&lock->locked, 0, memory_order_release);
}