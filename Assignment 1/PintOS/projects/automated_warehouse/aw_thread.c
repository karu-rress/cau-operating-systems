#include "projects/automated_warehouse/aw_thread.h"

//
// You need to read carefully threads/synch.h and threads/synch.c
//
// In the code, a fucntion named "sema_down" implements blocking thread and
// makes list of blocking thread
//
// And a function named "sema_up" implements unblocing thread using blocking list
//
// You must implement blocking list using "blocking_threads" in this code.
// Then you can also implement unblocking thread.
//

struct list blocked_threads;

/**
 * A function initializing the list of blocked threads
 * It must be called by the main thread before any other thread is created
 */
void init_blocked_threads() {
    list_init(&blocked_threads);
}

/**
 * A function unblocking all blocked threads in "blocked_threads"
 * It must be called by robot threads
 */
void block_thread() {
    // disable interrupts and save the old level
    enum intr_level old_level = intr_disable();

    // add the current thread to the blocked_threads list
    list_push_back(&blocked_threads, &thread_current()->allelem); // TODO: allelem or elem...
    thread_block();

    // re-enable interrupts
    intr_set_level(old_level);
}

/**
 * A function unblocking all blocked threads in "blocked_threads"
 * It must be called by central control thread
 */
void unblock_threads() {
    // disable interrupts and save the old level
    enum intr_level old_level = intr_disable();

    // unblock all threads in the blocked_threads list
    while (!list_empty(&blocked_threads)) {
        struct thread *t = list_entry(list_pop_front(&blocked_threads), struct thread, allelem);
        thread_unblock(t);
    }

    // re-enable interrupts
    intr_set_level(old_level);
}