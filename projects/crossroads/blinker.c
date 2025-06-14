
#include "projects/crossroads/blinker.h"
#include "projects/crossroads/psynch.h"
#include "threads/synch.h"
#include "threads/thread.h"

int ambulance_count = 0;
struct priority_lock ambulance_mode_lock;

void init_blinker(struct blinker_info *blinkers UNUSED, struct lock **map_locks UNUSED, struct vehicle_info *vehicle_info UNUSED) {
    plock_init(&ambulance_mode_lock);
}

void start_blinker(void) {
}

bool is_ambulance_mode_active(void) {
    bool is_active;

    plock_acquire(&ambulance_mode_lock);
    is_active = (bool)(ambulance_count > 0);
    plock_release(&ambulance_mode_lock);

    return is_active;
}
