#pragma once

#include <stdatomic.h>

typedef struct {
  atomic_int locked;
} ttas_lock_t;

void ttas_lock(ttas_lock_t *lock);
void ttas_unlock(ttas_lock_t *lock);