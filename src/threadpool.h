#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <stddef.h>

typedef struct thread_pool thread_pool_t;

/**
 * Create a thread pool with a specified number of threads.
 */
thread_pool_t *tp_create(int num_threads);

/**
 * Add a work item to the pool.
 * function: The function to execute.
 * arg: The argument to pass to the function.
 */
void tp_add_work(thread_pool_t *pool, void (*function)(void *), void *arg);

/**
 * Destroy the thread pool.
 * Waits for all current tasks to finish (graceful shutdown not fully implemented for simplicity, 
 * but will join threads).
 */
void tp_destroy(thread_pool_t *pool);

#endif // THREADPOOL_H
