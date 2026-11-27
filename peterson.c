#include "peterson.h"
#include <stdbool.h>

void peterson_plain_lock(peterson_plain_lock_t *lock, int me) {
  int other = 1 - me;
  lock->occupied[me] = true;
  lock->last = me;
  while (lock->occupied[other] == true && lock->last == me)
    YIELD;
}

void peterson_plain_unlock(peterson_plain_lock_t *lock, int me) {
  lock->occupied[me] = false;
}

void peterson_volatile_lock(peterson_volatile_lock_t *lock, int me) {
  int other = 1 - me;
  lock->occupied[me] = true;
  lock->last = me;
  while (lock->occupied[other] == true && lock->last == me)
    YIELD;
}

void peterson_volatile_unlock(peterson_volatile_lock_t *lock, int me) {
  lock->occupied[me] = false;
}

void peterson_fixed_lock(peterson_fixed_lock_t *lock, int me) {
  int other = 1 - me;
  atomic_store_explicit(&lock->occupied[me], true, memory_order_seq_cst);
  atomic_store_explicit(&lock->last, me, memory_order_seq_cst);
  while (atomic_load_explicit(&lock->occupied[other], memory_order_seq_cst) &&
         atomic_load_explicit(&lock->last, memory_order_seq_cst) == me)
    YIELD;
}

void peterson_fixed_unlock(peterson_fixed_lock_t *lock, int me) {
  atomic_store_explicit(&lock->occupied[me], false, memory_order_seq_cst);
}