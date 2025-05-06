#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "threads/init.h"
#include "threads/malloc.h"
#include "threads/synch.h"
#include "threads/thread.h"

#include "devices/shutdown.h"
#include "devices/timer.h"

#include "automated_warehouse.h"
#include "projects/automated_warehouse/automated_warehouse.h"
#include "projects/automated_warehouse/aw_manager.h"

// Array of robots
struct robot *robots;

// position
struct pos {
    int r, c;
};

// Check whether the area is occupied
// - static: only visible in this file
static int occupied[MAP_HEIGHT][MAP_WIDTH] = { 0 };

// entry point of simulator
void run_automated_warehouse(char **argv) {
    init_automated_warehouse(argv);

    // Parsing arguments
    int num_robots = atoi(argv[1]);
    struct robot_path *path = calloc(num_robots, sizeof(struct robot_path));
    parse_argument_area(path, num_robots, argv[2]);

    // Create robots
    robots = calloc(num_robots, sizeof(struct robot));
    for (int i = 0; i < num_robots; i++) {
        char *name = calloc(10, sizeof(char));
        snprintf(name, 10, "R%hhd", i + 1);

        // Set initial position to W(ROW_W, COL_W)
        setRobot(&robots[i], name, ROW_W, COL_W, path[i].stuff_id, 0);
    }

    init_blocked_threads();
    init_message_box(num_robots);
    tid_t *threads = calloc(num_robots, sizeof(tid_t));
    for (int i = 0; i < num_robots; i++) {
        threads[i] = thread_create(robots[i].name, 0, &run_robot, &robots[i]);
    }

    // Using main thread as a central control node.
    struct message *messages = calloc(num_robots, sizeof(struct message));
    while (1) {
        // Uncomment this line to sleep for a while
        // timer_sleep(100);

        // Receive all messages from robots and unblock them
        receive_all(boxes_from_robots, num_robots, messages);
        unblock_threads();

        // Print current map
        print_map(robots, num_robots);

        // Decide the next step for each robot
        bool done = decide_next_step(robots, path, num_robots, messages);

        // Send messages to robots, then increase step
        for (int i = 0; i < num_robots; i++) {
            send(boxes_from_central_control_node, i + 1, &messages[i]);
        }
        increase_step();

        // If finished, print the map and unblock(=terminate) threads
        if (done)
            break;
    }

    printf("Simulation finished.\n");
    shutdown_power_off();
}

// Parse the command line arguments
void parse_argument_area(struct robot_path *path, int num_robots, char *argv2) {
    const char delim = ':';
    char *token, *rest = argv2;

    for (int i = 0; i < num_robots; i++) {
        token = strtok_r(rest, &delim, &rest);

        path[i].robot_id = i + 1; // ID starts from 1
        path[i].stuff_id = atoi(token); // Stuff ID to pick up
        path[i].dock_id = token[strlen(token) - 1]; // Dock ID to drop off
        path[i].is_return = false;
    }
}

// Run a robot, never returns
void run_robot(void *robot) {
    struct robot *r = (struct robot *)robot;
    struct message msg;
    int id = r->name[strlen(r->name) - 1] - '0';

    while (1) {
        send(boxes_from_robots, id,
            // Using compound literal
            &(struct message) {
                .row = r->row,
                .col = r->col,
                .current_payload = r->current_payload,
                .required_payload = r->required_payload,
            });
        block_thread();

        receive(boxes_from_central_control_node, id, &msg);
        switch (msg.cmd) {
        case CMD_MOVE_UP:
            r->row--;
            break;
        case CMD_MOVE_DOWN:
            r->row++;
            break;
        case CMD_MOVE_LEFT:
            r->col--;
            break;
        case CMD_MOVE_RIGHT:
            r->col++;
            break;
        case CMD_WAIT: // do nothing
            break;
        case CMD_EXIT: // exit
            thread_exit();
        }

        // If arrived at the target position, set current payload
        int tr, tc;
        get_position_by_symbol(r->required_payload + '0', &tr, &tc);
        if (r->current_payload == 0 && r->row == tr && r->col == tc) {
            r->current_payload = r->required_payload;
        }
    }
}

