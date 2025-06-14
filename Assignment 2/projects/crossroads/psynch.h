/**
 * NOTE: This file has been updated to support priority
 */

#ifndef __PROJECTS_PROJECT2_PSYNCH_H__
#define __PROJECTS_PROJECT2_PSYNCH_H__

#include <list.h>
#include <stdbool.h>
#include <debug.h>

/* A counting, priority semaphore. */
struct priority_semaphore {
    unsigned value; /* Current value. */
    struct list waiters; /* List of waiting threads. */
};

void psema_init(struct priority_semaphore *, unsigned value);
void psema_down(struct priority_semaphore *);
bool psema_try_down(struct priority_semaphore *);
void psema_up(struct priority_semaphore *);


/* Lock. */
struct priority_lock {
    struct thread *holder; /* Thread holding lock (for debugging). */
    struct priority_semaphore semaphore; /* Binary priority_semaphore controlling access. */
};

void plock_init(struct priority_lock *);
void plock_acquire(struct priority_lock *);
bool plock_try_acquire(struct priority_lock *);
void plock_release(struct priority_lock *);
bool plock_held_by_current_thread(const struct priority_lock *);

/* Condition variable. */
struct priority_condition {
    struct list waiters; /* List of waiting threads. */
};

void pcond_init(struct priority_condition *);
void pcond_wait(struct priority_condition *, struct priority_lock *);
void pcond_signal(struct priority_condition *, struct priority_lock *);
void pcond_broadcast(struct priority_condition *, struct priority_lock *);

#ifndef barrier
#define barrier() asm volatile("" : : : "memory")
#endif

#endif /* __PROJECTS_PROJECT2_PSYNCH_H__ */
