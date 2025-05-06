#ifndef _PROJECTS_PROJECT1_AW_MESSAGE_H__
#define _PROJECTS_PROJECT1_AW_MESSAGE_H__

#include <stdbool.h>

/**
 * @brief Commands for robot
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
 * @brief Message structure for communication between robots and central control node
 * @details For easy to implement, combine robot and central control node message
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
extern struct message_box *boxes_from_central_control_node;
/** message boxes from robots to central control node */
extern struct message_box *boxes_from_robots;

/**
 * @brief Initialize message box
 * @param num_robots number of robots
 * @note It must be called by the main thread before any other thread is created
 */
void init_message_box(int num_robots);

/**
 * @brief Send message to message box
 * @param box message box to send
 * @param robot_id id of robot to send
 * @param msg message to send
 * @note After sending message, a robot should be blocked.
 */
void send(
    struct message_box *restrict box,
    int robot_id,
    struct message *restrict msg);

/**
 * @brief Receive message from central control node
 * @param box boxes from central control node to each robot
 * @param robot_id id of robot to receive
 * @param msg message to receive
 */
void receive(
    struct message_box *restrict box,
    int robot_id,
    struct message *restrict msg);

/**
 * @brief Receive all message from robots
 * @param box boxes from robots
 * @param num_robots number of robots
 * @param msgs messages to receive
 * @note After receiving all messages, all robots should be unblocked.
 */
void receive_all(
    struct message_box *restrict box,
    int num_robots,
    struct message *restrict msgs);

/**
 * @brief Destroy message box
 * @note It must be called by the main thread after all threads are finished
 */
void destroy_message_box(void);

#endif