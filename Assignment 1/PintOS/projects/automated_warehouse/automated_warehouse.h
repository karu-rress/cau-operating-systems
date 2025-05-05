#ifndef __PROJECTS_AUTOMATED_WAREHOUSE_H__
#define __PROJECTS_AUTOMATED_WAREHOUSE_H__

#include <stdbool.h>

#include "projects/automated_warehouse/robot.h"
#include "projects/automated_warehouse/aw_message.h"

#define PLOG(x) puts((x))

// A path for a robot
struct robot_path {
    int robot_id; // Robot ID starts from 1
    int stuff_id; // Stuff ID to pick up
    char dock_id; // Dock ID to drop off
};

void run_automated_warehouse(char **argv);

void parse_argument_area(struct robot_path *path, int num_robots, char *argv2);

void run_robot(void *robot) NO_RETURN;

bool all_done(struct robot *robots, struct robot_path *paths, int num_robots);

bool decide_next_step(struct robot *robots, struct robot_path *paths, int num_robots, struct message *messages);

#endif 
