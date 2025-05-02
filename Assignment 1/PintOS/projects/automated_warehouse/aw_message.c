#include <stdlib.h>

#include "projects/automated_warehouse/aw_message.h"

/** message boxes from central control node to each robot */
struct message_box *boxes_from_central_control_node;
int bccn_size = 0;

/** message boxes from robots to central control node */
struct message_box *boxes_from_robots;
int bcr_size = 0;

void init_message_box() {
    // Initialize bccn
    boxes_from_central_control_node = calloc(20, sizeof(struct message_box));
    bccn_size = 20;

    boxes_from_robots = calloc(20, sizeof(struct message_box));
    bcr_size = 20;
}

// box: array of message boxes, msg: message
void send(struct message_box *box, const struct message *restrict msg) {
    // TODO: check size
    while (box != NULL)
        box++;

    box->
}

void receive(const struct messsage_box *restrict box, struct message *restrict msg) {
}

void destroy_message_box() {
    free(boxes_from_central_control_node);
    free(boxes_from_robots);
}