#include "tas.h"

#ifdef USE_PAUSE
#include <immintrin.h>
#define SPIN_HINT() _mm_pause()
#else
#define SPIN_HINT() ((void)0)
#endif

void tas_lock(tas_lock_t *lock) {
  while (atomic_flag_test_and_set_explicit(&lock->flag, memory_order_acquire))
    SPIN_HINT();
}

void tas_unlock(tas_lock_t *lock) {
  atomic_flag_clear_explicit(&lock->flag, memory_order_release);
}