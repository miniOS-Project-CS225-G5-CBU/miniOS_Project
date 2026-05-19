#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* ============================================================
 * CONSTANTS
 * ============================================================ */

#define MAX_PROCESSES 10    /* Maximum number of concurrent processes */

/* ============================================================
 * TYPE DEFINITIONS
 * ============================================================ */

/**
 * Process lifecycle states
 * 
 * NEW        -> Process created, not yet allocated memory
 * READY      -> Memory allocated, ready to be scheduled
 * RUNNING    -> Currently executing on CPU
 * WAITING    -> Suspended/waiting for I/O or user intervention
 * TERMINATED -> Process finished, awaiting cleanup
 */
typedef enum {
    NEW,        /* Newly created, no memory allocated */
    READY,      /* Memory allocated, waiting for CPU */
    RUNNING,    /* Currently executing */
    WAITING,    /* Suspended, waiting for event */
    TERMINATED  /* Finished, ready for removal */
} ProcessState;

/**
 * Process Control Block (PCB)
 * 
 * Contains all information needed to manage a process:
 * - Identity: PID and name
 * - Scheduling: priority, burst time, arrival time
 * - Performance: waiting time, turnaround time
 * - Resources: memory requirements
 * - State: current lifecycle state
 */
typedef struct {
    int pid;                /* Process ID (101-110) */
    char name[30];          /* Process name (AMBULANCE, POLICE UNIT, FIRE BRIGADE) */
    int priority;           /* Scheduling priority (1=highest, 3=lowest) */
    int burst_time;         /* CPU burst time in milliseconds */
    int arrival_time;       /* Time when process entered ready queue */
    int waiting_time;       /* Total time spent waiting for CPU */
    int turnaround_time;    /* Total time from arrival to completion */
    int memory_required;    /* Memory needed in KB (1-2046) */
    ProcessState state;     /* Current process state */
} PCB;

/* ============================================================
 * GLOBAL VARIABLES
 * ============================================================ */

extern PCB process_table[MAX_PROCESSES];  /* Array of all processes */
extern int process_count;                 /* Current number of active processes */
extern int total_created_processes;       /* Running counter for PID generation */
extern int arrival_counter;               /* Auto-incrementing arrival time counter */

/* ============================================================
 * CALLBACK MANAGEMENT
 * ============================================================ */

/* Set callback for text output (GUI integration) */
void set_process_output_callback(void (*callback)(const char*));

/* ============================================================
 * STATE CONVERSION
 * ============================================================ */

/* Convert ProcessState enum to human-readable string */
const char* state_to_string(ProcessState state);

/* ============================================================
 * PROCESS MANAGEMENT FUNCTIONS
 * ============================================================ */

/* Create a new process with full parameter control */
int create_process_with_params(const char* name, int priority, int burst_time, int memory_required);

/* Create a default AMBULANCE process (legacy) */
void create_process(void);

/* Display the entire process table */
void display_process_table(void);

/* Change the state of a process */
void change_state(int pid, ProcessState new_state);

/* Terminate a process and free its resources */
void terminate_process(int pid);

/* Suspend a process (move to WAITING state) */
void suspend_process(int pid);

/* Resume a suspended process (move to READY state) */
void resume_process(int pid);

/* Get PCB pointer by process ID (returns NULL if not found) */
PCB* get_process_by_pid(int pid);

#endif /* PROCESS_H */