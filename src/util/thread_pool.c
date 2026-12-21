#include "thread_pool.h"

#include "../data_structures/queue.h"
#include <stdio.h>
#include <stdlib.h>
#include "../util/log.h"

void *thread_pool_thread_main(void *arg) {
    struct thread_pool *pool = (struct thread_pool *)arg;
    struct priority_queue *tasks = &pool->tasks;
    struct mutex *tasks_lock = &pool->tasks_lock;
    struct condition *task_available = &pool->task_available;
    bool *stop = &pool->stop;

    // Add destroy flag
    while (true) {
        mutex_lock(tasks_lock);

        while (priority_queue_is_empty(tasks) && !*stop) {
            condition_wait(task_available, tasks_lock);
        }

        if (*stop) {
            mutex_unlock(tasks_lock);
            break;
        }

        struct thread_pool_task *task = priority_queue_pop(tasks);
        mutex_unlock(tasks_lock);

        // Execute the task
        task->function(task->argument);
        free(task->argument);
        free(task);
    }

    return NULL;
}

void thread_pool_init(struct thread_pool *pool, unsigned int count) {
    pool->thread_count = count;
    priority_queue_init(&pool->tasks);
    mutex_init(&pool->tasks_lock);
    condition_init(&pool->task_available);
    pool->stop = false;

    pool->threads = malloc(sizeof(struct mutex) * count);

    for (unsigned int i = 0; i < count; i++) {
        thread_create(&pool->threads[i], thread_pool_thread_main, pool);
    }
}

void thread_pool_destroy(struct thread_pool *pool) {
    mutex_lock(&pool->tasks_lock);
    pool->stop = true;
    condition_broadcast(&pool->task_available);
    mutex_unlock(&pool->tasks_lock);

    for (unsigned int i = 0; i < pool->thread_count; i++) {
        thread_join(&pool->threads[i]);
    }

    free(pool->threads);

    condition_destroy(&pool->task_available);
    mutex_destroy(&pool->tasks_lock);

    struct thread_pool_task *task = priority_queue_pop(&pool->tasks);

    while (task) {
        free(task->argument);
        free(task);
        task = priority_queue_pop(&pool->tasks);
    }

    priority_queue_destroy(&pool->tasks);
}

void thread_pool_schedule(struct thread_pool *pool,
                          thread_pool_task_function function, void *argument,
                          float priority) {
    mutex_lock(&pool->tasks_lock);

    struct thread_pool_task *task = malloc(sizeof(struct thread_pool_task));
    task->function = function;
    task->argument = argument;

    priority_queue_push(&pool->tasks, task, priority);
    mutex_unlock(&pool->tasks_lock);

    condition_signal(&pool->task_available);
}
