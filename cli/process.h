#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/* ============================================================
 * CONSTANTS
 * ============================================================ */

#define MAX_PROCESSES 10     /* Maximum number of processes in the system */

/* ============================================================
 * TYPE DEFINITIONS
 * ============================================================ */

/* Process lifecycle states */
typedef enum {
    NEW,        /* Newly created, no memory allocated */
    READY,      /* Memory allocated, ready for CPU */
    RUNNING,    /* Currently executing */
    WAITING,    /* Suspended, waiting for event */
    TERMINATED  /* Finished, ready for removal */
} ProcessState;

/* Process Control Block (PCB) - stores all process information */
typedef struct {
    int pid;                 /* Process ID (101-110) */
    char name[30];           /* Process name (AMBULANCE, POLICE UNIT, FIRE BRIGADE) */
    int priority;            /* Scheduling priority (1=highest, 3=lowest) */
    int burst_time;          /* CPU burst time in milliseconds */
    int arrival_time;        /* Time when process entered ready queue */
    int waiting_time;        /* Total time spent waiting for CPU */
    int turnaround_time;     /* Total time from arrival to completion */
    int memory_required;     /* Memory needed in KB */
    ProcessState state;      /* Current process state */
} PCB;

/* ============================================================
 * GLOBAL VARIABLES
 * ============================================================ */

extern PCB process_table[MAX_PROCESSES];  /* Array of all processes */
extern int process_count;                  /* Number of active processes */
extern int total_created_processes;        /* Counter for unique PID assignment */
extern int arrival_counter;                /* Auto-incrementing arrival time */

/* ============================================================
 * FUNCTION PROTOTYPES
 * ============================================================ */

/* Convert ProcessState enum to readable string */
const char* state_to_string(ProcessState state);

/* Create a new process with user input */
void create_process(void);

/* Display all processes in the process table */
void display_process_table(void);

/* Change a process's state and log the transition */
void change_state(int pid, ProcessState new_state);

/* Terminate a process and free its resources */
void terminate_process(int pid);

/* Suspend a process (move to WAITING state) */
void suspend_process(int pid);

/* Resume a suspended process (move to READY state) */
void resume_process(int pid);

#endif