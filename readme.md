# 🚨 Mini OS — Smart Emergency Response Center (SERC)
> CS 225: Introduction to Operating Systems | Copperbelt University  
> Instructor: Dr. Derrick Ntalasha | Assignment 1

---

## 👥 Group Members

| Name | Student ID | 
|------|------------|
| Cephas Litunga Simbaya | 24150990 | 
| Rodah Tembo | 24150961 | 
| Nchimunya Masenke | 24145032 |
| Daisy Mutambo | 24150962 | 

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
- Make

### Compile
```bash
make
```

### Run
```bash
./miniOS
```

---

## 🖥️ Main Menu

```
--- Emergency Response Centre Main Menu ---
1. Process Management 
2. CPU Scheduler 
3. Memory Management 
4. Deadlock Handling 
5. File Management 
6. Exit 
Enter choice:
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
--- Running FCFS Scheduling ---
Process 101 changed to state Running
Executing AMBULANCE for 21 ms..
Process 101 changed to state Terminated
Process 102 changed to state Running
Executing FIRE BRIGED for 12 ms..
Process 102 changed to state Terminated
Process 103 changed to state Running
Executing FIRE BRIGED for 1 ms..
Process 103 changed to state Terminated
Process 104 changed to state Running
Executing POLICE UNIT for 2 ms..
Process 104 changed to state Terminated

==================== GANTT CHART ====================
 ---------------- ---------------- ---------------- ---------------- 
|   AMBULANCE    |  FIRE BRIGED   |  FIRE BRIGED   |  POLICE UNIT   |
 ---------------- ---------------- ---------------- ---------------- 
0                21               33               34               36
=====================================================

Name            Arrival    Burst    Waiting    Turnaround     
------------------------------------------------------------
AMBULANCE       0          21       0          21             
FIRE BRIGED     1          12       20         32             
FIRE BRIGED     2          1        31         32             
POLICE UNIT     3          2        31         33             
------------------------------------------------------------

==================== METRICS ====================
Average Waiting Time    : 20.50 ms
Average Turnaround Time : 29.50 ms
CPU Utilization         : 100.00%
=================================================

## Memory MAP

--- Memory Status (Total: 2 MB) ---
Status	Size (KB)	Addr	PID
FREE	1		0	-1
USED	2		1	102
USED	4		3	103
FREE	8		7	-1
FREE	16		15	-1
USED	32		31	101
USED	64		63	104
FREE	128		127	-1
FREE	256		255	-1
FREE	512		511	-1
FREE	512		1023	-1
FREE	256		1535	-1
FREE	128		1791	-1
FREE	64		1919	-1
FREE	32		1983	-1
FREE	16		2015	-1
FREE	8		2031	-1
FREE	4		2039	-1
FREE	2		2043	-1
FREE	1		2045	-1
Total Free Memory: 1944 KB
------------------------------------

--- Memory Usage Statistics ---
Total RAM:   2097152 KB
Actual Used: 70 KB (Process payloads)
Wasted:      32 KB (Internal Fragmentation)
Free Space:  1944 KB (Unallocated blocks)
Active Processes: 4
Fragmentation Rate: 31.37%
-------------------------------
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