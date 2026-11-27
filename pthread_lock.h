#pragma once

#include <pthread.h>

typedef struct {
  pthread_mutex_t mutex;
} pthread_lock_t;

int pthread_lock_init(pthread_lock_t *lock);
int pthread_lock_destroy(pthread_lock_t *lock);
void pthread_lock_acquire(pthread_lock_t *lock);
void pthread_lock_release(pthread_lock_t *lock);