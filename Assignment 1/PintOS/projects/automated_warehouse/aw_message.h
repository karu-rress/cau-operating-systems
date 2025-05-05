#ifndef _PROJECTS_PROJECT1_AW_MESSAGE_H__
#define _PROJECTS_PROJECT1_AW_MESSAGE_H__

#include <stdbool.h>

/**
 * Commands for robot
 */
enum robot_commands {
    CMD_NONE = 0, // '0': NOT USED
    CMD_MOVE_UP = 1,
    CMD_MOVE_DOWN,
    CMD_MOVE_LEFT,
    CMD_MOVE_RIGHT,
    CMD_WAIT,
    CMD_EXIT,
};

/**
 * For easy to implement, combine robot and central control node message
 * If you want to modify message structure, don't split it
 */
struct message {
    //
    // To central control node
    //
    /** current row of robot */
    int row;
    /** current column of robot */
    int col;
    /** current payload of robot */
    int current_payload;
    /** required paylod of robot */
    int required_payload;

    //
    // To robots
    //
    /** next command for robot */
    int cmd;
};

/**
 * Simple message box which can receive only one message from sender
*/
struct message_box {
    /** check if the message was written by others */
    int dirtyBit;
    /** stored message */
    struct message msg;
};

/** message boxes from central control node to each robot */
extern struct message_box* boxes_from_central_control_node;
/** message boxes from robots to central control node */
extern struct message_box* boxes_from_robots;

void init_message_box(int num_robots);

bool send(struct message_box *restrict box, int robot_id, struct message *restrict msg);
bool receive(struct message_box *restrict box, int robot_id, struct message *restrict msg);
bool receive_all(struct message_box *restrict box, int num_robots, struct message *restrict msgs);

void destroy_message_box();

#endif