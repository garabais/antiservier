#include "threadpool.h"
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>

typedef struct job {
    void (*function)(void *);
    void *arg;
    struct job *next;
} job_t;

struct thread_pool {
    pthread_mutex_t lock;
    pthread_cond_t notify;
    pthread_t *threads;
    job_t *job_queue;
    int num_threads;
    int shutdown;
};

static void *worker_thread(void *arg) {
    thread_pool_t *pool = (thread_pool_t *)arg;

    while (1) {
        pthread_mutex_lock(&pool->lock);

        while (pool->job_queue == NULL && !pool->shutdown) {
            pthread_cond_wait(&pool->notify, &pool->lock);
        }

        if (pool->shutdown && pool->job_queue == NULL) {
            pthread_mutex_unlock(&pool->lock);
            break;
        }

        job_t *job = pool->job_queue;
        if (job) {
            pool->job_queue = job->next;
        }

        pthread_mutex_unlock(&pool->lock);

        if (job) {
            job->function(job->arg);
            free(job);
        }
    }

    return NULL;
}

thread_pool_t *tp_create(int num_threads) {
    if (num_threads <= 0) return NULL;

    thread_pool_t *pool = (thread_pool_t *)malloc(sizeof(thread_pool_t));
    if (!pool) return NULL;

    pool->num_threads = num_threads;
    pool->shutdown = 0;
    pool->job_queue = NULL;
    
    if (pthread_mutex_init(&pool->lock, NULL) != 0) {
        free(pool);
        return NULL;
    }
    if (pthread_cond_init(&pool->notify, NULL) != 0) {
        pthread_mutex_destroy(&pool->lock);
        free(pool);
        return NULL;
    }

    pool->threads = (pthread_t *)malloc(sizeof(pthread_t) * num_threads);
    if (!pool->threads) {
        pthread_mutex_destroy(&pool->lock);
        pthread_cond_destroy(&pool->notify);
        free(pool);
        return NULL;
    }

    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&pool->threads[i], NULL, worker_thread, pool) != 0) {
            tp_destroy(pool); // Cleanup partial
            return NULL;
        }
    }

    return pool;
}

void tp_add_work(thread_pool_t *pool, void (*function)(void *), void *arg) {
    if (!pool) return;

    job_t *job = (job_t *)malloc(sizeof(job_t));
    if (!job) return;

    job->function = function;
    job->arg = arg;
    job->next = NULL;

    pthread_mutex_lock(&pool->lock);
    
    if (pool->job_queue == NULL) {
        pool->job_queue = job;
    } else {
        job_t *current = pool->job_queue;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = job;
    }

    pthread_cond_signal(&pool->notify);
    pthread_mutex_unlock(&pool->lock);
}

void tp_destroy(thread_pool_t *pool) {
    if (!pool) return;

    pthread_mutex_lock(&pool->lock);
    pool->shutdown = 1;
    pthread_cond_broadcast(&pool->notify);
    pthread_mutex_unlock(&pool->lock);

    for (int i = 0; i < pool->num_threads; i++) {
        pthread_join(pool->threads[i], NULL);
    }

    free(pool->threads);

    // Cleanup remaining jobs
    while (pool->job_queue) {
        job_t *next = pool->job_queue->next;
        free(pool->job_queue);
        pool->job_queue = next;
    }

    pthread_mutex_destroy(&pool->lock);
    pthread_cond_destroy(&pool->notify);
    free(pool);
}