// Decide the next step for each robot
bool decide_next_step(struct robot *restrict robots,
    struct robot_path *restrict paths,
    int num_robots,
    struct message *restrict messages) {
    int dock_cols[3] = { COL_A, COL_B, COL_C };
    int dock_rows[3] = { ROW_A, ROW_B, ROW_C };

    // Exit if all robots are done
    if (all_done(robots, paths, num_robots)) {
        for (int i = 0; i < num_robots; i++)
            messages[i].cmd = CMD_EXIT;
        return true;
    }
    memset(occupied, 0, sizeof occupied);
    for (int i = 0; i < num_robots; i++) {
        occupied[robots[i].row][robots[i].col] = i + 1;
    }

    // Decide next step for each robot
    for (int i = 0; i < num_robots; i++) {
        struct robot *r = &robots[i];
        struct robot_path *p = &paths[i];
        int tr, tc; // target row, target column
        int nr = r->row, nc = r->col;

        if (p->is_return) {
            messages[i].cmd = bfs_next_move(r->row, r->col, ROW_W, ROW_C, p->stuff_id);
            nr = r->row;
            nc = r->col;
            switch (messages[i].cmd) {
            case CMD_MOVE_UP:
                nr--;
                break;
            case CMD_MOVE_DOWN:
                nr++;
                break;
            case CMD_MOVE_LEFT:
                nc--;
                break;
            case CMD_MOVE_RIGHT:
                nc++;
                break;
            default:
                break;
            }

            if (messages[i].cmd != CMD_WAIT && !is_shared(map_draw_default[nr][nc]))
                occupied[nr][nc] = i + 1;

            if (r->row == ROW_W && r->col == COL_W)
                p->is_return = false;

            continue;
        }
        // Before pickup: go to pickup position
        if (r->current_payload == 0) {
            get_position_by_symbol(p->stuff_id + '0', &tr, &tc);
        }
        // After pickup: go to drop-off position
        if (r->current_payload != 0
            || (r->current_payload == 0
                && r->row == tr
                && r->col == tc)) {
            int idx = p->dock_id - 'A';
            tr = dock_rows[idx];
            tc = dock_cols[idx];
        }

        // If arrived at drop-off position, wait
        else if (r->current_payload == r->required_payload
            && r->row == tr && r->col == tc) {
            messages[i].cmd = CMD_WAIT;
            continue;
        }
        messages[i].cmd = bfs_next_move(r->row, r->col, tr, tc, p->stuff_id);

        // modify occupied
        switch (messages[i].cmd) {
        case CMD_MOVE_UP:
            nr--;
            break;
        case CMD_MOVE_DOWN:
            nr++;
            break;
        case CMD_MOVE_LEFT:
            nc--;
            break;
        case CMD_MOVE_RIGHT:
            nc++;
            break;
        default:
            break;
        }

        // Check if the next position is occupied by another robot
        int occupier = occupied[nr][nc];
        if (occupier != 0 && occupier < i + 1 && !is_shared(map_draw_default[nr][nc])) {
            p->is_return = true;
            messages[i].cmd = bfs_next_move(r->row, r->col, ROW_W, ROW_C, p->stuff_id);
            nr = r->row;
            nc = r->col;
            switch (messages[i].cmd) {
            case CMD_MOVE_UP:
                nr--;
                break;
            case CMD_MOVE_DOWN:
                nr++;
                break;
            case CMD_MOVE_LEFT:
                nc--;
                break;
            case CMD_MOVE_RIGHT:
                nc++;
                break;
            default:
                break;
            }
        }

        if (messages[i].cmd != CMD_WAIT && !is_shared(map_draw_default[nr][nc])) {
            occupied[nr][nc] = i + 1; // Mark the next position as occupied
        }
    }
    return false;
}

// Returns the next move command for the robot using BFS.
enum robot_commands bfs_next_move(int sr, int sc, int tr, int tc, int stuff_id) {
    if (sr == tr && sc == tc) // If already at the target
        return CMD_WAIT;

    static const int dr[4] = { -1, 1, 0, 0 };
    static const int dc[4] = { 0, 0, -1, 1 };
    static const enum robot_commands cmd[4] = {
        CMD_MOVE_UP, CMD_MOVE_DOWN, CMD_MOVE_LEFT, CMD_MOVE_RIGHT
    };

    bool visited[MAP_HEIGHT][MAP_WIDTH] = { false };
    struct pos prev[MAP_HEIGHT][MAP_WIDTH];
    struct pos queue[MAP_HEIGHT * MAP_WIDTH];
    int qf = 0, qr = 0;

    queue[qr++] = (struct pos) { sr, sc };
    visited[sr][sc] = true;
    while (qf < qr) {
        struct pos cur = queue[qf++];
        if (cur.r == tr && cur.c == tc)
            break;

        for (int d = 0; d < 4; d++) {
            int nr = cur.r + dr[d], nc = cur.c + dc[d];
            if (nr < 0 || nr >= MAP_HEIGHT || nc < 0 || nc >= MAP_WIDTH)
                continue;
            if (visited[nr][nc])
                continue;
            char cell = map_draw_default[nr][nc];
            if (occupied[nr][nc] && !is_shared(cell) && !(nr == tr && nc == tc)) // Occupied
                continue;
            if (cell == 'X') // Wall
                continue;
            if (cell >= '1' && cell <= '7' && cell != stuff_id + '0') // Stuff
                continue; // Cannot pass other stuff

            visited[nr][nc] = true;
            prev[nr][nc] = cur;
            queue[qr++] = (struct pos) { nr, nc };
        }
    }

    if (!visited[tr][tc])
        return CMD_WAIT;

    // Traverse the path from target to start
    struct pos p = { tr, tc };
    while (!(prev[p.r][p.c].r == sr && prev[p.r][p.c].c == sc)) {
        p = prev[p.r][p.c];
    }
    // p: the next position to move (1 step)
    int dr_move = p.r - sr;
    int dc_move = p.c - sc;
    for (int d = 0; d < 4; d++) {
        if (dr_move == dr[d] && dc_move == dc[d])
            return cmd[d];
    }
    return CMD_WAIT;
}

// Check if all robots are done
bool all_done(struct robot *robots, struct robot_path *paths, int num_robots) {
    int cols[3] = { COL_A, COL_B, COL_C };
    int rows[3] = { ROW_A, ROW_B, ROW_C };

    for (int i = 0; i < num_robots; i++) {
        int idx = paths[i].dock_id - 'A';
        // 1. Check if the robot contains the required payload
        // 2. Check if the robot is at the correct position
        if (robots[i].current_payload != robots[i].required_payload
            || paths[i].stuff_id != robots[i].current_payload
            || robots[i].row != rows[idx]
            || robots[i].col != cols[idx]) {
            return false;
        }
    }
    return true;
}

// Find the position of a symbol in the map
bool get_position_by_symbol(char symbol, int *row, int *col) {
    for (int r = 0; r < MAP_HEIGHT; r++) {
        for (int c = 0; c < MAP_WIDTH; c++) {
            if (map_draw_default[r][c] == symbol) {
                *row = r;
                *col = c;
                return true;
            }
        }
    }
    return false;
}

// Check if a cell can be shared by multiple robots
bool is_shared(char symbol) {
    return symbol == 'A' || symbol == 'B' || symbol == 'C' || symbol == 'W';
}
