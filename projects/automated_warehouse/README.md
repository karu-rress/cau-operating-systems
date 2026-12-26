# Thread Management: Automated Warehouse Simulator

## Overview
- Automated warehouse simulation using a central control node and autonomous logistics robots.
- The scenario involves autonomous logistics robots loading and unloading goods at precise locations.

- The warehouse is represented as a 7x7 two-dimensional array in the simulator (defined in [`aw_manager.h`](aw_manager.h) and [`aw_manager.c`](aw_manager.c)):
  - 1-7: Loading locations for goods
  - A-C: Unloading locations
  - S (Start): Starting location
  - W (Wait): Waiting location
  - X: Non-traversable location
- The central control node
  - Coordinates the movement of all logistics robots to ensure they reach their respective unloading locations.
  - Waits for status information from all logistics robots before outputting their states (Requirement 4).
  - Based on the received status information, instructs each logistics robot to either wait or move in one of the four directions (up, down, left, right) and increments the unit step (Requirement 4).
  - After issuing movement instructions, it is mandatory to unblock all logistics robots (Requirement 3).
  - The simulation ends when all logistics robots have successfully transported their goods.
- Autonomous logistics robots (hereafter referred to as logistics robots)
  - Must pass through the designated loading area for the goods they are required to transport and reach their assigned unloading location.
  - Initially, all logistics robots must be positioned at W (Requirement 1).
  - Each logistics robot can only perform one action (either wait or move) during a single unit step (Requirement 4).
  - Can only move in one of the four directions (up, down, left, right).
  - Cannot move to a location occupied by another logistics robot (except at unloading and waiting locations where overlap is allowed).
  - Cannot move to locations containing goods other than those they are designated to load.
  - After executing the movement instructions from the central control node, each logistics robot must send its status information back to the control node and then block itself (Requirements 3 & 4).

## Project Requirements
0. Build and run the project on Pintos environment.
1. Parse the input parameters for the simulator to create threads for the central control node and logistics robots.
  - The entry point is the `run_automated_warehouse` function in [`automated_warehouse.c`](automated_warehouse.c).
  - Create threads for the central control node and $N$ autonomous logistics robots based on the input parameters.
    - i-th logistics robot thread should be named "Ri".
2. Implement Block and Unblock functions for data transmission between threads.
  - Implement the `block_thread` and `unblock_threads` functions defined in [`aw_thread.h`](aw_thread.h) and [`aw_thread.c`](aw_thread.c) for data transmission between the logistics robots and the central control node.
  - `block_thread`
    - Store the blocked thread in the `struct list blocked_threads`.
    - Currently, only blocking functionality is implemented, so modifications are required.
  - `unblock_threads`
    - Unblock all blocked threads stored in `struct list blocked_threads`.
  - To prevent preemption, `intr_disable()` and `intr_set_level(-)` are necessary, and these two functions must be called in pairs.
3. Implement a data transmission system between threads using block_thread and unblock_threads.
  - To ensure data consistency between threads, data sharing outside of the transmission system must be restricted.
  - Implement the transmission system using the `message` and `message_box` structures defined in [`aw_message.h`](aw_message.h) and [`aw_message.c`](aw_message.c).
  - For development convenience, messages from the central control node and logistics robots should be managed in an integrated manner without distinction.
  - If modifications to `message` and `message_box` are necessary, it is recommended to maintain the existing approach.
  - Dynamically allocate arrays of message boxes for messages received by each logistics robot from the central control node in `boxes_from_central_control_node`.
  - Dynamically allocate arrays of message boxes for messages received by the central control node from each logistics robot in `boxes_from_robots`.
  - Define the data transmission control method.
    - After a logistics robot transmits data to the central control node, it must block itself.
    - After the central control node has received data from all logistics robots, it must unblock the
4. Control $N$ logistics robots through the central control node.
  - Controlling logistic robots:
    - Logistic robots arrays are declared as "robots" in [`automated_warehouse.c`](automated_warehouse.c) and require dynamic allocation.
    - The logistics robots must pass through the designated loading area for the goods they are required to transport and reach their assigned unloading location.
    - The initial position of all logistics robots must be at `W`.
    - All logistics robots can only perform one action (either wait or move) during a single unit step.
    - Even if a logistics robot is at an unloading or waiting location, it must still transmit its status information.
  - Controlling central control node:
    - Make all logistics robots reach their respective unloading locations considering the conditions under which they can move.
    - Control one logistics robot at a time to complete the mission.
    - Wait until all logistics robots have transmitted their status information, then call `print_map(-)` defined in [`aw_manager.h`](aw_manager.h) and [`aw_manager.c`](aw_manager.c).
    - Based on the received status information, instruct each logistics robot to either wait or move in one of the four directions (up, down, left, right) and call `increase_step()` defined in [`aw_manager.h`](aw_manager.h) and [`aw_manager.c`](aw_manager.c).
    - If all logistics robots have transported their goods, the simulation ends.
5. Control multiple logistics robots simultaneously in the warehouse.

## Build and Run
In [threads](/threads/) directory, run:
```bash
make && cd build && chmod +x ../../utils/pintos
```

To run the project, use the following command in the [threads](/threads/) directory:
```bash
../../utils/pintos automated_warehouse N LIST
```
where:
- `N`: Number of logistics robots
- `LIST`: colon-separated list of goods numbers and unloading locations. For example `2A:4C:2B:2C:3A`:
  - logistics robot 1 must load goods number 2 and unload it at location A
  - logistics robot 2 must load goods number 4 and unload it at location C
  - ...
  - logistics robot 5 must load goods number 3 and unload it at location A
