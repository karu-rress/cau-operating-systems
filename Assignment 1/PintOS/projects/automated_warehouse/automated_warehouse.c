#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "threads/init.h"
#include "threads/malloc.h"
#include "threads/synch.h"
#include "threads/thread.h"

#include "devices/timer.h"

#include "projects/automated_warehouse/automated_warehouse.h"
#include "projects/automated_warehouse/aw_manager.h"
#include "projects/automated_warehouse/aw_message.h"

// unit step for the simulation (ms)
#define UNIT_STEP 1000

struct robot *robots;

// test code for central control node thread
void test_cnt() {
    while (1) {
        print_map(robots, 4);
        thread_sleep(1000);
        block_thread();
    }
}

// test code for robot thread
void test_thread(void *aux) {
    int idx = *((int *)aux);
    int test = 0;
    while (1) {
        printf("thread %d : %d\n", idx, test++);
        thread_sleep(idx * 1000);
    }
}

// entry point of simulator
void run_automated_warehouse(char **argv) {
    init_automated_warehouse(argv); // do not remove this

    // Parsing arguments
    int num_robots = atoi(argv[1]);
    struct robot_path *path = calloc(num_robots, sizeof(struct robot_path));
    parse_argument_area(path, num_robots, argv[2]);

    // Create robots
    robots = calloc(num_robots, sizeof(struct robot));
    char *name;
    for (int i = 0; i < num_robots; i++) {
        name = calloc(10, sizeof(char));
        snprintf(name, sizeof(name), "R%d", i + 1); // 근데 이거 이름을 malloc해야 할수도.. 그냥 =로 되어있네
        setRobot(&robots[i], name, 0, 0, 0, 0); // param 다시. name을 malloc, strcpy 해ㅑㅇ 할수도...
    }
    // Create threads
    int idxs[num_robots];
    for (int i = 0; i < num_robots; i++) {
        idxs[i] = i + 1;
    }

    // initialize the list of blocked threads &
    // initialize the message box
    init_blocked_threads();
    init_message_box(num_robots);

    tid_t *threads = calloc(num_robots, sizeof(tid_t));
    for (int i = 0; i < num_robots; i++) {
        threads[i] = thread_create(robots[i].name, 0, &test_thread, &idxs[i]);
    }
    // threads[0] = thread_create("CNT", 0, &test_cnt, NULL);
    // threads[1] = thread_create("R1", 0, &test_thread, &idxs[1]);
    // threads[2] = thread_create("R2", 0, &test_thread, &idxs[2]);
    // threads[3] = thread_create("R3", 0, &test_thread, &idxs[3]);

    // Using main thread as a central control node.

    // threads도 해제 필요.

    destroy_message_box();
    for (int i = 0; i < num_robots; i++)
        free(robots[i].name);
    free(robots);
    free(path);
}

void parse_argument_area(struct robot_path *path, int num_robots, char *argv2) {
    const char delim = ':';
    char *token, *rest = argv2;

    for (int i = 0; i < num_robots; i++) {
        token = strtok_r(rest, &delim, &rest);
        // Robot ID starts from 1
        path[i].robot_id = i + 1;

        // Stuff ID to pick up
        path[i].stuff_id = atoi(token);

        // Dock ID to drop off (last character)
        path[i].dock_id = token[strlen(token) - 1];
    }
}