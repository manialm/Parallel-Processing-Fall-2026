#pragma once

#include <stdatomic.h>

typedef struct {
  atomic_int locked;
} ttas_backoff_lock_t;

void ttas_backoff_lock(ttas_backoff_lock_t *lock);
void ttas_backoff_unlock(ttas_backoff_lock_t *lock);