#ifndef __PROJECTS_AUTOMATED_WAREHOUSE_H__
#define __PROJECTS_AUTOMATED_WAREHOUSE_H__

#define PLOG(x) puts((x))

struct robot_path {
    int robot_id;
    int stuff_id;
    char dock_id;
};

void run_automated_warehouse(char **argv);

void parse_argument_area(struct robot_path *path, int num_robots, char *argv2);

#endif 
