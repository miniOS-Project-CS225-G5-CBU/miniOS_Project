# 🚨 Mini OS — Smart Emergency Response Center (SERC)
> CS 225: Introduction to Operating Systems | Copperbelt University  
> Instructor: Dr. Derrick Ntalasha | Assignment 1

---

## 👥 Group Members

| Name | Student ID | Assigned Module |
|------|------------|-----------------|
| [Cephas Litunga Simbaya] | [24150990] | 
| [Rodah Tembo] | [24150961] | 
| [Nchimunya Masenke] | [24145032] |
| [Daisy Mutambo] | [24150962] | 

---

## 📌 Project Overview

This project is a **Mini Operating System (Mini-OS)** simulator written in C, designed for the Smart Emergency Response Center (SERC) of a city that coordinates ambulances, fire services, and police units in real time.

The system runs on a simulated lightweight embedded environment and demonstrates core OS mechanisms including process management, CPU scheduling, memory allocation, deadlock handling, and event logging — all through an interactive console-based menu.

---

## ⚙️ OS Components Implemented

| # | Component | Status |
|---|-----------|--------|
| 1 | Process Management | ✅ Implemented |
| 2 | CPU Scheduling (FCFS & Priority) | ✅ Implemented |
| 3 | Memory Management (First Fit & Best Fit) | ✅ Implemented |
| 4 | Deadlock Handling (Banker's Algorithm) | ✅ Implemented |
| 5 | File Management & Event Logging | ✅ Implemented |
| 6 | Inter-Process Communication (IPC) | ❌ Not implemented |

---

## 🗂️ Project Structure

```
mini_os/
├── main.c            # Entry point and console menu
├── process.h/.c      # PCB struct, process creation, state transitions
├── scheduler.h/.c    # FCFS and Priority scheduling algorithms
├── memory.h/.c       # First Fit and Best Fit memory allocation
├── deadlock.h/.c     # Banker's Algorithm for deadlock avoidance
├── file_log.h/.c     # Event logging to emergency.log
└── emergency.log     # Auto-generated system log at runtime
```

---

## 🔧 How to Compile & Run

### Requirements
- GCC compiler
- Linux or UNIX-based system (Ubuntu recommended)

### Compile
```bash
gcc main.c process.c scheduler.c memory.c deadlock.c file_log.c -o mini_os
```

### Run
```bash
./mini_os
```

---

## 🖥️ Main Menu

```
========================================
     MINI OS - Smart Emergency Center   
========================================
  1. Create Emergency Task
  2. View Process Table
  3. Run CPU Scheduler
  4. View Memory Map
  5. Terminate a Process
  6. View Resource Allocation (Deadlock)
  7. View System Log
  8. Clear System Log
  0. Exit
========================================
```

---

## 📋 Module Descriptions

### 1. Process Management
Simulates OS process lifecycle management. Each emergency task (ambulance dispatch, fire alert, police coordination) is represented as a **Process Control Block (PCB)** containing:
- Process ID, Name, Priority
- Burst time, Arrival time
- State: `New → Ready → Running → Waiting → Terminated`
- Memory requirement

### 2. CPU Scheduling
Implements two scheduling algorithms:

- **FCFS (First Come First Serve):** Processes are scheduled in order of arrival time. Simple and fair but may cause longer wait times for short tasks.
- **Priority Scheduling:** Processes are scheduled based on emergency priority level (1 = highest, e.g. ambulance). Higher priority tasks always run first.

Both algorithms display:
- Gantt chart
- Waiting time per process
- Turnaround time per process
- Average waiting time, average turnaround time, CPU utilization

### 3. Memory Management
Simulates a fixed memory pool divided into blocks of varying sizes. Supports two allocation strategies:

- **First Fit:** Assigns the first available block large enough for the process
- **Best Fit:** Assigns the smallest available block that still fits, minimizing wasted space

Also tracks and displays total free memory, used memory, and fragmentation.

### 4. Deadlock Handling
Simulates resource allocation for shared emergency resources (e.g. communication channels, vehicles). Implements the **Banker's Algorithm** for deadlock avoidance:
- Tracks available, allocated, and maximum resource needs per process
- Runs safety algorithm to determine if a state is safe before granting resources
- Displays resource allocation table

### 5. File Management
All system events are logged automatically to `emergency.log` with timestamps. Example log entries:
```
[10:34:22] Process AMBULANCE_1 created | Priority: 1 | Burst: 5ms
[10:34:25] FCFS Scheduling started | 4 processes in queue
[10:34:26] Memory Block 3 (100KB) allocated to AMBULANCE_1
[10:34:31] Process AMBULANCE_1 terminated | Turnaround: 9ms
```

---

## 📊 Sample Scheduling Output (FCFS)

```
--- FCFS Scheduling ---
Gantt Chart:
| AMBULANCE_1 | FIRE_1 | POLICE_1 | FIRE_2 |
0             5        9          14        18

Process         Arrival  Burst  Waiting  Turnaround
AMBULANCE_1     0        5      0        5
FIRE_1          1        4      4        8
POLICE_1        2        5      7        12
FIRE_2          3        4      11       15

Average Waiting Time   : 5.50 ms
Average Turnaround Time: 10.00 ms
CPU Utilization        : 100%
```

---

## 📎 Deliverables

- [x] C Source Code (modular and commented)
- [x] Executable Program
- [ ] Technical Report (8–12 pages) — *in progress*
- [ ] Live Demonstration / Presentation

---

## 📝 Notes & Known Limitations

- IPC (pipes, message queues, shared memory) was not implemented in this version


---

## 📅 Due Date

**End of Term 2**

---

> Copperbelt University — Computer Science Department  
> CS 225: Introduction to Operating Systems