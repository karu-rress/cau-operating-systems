
#include <stdio.h>
#include <stdlib.h>

#include "lib/string.h"
#include "projects/crossroads/ats.h"
#include "projects/crossroads/blinker.h"
#include "projects/crossroads/map.h"
#include "projects/crossroads/psynch.h"
#include "projects/crossroads/vehicle.h"
#include "threads/synch.h"
#include "threads/thread.h"

///// Global variables /////
struct priority_lock step_lock;
struct priority_condition step_cond;

int total_vehicles; // number of total vehicles
int ready_for_step; // number of vehicles ready for the next step
int in_simulation; // number of vehicles not finished yet

/* path. A:0 B:1 C:2 D:3 */
const struct position vehicle_path[4][4][12] = {
    /* from A */ {
        /* to A */
        {
            { 4, 0 },
            { 4, 1 },
            { 4, 2 },
            { 4, 3 },
            { 4, 4 },
            { 3, 4 },
            { 2, 4 },
            { 2, 3 },
            { 2, 2 },
            { 2, 1 },
            { 2, 0 },
            { -1, -1 },
        },
        /* to B */
        {
            { 4, 0 },
            { 4, 1 },
            { 4, 2 },
            { 5, 2 },
            { 6, 2 },
            { -1, -1 },
        },
        /* to C */
        {
            { 4, 0 },
            { 4, 1 },
            { 4, 2 },
            { 4, 3 },
            { 4, 4 },
            { 4, 5 },
            { 4, 6 },
            { -1, -1 },
        },
        /* to D */
        {
            { 4, 0 },
            { 4, 1 },
            { 4, 2 },
            { 4, 3 },
            { 4, 4 },
            { 3, 4 },
            { 2, 4 },
            { 1, 4 },
            { 0, 4 },
            { -1, -1 },
        } },
    /* from B */ { /* to A */
        {
            { 6, 4 },
            { 5, 4 },
            { 4, 4 },
            { 3, 4 },
            { 2, 4 },
            { 2, 3 },
            { 2, 2 },
            { 2, 1 },
            { 2, 0 },
            { -1, -1 },
        },
        /* to B */
        {
            { 6, 4 },
            { 5, 4 },
            { 4, 4 },
            { 3, 4 },
            { 2, 4 },
            { 2, 3 },
            { 2, 2 },
            { 3, 2 },
            { 4, 2 },
            { 5, 2 },
            { 6, 2 },
            { -1, -1 },
        },
        /* to C */
        {
            { 6, 4 },
            { 5, 4 },
            { 4, 4 },
            { 4, 5 },
            { 4, 6 },
            { -1, -1 },
        },
        /* to D */
        {
            { 6, 4 },
            { 5, 4 },
            { 4, 4 },
            { 3, 4 },
            { 2, 4 },
            { 1, 4 },
            { 0, 4 },
            { -1, -1 },
        } },
    /* from C */ { /* to A */
        {
            { 2, 6 },
            { 2, 5 },
            { 2, 4 },
            { 2, 3 },
            { 2, 2 },
            { 2, 1 },
            { 2, 0 },
            { -1, -1 },
        },
        /* to B */
        {
            { 2, 6 },
            { 2, 5 },
            { 2, 4 },
            { 2, 3 },
            { 2, 2 },
            { 3, 2 },
            { 4, 2 },
            { 5, 2 },
            { 6, 2 },
            { -1, -1 },
        },
        /* to C */
        {
            { 2, 6 },
            { 2, 5 },
            { 2, 4 },
            { 2, 3 },
            { 2, 2 },
            { 3, 2 },
            { 4, 2 },
            { 4, 3 },
            { 4, 4 },
            { 4, 5 },
            { 4, 6 },
            { -1, -1 },
        },
        /* to D */
        {
            { 2, 6 },
            { 2, 5 },
            { 2, 4 },
            { 1, 4 },
            { 0, 4 },
            { -1, -1 },
        } },
    /* from D */ { /* to A */
        {
            { 0, 2 },
            { 1, 2 },
            { 2, 2 },
            { 2, 1 },
            { 2, 0 },
            { -1, -1 },
        },
        /* to B */
        {
            { 0, 2 },
            { 1, 2 },
            { 2, 2 },
            { 3, 2 },
            { 4, 2 },
            { 5, 2 },
            { 6, 2 },
            { -1, -1 },
        },
        /* to C */
        {
            { 0, 2 },
            { 1, 2 },
            { 2, 2 },
            { 3, 2 },
            { 4, 2 },
            { 4, 3 },
            { 4, 4 },
            { 4, 5 },
            { 4, 6 },
            { -1, -1 },
        },
        /* to D */
        {
            { 0, 2 },
            { 1, 2 },
            { 2, 2 },
            { 3, 2 },
            { 4, 2 },
            { 4, 3 },
            { 4, 4 },
            { 3, 4 },
            { 2, 4 },
            { 1, 4 },
            { 0, 4 },
            { -1, -1 },
        } }
};

