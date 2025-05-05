#include "projects/automated_warehouse/aw_thread.h"

/**
 * @brief A list of blocked threads
 */
struct list blocked_threads;

// A function initializing the list of blocked threads.
void init_blocked_threads(void) {
    list_init(&blocked_threads);
}

// A function unblocking all blocked threads in blocked_threads.
void block_thread(void) {
    // disable interrupts and save the old level
    enum intr_level old_level = intr_disable();

    // add the current thread to the blocked_threads list
    list_push_back(&blocked_threads, &thread_current()->elem);
    thread_block();

    // re-enable interrupts
    intr_set_level(old_level);
}

// A function unblocking all blocked threads in blocked_threads.
void unblock_threads(void) {
    // disable interrupts and save the old level
    enum intr_level old_level = intr_disable();

    // unblock all threads in the blocked_threads list
    while (!list_empty(&blocked_threads)) {
        struct list_elem *e = list_pop_front(&blocked_threads);
        struct thread *t = list_entry(e, struct thread, elem);
        thread_unblock(t);
    }
    
    // re-enable interrupts
    intr_set_level(old_level);
}