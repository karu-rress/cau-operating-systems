
#include <stdio.h>
#include <stdlib.h>

#include "lib/string.h"
#include "projects/crossroads/ats.h"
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

/* return 0:termination, 1:success, -1:fail */
static int try_move(int start, int dest, int step, struct vehicle_info *vi) {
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
    else { // lock failed
        return -1; // should wait
    }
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
    int res;
    int start = vi->start - 'A';
    int dest = vi->dest - 'A';
    int step = 0;
    int path_step = 0;

    bool has_crossroad_locks = false;
    bool is_finished = false;


    if (vi->type == VEHICL_TYPE_AMBULANCE) {
        // Priority: inverse of golden time
        int pri = PRI_MAX - (vi->golden_time / 2);
        pri = pri <= PRI_DEFAULT ? PRI_DEFAULT + 1 : pri;
        thread_set_priority(pri);
    }
    else {
        // Priority: alphabetical order
        thread_set_priority(PRI_DEFAULT - (vi->id - 'A'));
    }

    vi->position.row = vi->position.col = -1;
    vi->state = VEHICLE_STATUS_READY;

    step = 0;
    while (1) {
        res = -1;
        bool should_move = (vi->type != VEHICL_TYPE_AMBULANCE) || (vi->type == VEHICL_TYPE_AMBULANCE && vi->arrival <= crossroads_step);

        if (should_move) {
            /* vehicle main code */
            res = try_move(start, dest, step, vi);
            if (res == 1) // continue
                step++;

            if (res == 0) // termination
                break;
        }

        if (res == -1) {
            // wait for the next step
        }

        plock_acquire(&step_lock);
        ready_for_step++;
        if (ready_for_step == in_simulation) {
            ready_for_step = 0;
            crossroads_step++; // increase unit step
            unitstep_changed();
            pcond_broadcast(&step_cond, &step_lock);
        }
        else
            pcond_wait(&step_cond, &step_lock);
        plock_release(&step_lock);
    }

    // Simulation finished for this vehicle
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