void parse_vehicles(struct vehicle_info *vehicle_info, char *input) {
    int idx = 0;
    char *token, *rest1, *rest2;
    const char *delim1 = ":", *delim2 = ".";

    token = strtok_r(input, delim1, &rest1);
    while (token != NULL) {
        ASSERT(strlen(token) >= 3);

        vehicle_info[idx].id = (token[0] >= 'a' && token[0] <= 'z')
            ? (token[0] - 'a' + 'A')
            : token[0];
        // initial state of vehicle must be VEHICLE_STATUS_READY
        vehicle_info[idx].state = VEHICLE_STATUS_READY;
        vehicle_info[idx].start = token[1];
        vehicle_info[idx].dest = token[2];

        // type of vehicle can be normal or ambulance
        if (strlen(token) == 3) {
            vehicle_info[idx].type = VEHICL_TYPE_NORMAL;
            // if the vehicle is normal, set the arrival and golden_time -1
            vehicle_info[idx].arrival = -1;
            vehicle_info[idx].golden_time = -1;
        }
        else {
            vehicle_info[idx].id = vehicle_info[idx].id - 'A' + 'a';
            vehicle_info[idx].type = VEHICL_TYPE_AMBULANCE;

            char *time = token + 3; // skip the first 3 chars
            char *arrival = strtok_r(time, delim2, &rest2);
            char *golden = strtok_r(NULL, delim2, &rest2);

            ASSERT(arrival != NULL && golden != NULL);

            // convert the time to integer
            vehicle_info[idx].arrival = (char)atoi(arrival);
            vehicle_info[idx].golden_time = (char)atoi(golden);
        }
        idx++;
        token = strtok_r(NULL, delim1, &rest1);
    }
}

static int is_position_outside(struct position pos) {
    return (pos.row == -1 || pos.col == -1);
}

static bool is_in_crossroads(struct position pos) {
    return (pos.row >= 2 && pos.row <= 4
        && pos.col >= 2 && pos.col <= 4);
}

static bool is_arriving_destination(struct vehicle_info *vi) {
    int dest = vi->dest - 'A';

    switch (vi->dest) {
    case 'A':
        for (int i = 8; i <= 10; i++) {
            if (vehicle_path[0][dest][i].row == vi->position.row && vehicle_path[0][dest][i].col == vi->position.col) {
                return true;
            }
        }
        return false;
    case 'B':
        for (int i = 2; i <= 4; i++) {
            if (vehicle_path[0][dest][i].row == vi->position.row && vehicle_path[0][dest][i].col == vi->position.col) {
                return true;
            }
        }
        return false;
    case 'C':
        for (int i = 4; i <= 6; i++) {
            if (vehicle_path[0][dest][i].row == vi->position.row && vehicle_path[0][dest][i].col == vi->position.col) {
                return true;
            }
        }
        return false;
    case 'D':
        for (int i = 6; i <= 8; i++) {
            if (vehicle_path[0][dest][i].row == vi->position.row && vehicle_path[0][dest][i].col == vi->position.col) {
                return true;
            }
        }
        return false;
    default:
        return false;
    }
}

/* return 0:termination, 1:success, -1:fail */
static int try_move(int start, int dest, int step, struct vehicle_info *vi) {
    if (is_ambulance_mode_active() && !is_in_crossroads(vi->position)) {
        if (!is_arriving_destination(vi)) {
            return -1; // should wait
        }
    }

    struct position pos_cur, pos_next;

    pos_next = vehicle_path[start][dest][step];
    pos_cur = vi->position;

    if (vi->state == VEHICLE_STATUS_RUNNING) {
        /* check termination */
        if (is_position_outside(pos_next)) {
            /* actual move */
            vi->position.row = vi->position.col = -1;
            /* release previous */
            lock_release(&vi->map_locks[pos_cur.row][pos_cur.col]);
            return 0;
        }
    }

    /* TRY lock next position */
    for (int i = 0; i < in_simulation + 1; i++) {
        if (lock_try_acquire(&vi->map_locks[pos_next.row][pos_next.col])) {
            if (vi->state == VEHICLE_STATUS_READY) {
                /* start this vehicle */
                vi->state = VEHICLE_STATUS_RUNNING;
            }
            else {
                /* release current position */
                lock_release(&vi->map_locks[pos_cur.row][pos_cur.col]);
            }
            /* update position */
            vi->position = pos_next;

            return 1;
        }
        thread_yield(); // Yield to allow other threads to run
    }
    return -1;
}

