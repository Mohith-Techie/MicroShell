# MicroShell

A custom-built, lightweight Linux shell environment developed entirely in C++. This project demonstrates advanced low-level system programming by leveraging POSIX system calls to manage processes, handle complex I/O routing, and ensure robust user-kernel interaction.

> **Overview:** Built from scratch to master process control and job scheduling, this shell handles everything from basic command execution to complex pipeline chaining and interactive terminal management.

---

## Core Capabilities

* **Native Program Execution:** Robustly forks and executes standard system commands leveraging `fork()`, `execvp()`, and `waitpid()`.
* **Advanced Job Control:** Complete foreground and background process group management (using `&`, `jobs`, `fg`, and `bg`). Implemented safely using system calls like `setpgid`, `tcsetpgrp`, and `kill`.
* **I/O Redirection & Pipelining:** Seamlessly chains multiple commands and routes data flow using standard operators (`>`, `<`, `|`), complete with secure pipe creation and file descriptor management.
* **Robust Signal Handling:** Safely intercepts and manages process interruptions. Supports `Ctrl+C` (SIGINT) for termination and `Ctrl+Z` (SIGTSTP) for job suspension without crashing the parent shell environment.
* **Enhanced Terminal Interactivity:** Integrated with the GNU `readline` library to provide responsive user input, complete with up/down arrow key navigation for command history.

## System Architecture

The project is structured into highly modular C++ components for maintainability and clear separation of concerns:
* **`main.cpp` / `parse.cpp`**: Core execution loop, input parsing, and command tokenization.
* **`execute.cpp` / `builtin.cpp`**: Command evaluation and native execution routing.
* **`pipe.cpp` / `redirect.cpp`**: Handling of file descriptors and inter-process communication.
* **`job.cpp` / `signal.cpp`**: State management for background tasks and asynchronous signal interception.

## Build and Run Instructions

**Prerequisites:** Ensure you have a C++ compiler (GCC/Clang), CMake, and the `libreadline-dev` library installed on your system.

```bash
mkdir build
cd build
cmake ..
make
./MicroShell