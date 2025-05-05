#include <stdlib.h>
#include <debug.h>

#include "projects/automated_warehouse/aw_message.h"

/** message boxes from central control node to each robot */
struct message_box *boxes_from_central_control_node;

/** message boxes from robots to central control node */
struct message_box *boxes_from_robots;

// Initialize message box
// This function should be called before using the message box.
void init_message_box(int num_robots) {
    // Initialize bccn
    boxes_from_central_control_node = calloc(num_robots, sizeof(struct message_box));

    // Initialize bcr
    boxes_from_robots = calloc(num_robots, sizeof(struct message_box));
}

// Send message to message box
// NOTE: after sending message, a robot should be blocked.
bool send(
    struct message_box *restrict boxes, 
    int robot_id, 
    struct message *restrict msg) {
    // If dirty bit is 1, do nothing
    if (boxes[robot_id - 1].dirtyBit == 1) {
        return false;
    }

    // Set dirty bit to 1
    boxes[robot_id - 1].dirtyBit = 1;

    // Copy message to message box
    boxes[robot_id - 1].msg = *msg;

    return true;
}

// Receive message from central control node
bool receive(
    struct message_box *restrict boxes, 
    int robot_id, 
    struct message *restrict msg) {

    ASSERT(boxes == boxes_from_central_control_node);

    // If dirty bit is 0, do nothing
    if (boxes[robot_id - 1].dirtyBit == 0) {
        return false;
    }

    // Copy message from message box
    *msg = boxes[robot_id - 1].msg; // maybe shallow copy is ok

    // Set dirty bit to 0
    boxes[robot_id - 1].dirtyBit = 0;

    return true;
}

// Receive all message from robots
bool receive_all(
    struct message_box *restrict boxes, 
    int num_robots, 
    struct message *restrict msgs) {

    ASSERT(boxes == boxes_from_robots);

    // If dirty bit is 0, do nothing
    for (int i = 0; i < num_robots; i++) {
        if (boxes[i].dirtyBit == 0) 
            return false;
    }

    for (int i = 0; i < num_robots; i++) {
        // Copy message from message box
        msgs[i] = boxes[i].msg;

        // Set dirty bit to 0
        boxes[i].dirtyBit = 0;
    }

    return true;
}

// Destroy message box
// This function should be called after using the message box.
void destroy_message_box() {
    free(boxes_from_central_control_node);
    free(boxes_from_robots);

    boxes_from_central_control_node = NULL;
    boxes_from_robots = NULL;
}