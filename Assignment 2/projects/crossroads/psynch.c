#include "projects/crossroads/psynch.h"

#include "threads/interrupt.h"
#include "threads/thread.h"
#include <stdio.h>
#include <string.h>

static bool thread_priority_less(const struct list_elem *a, const struct list_elem *b, void *aux UNUSED) {
    const struct thread *thread_a = list_entry(a, struct thread, elem);
    const struct thread *thread_b = list_entry(b, struct thread, elem);
    return thread_a->priority < thread_b->priority;
}

void psema_init(struct priority_semaphore *sema, unsigned value) {
    ASSERT(sema != NULL);

    sema->value = value;
    list_init(&sema->waiters);
}

void psema_down(struct priority_semaphore *sema) {
    enum intr_level old_level;

    ASSERT(sema != NULL);
    ASSERT(!intr_context());

    old_level = intr_disable();
    while (sema->value == 0) {
        // Insert the current thread into the waiters list in priority order
        list_insert_ordered(&sema->waiters, &thread_current()->elem,
            thread_priority_less, NULL);
        // Original code:
        // list_push_back(&sema->waiters, &thread_current()->elem);
        thread_block();
    }
    sema->value--;
    intr_set_level(old_level);
}

bool psema_try_down(struct priority_semaphore *sema) {
    enum intr_level old_level;
    bool success;

    ASSERT(sema != NULL);

    old_level = intr_disable();
    if (sema->value > 0) {
        sema->value--;
        success = true;
    }
    else
        success = false;
    intr_set_level(old_level);

    return success;
}

void psema_up(struct priority_semaphore *sema) {
    enum intr_level old_level;

    ASSERT(sema != NULL);

    old_level = intr_disable();
    if (!list_empty(&sema->waiters)) {
        thread_unblock(list_entry(list_pop_front(&sema->waiters),
            struct thread, elem));
    }
    sema->value++;
    intr_set_level(old_level);
}

void plock_init(struct priority_lock *lock) {
    ASSERT(lock != NULL);

    lock->holder = NULL;
    psema_init(&lock->semaphore, 1);
}

void plock_acquire(struct priority_lock *lock) {
    ASSERT(lock != NULL);
    ASSERT(!intr_context());
    ASSERT(!plock_held_by_current_thread(lock));

    psema_down(&lock->semaphore);
    lock->holder = thread_current();
}

bool plock_try_acquire(struct priority_lock *lock) {
    bool success;

    ASSERT(lock != NULL);
    ASSERT(!plock_held_by_current_thread(lock));

    success = psema_try_down(&lock->semaphore);
    if (success)
        lock->holder = thread_current();
    return success;
}

void plock_release(struct priority_lock *lock) {
    ASSERT(lock != NULL);
    ASSERT(plock_held_by_current_thread(lock));

    lock->holder = NULL;
    psema_up(&lock->semaphore);
}

bool plock_held_by_current_thread(const struct priority_lock *lock) {
    ASSERT(lock != NULL);

    return lock->holder == thread_current();
}

/* One semaphore in a list. */
struct priority_semaphore_elem {
    struct list_elem elem; /* List element. */
    struct priority_semaphore semaphore; /* This semaphore. */
};

static bool psema_elem_priority_less(const struct list_elem *a,
    const struct list_elem *b, void *aux UNUSED) {
    struct priority_semaphore_elem *sa = list_entry(a, struct priority_semaphore_elem, elem);
    struct priority_semaphore_elem *sb = list_entry(b, struct priority_semaphore_elem, elem);

    struct thread *ta = list_entry(list_front(&sa->semaphore.waiters),
        struct thread, elem);
    struct thread *tb = list_entry(list_front(&sb->semaphore.waiters),
        struct thread, elem);

    return ta->priority < tb->priority;
}

void pcond_init(struct priority_condition *cond) {
    ASSERT(cond != NULL);

    list_init(&cond->waiters);
}

void pcond_wait(struct priority_condition *cond, struct priority_lock *lock) {
    struct priority_semaphore_elem waiter;

    ASSERT(cond != NULL);
    ASSERT(lock != NULL);
    ASSERT(!intr_context());
    ASSERT(plock_held_by_current_thread(lock));

    psema_init(&waiter.semaphore, 0);
    list_push_back(&cond->waiters, &waiter.elem);
    plock_release(lock);
    psema_down(&waiter.semaphore);
    plock_acquire(lock);
}

void pcond_signal(struct priority_condition *cond, struct priority_lock *lock UNUSED) {
    ASSERT(cond != NULL);
    ASSERT(lock != NULL);
    ASSERT(!intr_context());
    ASSERT(plock_held_by_current_thread(lock));

    if (!list_empty(&cond->waiters)) {
        // Sort the waiters by priority before signaling
        list_sort(&cond->waiters, psema_elem_priority_less, NULL);

        psema_up(&list_entry(list_pop_front(&cond->waiters),
            struct priority_semaphore_elem, elem)
                ->semaphore);
    }
}

void pcond_broadcast(struct priority_condition *cond, struct priority_lock *lock) {
    ASSERT(cond != NULL);
    ASSERT(lock != NULL);

    while (!list_empty(&cond->waiters))
        pcond_signal(cond, lock);
}
