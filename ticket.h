#pragma once

#include <stdatomic.h>

typedef struct {
  atomic_uint next_ticket;
  atomic_uint now_serving;
} ticket_lock_t;

void ticket_lock(ticket_lock_t *lock);
void ticket_unlock(ticket_lock_t *lock);