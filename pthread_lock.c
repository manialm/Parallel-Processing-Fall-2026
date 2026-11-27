#include "pthread_lock.h"

int pthread_lock_init(pthread_lock_t *lock) {
  return pthread_mutex_init(&lock->mutex, NULL);
}

int pthread_lock_destroy(pthread_lock_t *lock) {
  return pthread_mutex_destroy(&lock->mutex);
}

void pthread_lock_acquire(pthread_lock_t *lock) {
  pthread_mutex_lock(&lock->mutex);
}

void pthread_lock_release(pthread_lock_t *lock) {
  pthread_mutex_unlock(&lock->mutex);
}