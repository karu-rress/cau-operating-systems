#ifndef __PROJECTS_AUTOMATED_WAREHOUSE_H__
#define __PROJECTS_AUTOMATED_WAREHOUSE_H__

#include <stdbool.h>

#include "projects/automated_warehouse/aw_message.h"
#include "projects/automated_warehouse/robot.h"

#define PLOG(x) puts((x))

// A path for a robot
struct robot_path {
    int robot_id; // Robot ID starts from 1
    int stuff_id; // Stuff ID to pick up
    char dock_id; // Dock ID to drop off
    bool is_return; // Is returning to W
};

/**
 * @brief the entry point of simulator
 * @param argv command line arguments
 */
void run_automated_warehouse(char **argv);

/**
 * @brief Parse the command line arguments
 * @param path robot path
 * @param num_robots number of robots
 * @param argv2 argv[2]
 */
void parse_argument_area(
    struct robot_path *path,
    int num_robots,
    char *argv2);

/**
 * @brief A function to run a robot
 * @param robot pointer to a robot (```struct robot *```)
 * @note It must be called by robot threads, and it will never return
 */
void run_robot(void *robot) NO_RETURN;

/**
 * @brief A function to decide the next step for each robot
 * @param robots array of robots
 * @param paths array of robot paths
 * @param num_robots number of robots
 * @param messages array of messages from robots
 * @return true if all robots are done, false otherwise
 */
bool decide_next_step(
    struct robot *restrict robots,
    struct robot_path *restrict paths,
    int num_robots,
    struct message *restrict messages);

/**
 * @brief Calculates the next move command for the robot using BFS.
 * @param sr starting row
 * @param sc starting column
 * @param tr target row
 * @param tc target column
 * @param stuff_id stuff ID (required payload)
 * @returns the next move command for the robot
 * @note if the robot is already at the target position, it returns CMD_WAIT.
 */
enum robot_commands bfs_next_move(int sr, int sc, int tr, int tc, int stuff_id);

/**
 * @brief A function to check if all robots are done
 * @param robots array of robots
 * @param paths array of robot paths
 * @param num_robots number of robots
 * @return true if all robots are done, false otherwise
 */
bool all_done(struct robot *robots, struct robot_path *paths, int num_robots);

/**
 * @brief Finds the position of a symbol in the map
 * @param symbol symbol to find
 * @param row pointer to store the row
 * @param col pointer to store the column
 * @return true if found, false otherwise
 */
bool get_position_by_symbol(char symbol, int *row, int *col);

/**
 * @brief Check if a cell can be shared by multiple robots
 * @param symbol symbol to check
 * @return true if the cell can be shared, false otherwise
 */
bool is_shared(char symbol);

#endif
