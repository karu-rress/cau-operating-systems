#include <debug.h>
#include <stdlib.h>
#include <threads/malloc.h>
#include <threads/thread.h>

#include "projects/automated_warehouse/aw_message.h"

/** message boxes from central control node to each robot */
struct message_box *boxes_from_central_control_node;

/** message boxes from robots to central control node */
struct message_box *boxes_from_robots;

// Initialize message box
void init_message_box(int num_robots) {
    boxes_from_central_control_node = calloc(num_robots, sizeof(struct message_box));
    boxes_from_robots = calloc(num_robots, sizeof(struct message_box));
}

// Send message to message box
void send(
    struct message_box *restrict boxes,
    int robot_id,
    struct message *restrict msg) {

    // If dirty bit is 1(= not read), yield
    while (boxes[robot_id - 1].dirtyBit == 1) {
        thread_yield();
    }

    // Set dirty bit to 1 and copy message
    boxes[robot_id - 1].dirtyBit = 1;
    boxes[robot_id - 1].msg = *msg;
}

// Receive message from central control node
void receive(
    struct message_box *restrict boxes,
    int robot_id,
    struct message *restrict msg) {

    ASSERT(boxes == boxes_from_central_control_node);

    // If dirty bit is 0(= already read), yield
    while (boxes[robot_id - 1].dirtyBit == 0) {
        thread_yield();
    }

    // Copy message from message box and set dirty bit to 0
    *msg = boxes[robot_id - 1].msg;
    boxes[robot_id - 1].dirtyBit = 0;
}

// Receive all message from robots
void receive_all(
    struct message_box *restrict boxes,
    int num_robots,
    struct message *restrict msgs) {

    ASSERT(boxes == boxes_from_robots);

    // Wait for all robots to send message
    for (int i = 0; i < num_robots; i++) {
        while (boxes[i].dirtyBit == 0) {
            thread_yield();
        }
    }

    for (int i = 0; i < num_robots; i++) {
        // Copy message from message box and set dirty bit to 0
        msgs[i] = boxes[i].msg;
        boxes[i].dirtyBit = 0;
    }
}

// Destroy message box
void destroy_message_box(void) {
    free(boxes_from_central_control_node);
    free(boxes_from_robots);

    boxes_from_central_control_node = NULL;
    boxes_from_robots = NULL;
}