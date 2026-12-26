# Crossroads

## Overview

Cars (threads) that move one space at a time enter the intersection and move from their starting point (A, B, C, D) to their destination (A, B, C, D).
- Deadlock must not occur when passing through the intersection.
- Through traffic light control, ambulances must be able to reach their destination within the deadline.

## Project Requirements
0. Build and run the project on Pintos environment.
  - The entry point is the `run_crossroads` function in [`crossroads.c`](crossroads.c).
1. Implement a priority Semaphore to manage the following entities:
  - **Traffic Light**: Controls vehicle entry into a single intersection area to prevent deadlock.
  - **Regular Vehicles**: Must move from their starting point to their destination without time constraints.
  - **Ambulances**: Must move from their starting point to their destination with departure time and golden time constraints. A priority synchronization mechanism (Semaphore, Lock, Condition) must be implemented for traffic lights and ambulances.
2. Vehicles must move from their starting point to their destination on a 7x7 map.
  - Each cell can only be occupied by one vehicle at a time.
  - Cells marked with X are non-traversable.
  - Vehicle threads are created and executed based on the initial input parameters.
  - Each vehicle starts at A, B, C, or D and moves to one of A, B, C, or D.
  - Right-hand traffic is assumed, and the movement paths for each vehicle are defined in `vehicle.c`.
  - Paths cannot be modified.
  - Vehicles may have the same starting and destination points (e.g., A->A requires moving around the intersection).
  - Each vehicle can move a maximum of one cell per unit step.
3. If all vehicles have completed their waiting/moving actions, the unit step must be increased.
  - Each vehicle thread is limited to moving a maximum of one cell per unit step, and the unit step should not increase until all vehicles have moved their maximum allowed distance.
  - The unit step must only increase after all vehicles that can move have moved.
  - The unit step must be stored in the `int crossroads_step` variable defined in the `crossroads.h` header file.
  - The `int crossroads_step` variable must always increase and cannot decrease.
  - Whenever the `int crossroads_step` variable changes, the `unitstep_changed()` function defined in `ats.h` must be called, and this function must be protected from all threads.
  - The `unitstep_changed()` function must ensure access protection for shared resources.
  - Ensure that no arbitrary time delays occur in your code. Do not use methods like `timer_msleep()`.
4. Cars must not experience deadlock at the intersection.
  - Control through traffic lights and the method by which each vehicle thread enters the intersection must be managed to resolve potential deadlock issues.
  - Implement the traffic light thread in `blinker.h/.c`.
  - It is not possible to control the intersection such that only one car enters at a time (e.g., allowing only one car to enter the intersection at a time).
5. Ambulances must appear on the map after their departure time and must arrive before the golden time
  - Both departure time and golden time are based on unit steps.
  - Departure time is random.
  - For example, in `gAC6.13`, ambulance `g` departs at step 6 and must arrive within step 13.
  - Golden time is calculated as departure time + travel distance + optimal intersection waiting time + extra time.

## Build and Run
In [threads](/threads/) directory, run:
```bash
make && cd build && chmod +x ../../utils/pintos
```

To run the project, use the following command in the [threads](/threads/) directory:
```bash
../../utils/pintos crossroads ARGUMENT
```
where:
- `ARGUMENT`: colon-separated list of cars. For example `aAA:bBD:cCD:dDB:fAB5.12:gAC6.13`:
  - Car A starts at A and goes to A
  - Car B starts at B and goes to D
  - Car C starts at C and goes to D
  - Car D starts at D and goes to B
  - Ambulance f starts at A and goes to B, departs at step 5 and must arrive within step 12
  - Ambulance g starts at A and goes to C, departs at step 6 and must arrive within step 13
