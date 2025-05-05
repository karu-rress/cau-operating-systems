#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <user/syscall.h>

#include "threads/init.h"
#include "threads/malloc.h"
#include "threads/synch.h"
#include "threads/thread.h"

#include "devices/timer.h"

#include "automated_warehouse.h"
#include "projects/automated_warehouse/automated_warehouse.h"
#include "projects/automated_warehouse/aw_manager.h"

#define DEBUG

#ifdef DEBUG
#define UNIT_STEP 100
#define SLEEP() timer_sleep((UNIT_STEP))
#endif

struct robot *robots;

// entry point of simulator
void run_automated_warehouse(char **argv) {
    init_automated_warehouse(argv); // do not remove this

    // Parsing arguments
    int num_robots = atoi(argv[1]);
    struct robot_path *path = calloc(num_robots, sizeof(struct robot_path));
    parse_argument_area(path, num_robots, argv[2]);

    // Create robots
    robots = calloc(num_robots, sizeof(struct robot));
    char *name;
    for (int i = 0; i < num_robots; i++) {
        name = calloc(10, sizeof(char));
        snprintf(name, sizeof(name), "R%d", i + 1);

        // Set initial position to W(ROW_W, COL_W)
        // Set required payload with stuff_id, leavning current payload 0
        setRobot(&robots[i], name, ROW_W, COL_W, path[i].stuff_id, 0);
    }
    // Create threads

    // initialize the list of blocked threads & message box
    init_blocked_threads();
    init_message_box(num_robots);

    tid_t *threads = calloc(num_robots, sizeof(tid_t));
    for (int i = 0; i < num_robots; i++) {
        threads[i] = thread_create(robots[i].name, 0, &run_robot, &robots[i]);
    }

    // Using main thread as a central control node.
    struct message *messages = calloc(num_robots, sizeof(struct message));

    while (1) {
        // SLEEP(); // This macro only works in debug mode.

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
        if (done) {
            print_map(robots, num_robots);
            unblock_threads();
            break;
        }
    }

    // threads도 해제 필요.

    
    
    
    for (int i = 0; i < num_robots; i++) {
        free(robots[i].name);
        robots[i].name = NULL;
    }
    
    
    
    free(robots);
    robots = NULL;
    free(path);
    path = NULL;
    
   SLEEP();
   destroy_message_box();

    // SLEEP();
    printf("Exiting...\n");

    *argv = NULL;
}

void parse_argument_area(struct robot_path *path, int num_robots, char *argv2) {
    const char delim = ':';
    char *token, *rest = argv2;

    for (int i = 0; i < num_robots; i++) {
        token = strtok_r(rest, &delim, &rest);
        // Robot ID starts from 1
        path[i].robot_id = i + 1;

        // Stuff ID to pick up
        path[i].stuff_id = atoi(token);

        // Dock ID to drop off (last character)
        path[i].dock_id = token[strlen(token) - 1];
    }
}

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
            printf("Robot %s has finished.\n", r->name);
            thread_exit();
        }
    }
}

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

/////////////////////////////

// 경로 탐색용 위치 구조체
struct pos {
    int r, c;
};

bool occupied[MAP_HEIGHT][MAP_WIDTH] = { false };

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
    return false; // 찾지 못한 경우
}

/**
 * BFS로 start -> target까지 최단 경로의 "첫 한 칸" 방향을 반환.
 * 갈 수 없는 경우나 이미 도착했으면 CMD_WAIT 반환.
 */
enum robot_commands
bfs_next_move(int sr, int sc, int tr, int tc) {
    if (sr == tr && sc == tc)
        return CMD_WAIT;

    // 4방향 (상, 하, 좌, 우)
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
            if (map_draw_default[nr][nc] == 'X')
                continue;
            // ' '과 'S','W','A','B','C','1'~'7' 모두 통과 허용
            visited[nr][nc] = true;
            prev[nr][nc] = cur;
            queue[qr++] = (struct pos) { nr, nc };
        }
    }

    if (!visited[tr][tc])
        return CMD_WAIT;

    // 목표에서 역추적하여 바로 다음 칸을 찾는다
    struct pos p = { tr, tc };
    while (!(prev[p.r][p.c].r == sr && prev[p.r][p.c].c == sc)) {
        p = prev[p.r][p.c];
    }
    // p는 출발지에서 한 칸 이동한 지점
    int dr_move = p.r - sr;
    int dc_move = p.c - sc;
    for (int d = 0; d < 4; d++) {
        if (dr_move == dr[d] && dc_move == dc[d])
            return cmd[d];
    }
    return CMD_WAIT;
}

bool decide_next_step(struct robot *robots,
    struct robot_path *paths,
    int num_robots,
    struct message *messages) {
    int dock_cols[3] = { COL_A, COL_B, COL_C };
    int dock_rows[3] = { ROW_A, ROW_B, ROW_C };

    // Exit if all robots are done
    if (all_done(robots, paths, num_robots)) {
        printf("All robots are done.\n");
        for (int i = 0; i < num_robots; i++)
            messages[i].cmd = CMD_EXIT;
        return true;
    }

    // Decide next step for each robot
    for (int i = 0; i < num_robots; i++) {
        struct robot *r = &robots[i];
        struct robot_path *p = &paths[i];
        int tr, tc; // target row, target column

        // Before pickup: go to pickup position
        if (r->current_payload == 0) {
            get_position_by_symbol(p->stuff_id + '0', &tr, &tc);
        }
        else { // After pickup: go to drop-off position
            int idx = p->dock_id - 'A';
            tr = dock_rows[idx];
            tc = dock_cols[idx];
        }

        // If arrived at pickup position, pick up the stuff
        if (r->current_payload == 0 && r->row == tr && r->col == tc) {
            r->current_payload = p->stuff_id;
        }

        // If arrived at drop-off position, wait
        if (r->current_payload == r->required_payload && r->row == tr && r->col == tc) {
            messages[i].cmd = CMD_WAIT;
            continue;
        }
        messages[i].cmd = bfs_next_move(r->row, r->col, tr, tc);
    }
    return false;
}