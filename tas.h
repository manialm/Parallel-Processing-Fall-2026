#pragma once

#include <stdatomic.h>

typedef struct {
  atomic_flag flag;
} tas_lock_t;

void tas_lock(tas_lock_t *lock);
void tas_unlock(tas_lock_t *lock);