#include "ticket.h"

#ifdef USE_PAUSE
#include <immintrin.h>
#define SPIN_HINT() _mm_pause()
#else
#define SPIN_HINT() ((void)0)
#endif

void ticket_lock(ticket_lock_t *lock) {
  unsigned ticket = atomic_fetch_add_explicit(&lock->next_ticket, 1,
                                              memory_order_relaxed);
  while (atomic_load_explicit(&lock->now_serving, memory_order_acquire) != ticket)
    SPIN_HINT();
}

void ticket_unlock(ticket_lock_t *lock) {
  atomic_fetch_add_explicit(&lock->now_serving, 1, memory_order_release);
}