static int try_move_ambulance(int start, int dest, int step, struct vehicle_info *vi) {
    struct position pos_next = vehicle_path[start][dest][step];

    if (is_position_outside(pos_next)) {
        lock_release(&vi->map_locks[vi->position.row][vi->position.col]);
        vi->position.row = vi->position.col = -1;
        return 0;
    }

    // Max retry: total_vehicles
    for (int i = 0; i < total_vehicles; i++) {
        if (lock_try_acquire(&vi->map_locks[pos_next.row][pos_next.col])) {
            if (vi->state == VEHICLE_STATUS_RUNNING) {
                lock_release(&vi->map_locks[vi->position.row][vi->position.col]);
            }
            else {
                vi->state = VEHICLE_STATUS_RUNNING;
            }
            vi->position = pos_next;
            return 1;
        }
        thread_yield(); // Yield to allow other threads to run
    }

    return -1;
}

void init_on_mainthread(int thread_cnt) {
    /* Called once before spawning threads */
    plock_init(&step_lock);
    pcond_init(&step_cond);
    total_vehicles = thread_cnt;
    in_simulation = thread_cnt;
    ready_for_step = 0;
}

void vehicle_loop(void *_vi) {
    struct vehicle_info *vi = (struct vehicle_info *)_vi;
    int start = vi->start - 'A';
    int dest = vi->dest - 'A';
    int step = 0;
    bool declared_emergency = false;

    if (vi->type == VEHICL_TYPE_AMBULANCE) {
        int pri = PRI_MAX - (vi->golden_time / 2);
        pri = pri <= PRI_DEFAULT ? PRI_DEFAULT + 1 : pri;
        thread_set_priority(pri);
    }
    else {
        thread_set_priority(PRI_DEFAULT - (vi->id - 'A'));
    }

    // Sort the vehicles by thier priority
    plock_acquire(&step_lock);
    ready_for_step++;
    if (ready_for_step == in_simulation) {
        ready_for_step = 0;
        pcond_broadcast(&step_cond, &step_lock);
    }
    else {
        pcond_wait(&step_cond, &step_lock);
    }
    plock_release(&step_lock);

    vi->position.row = vi->position.col = -1;
    vi->state = VEHICLE_STATUS_READY;

    while (true) {
        bool should_start_moving = (vi->type != VEHICL_TYPE_AMBULANCE)
            || (vi->type == VEHICL_TYPE_AMBULANCE && crossroads_step >= vi->arrival - 1);
        int move_result = -1;

        if (should_start_moving) {
            if (vi->type == VEHICL_TYPE_AMBULANCE && !declared_emergency
                && !is_arriving_destination(vi)) {
                plock_acquire(&ambulance_mode_lock);
                ambulance_count++;
                plock_release(&ambulance_mode_lock);
                declared_emergency = true;
            }

            if (vi->type == VEHICL_TYPE_AMBULANCE) {
                move_result = try_move_ambulance(start, dest, step, vi);
            }
            else {
                move_result = try_move(start, dest, step, vi);
            }

            if (move_result == 1) { // move success
                step++;

                if (vi->type == VEHICL_TYPE_AMBULANCE && is_arriving_destination(vi)) {
                    plock_acquire(&ambulance_mode_lock);
                    ambulance_count--;
                    plock_release(&ambulance_mode_lock);
                }
            }
            else if (move_result == 0) {
                break;
            }
        }

        plock_acquire(&step_lock);
        ready_for_step++;
        if (ready_for_step == in_simulation) {
            ready_for_step = 0;
            crossroads_step++;
            unitstep_changed();
            pcond_broadcast(&step_cond, &step_lock);
        }
        else {
            pcond_wait(&step_cond, &step_lock);
        }
        plock_release(&step_lock);
    } // end of while

    plock_acquire(&step_lock);
    in_simulation--;
    if (in_simulation > 0 && ready_for_step == in_simulation) {
        ready_for_step = 0;
        crossroads_step++;
        unitstep_changed();
        pcond_broadcast(&step_cond, &step_lock);
    }
    vi->state = VEHICLE_STATUS_FINISHED;
    plock_release(&step_lock);
}
