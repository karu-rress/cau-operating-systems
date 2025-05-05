#ifndef _PROJECTS_PROJECT1_AW_THREAD_H__
#define _PROJECTS_PROJECT1_AW_THREAD_H__

#include "threads/interrupt.h"
#include "threads/synch.h"
#include "threads/thread.h"

/**
 * @brief A list of blocked threads
 */
extern struct list blocked_threads;

/**
 * @brief A function initializing the list of blocked threads.
 * @note It must be called by the main thread
 * before any other thread is created
 */
void init_blocked_threads(void);

/**
 * @brief A function unblocking all blocked threads in ```blocked_threads```.
 * @note It must be called by robot threads
 */
void block_thread(void);

/**
 * @brief A function unblocking all blocked threads in ```blocked_threads```.
 * @note It must be called by central control thread
 */
void unblock_threads(void);

#endif