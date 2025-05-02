#include "projects/automated_warehouse/aw_message.h"
#include <stdlib.h>

/** message boxes from central control node to each robot */
struct message_box *boxes_from_central_control_node;
int bccn_size = 0;

/** message boxes from robots to central control node */
struct message_box *boxes_from_robots;
int bcr_size = 0;

void init_message_box(int num_robots) {
    // Initialize bccn
    boxes_from_central_control_node = calloc(num_robots, sizeof(struct message_box));
    bccn_size = num_robots;

    // Initialize bcr
    boxes_from_robots = calloc(num_robots, sizeof(struct message_box));
    bcr_size = num_robots;
}

// Send message to message box
void send(struct message_box *restrict box, int robot_id, const struct message *restrict msg) {
    // Set dirty bit to 1
    box[robot_id - 1].dirtyBit = 1;

    // Copy message to message box
    box[robot_id - 1].msg = *msg;
}

// Receive message from message box
void receive(struct message_box *restrict box, int robot_id, struct message *restrict msg) {
    // If dirty bit is 0, do nothing
    if (box[robot_id - 1].dirtyBit == 0) {
        msg = NULL;
        return;
    }

    // Copy message from message box
    *msg = box[robot_id - 1].msg; // maybe shallow copy is ok

    // Set dirty bit to 0
    box[robot_id - 1].dirtyBit = 0;
}

void destroy_message_box() {
    free(boxes_from_central_control_node);
    free(boxes_from_robots);
}