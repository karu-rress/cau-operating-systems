# [CAU] Operating Systems

This repository contains assignments for the **[15841] Operating Systems** course at Chung-Ang University in Spring 2025. The assignments cover automated warehouse simulation and crossroads problem implementation.


## Course Information

| Field | Details |
|---|---|
| **Course Title** | **Operating Systems**<br>운영체제 |
| **Institution** | Chung-Ang University |
| **Department** | School of Computer Science and Engineering |
| **Semester** | Spring 2025 |
| **Grade** | A+ |

## Projects

| Project | Topic | Description |
|---|---|---|
| [Project 1](projects/automated_warehouse/) | Automated Warehouse | Implement a simulation of an automated warehouse system. |
| [Project 2](projects/crossroads/) | Crossroads | Implement a simulation of a crossroads problem. |

Each assignment directory contains its own source code and README with project-specific details and instructions.

## Requirements

There are two options for running the projects:

- Ubuntu (18.04 is used, but 24.04 is compatible)
- build-assential (including gcc, make, etc.)
- qemu-system-x86 (qemu-system-i386 for Ubuntu 18.04)

## Getting Started

1. Clone this repository.
2. Navigate to [threads](/threads/) directory.
3. Run commands below to compile the Pintos projects:
  ```bash
  $ make
  $ cd build
  $ chmod +x ../../utils/pintos
  ```
4. Run the project. Follow the instructions in each project's README for specific commands and parameters.
  ```bash
  $ ../../utils/pintos <project_name> <parameters>
  ```

## Project Structure
```
.
├── devices/
├── examples/
├── filesys/
├── lib/
├── misc/
├── projects/
│   ├── automated_warehouse/
│   └── crossroads/
├── threads/
├── userprog/
├── utils/
├── vm/
└── README.md
```

## License
- This project is based on the **Pintos** developed at Standord University. The original skeleton code is subject to the [License](./LICENSE) provided by the Pintos project.
