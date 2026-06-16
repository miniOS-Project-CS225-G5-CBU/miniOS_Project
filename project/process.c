/**
 * Process Management Module
 * 
 * Implements Process Control Block (PCB) management including:
 * - Process creation with parameters
 * - Process state management (NEW, READY, RUNNING, WAITING, TERMINATED)
 * - Process termination and cleanup
 * - Process suspension and resumption
 * - Process table display and lookup
 */

#include "process.h"
#include "file_log.h"
#include "memory.h"
#include <string.h>
#include <stdio.h>
#include "menus.h"

/* ============================================================
 * GLOBAL VARIABLES
 * ============================================================ */

PCB process_table[MAX_PROCESSES];     /* Array of all processes in the system */
int process_count = 0;                 /* Current number of active processes */
int total_created_processes = 0;       /* Counter for generating unique PIDs */
int arrival_counter = 0;               /* Auto-incrementing arrival time counter */

/* Output callback for GUI integration (NULL = use printf) */
static void (*output_callback)(const char*) = NULL;

/* ============================================================
 * CALLBACK MANAGEMENT
 * ============================================================ */

/* Set the output callback function for GUI integration */
void set_process_output_callback(void (*callback)(const char*)) {
    output_callback = callback;
}

/* Internal output function - routes to callback or stdout */
static void output(const char* msg) {
    if (output_callback) {
        output_callback(msg);
    } else {
        printf("%s", msg);
    }
}

/* ============================================================
 * STATE CONVERSION
 * ============================================================ */

/* Convert ProcessState enum to human-readable string */
const char* state_to_string(ProcessState state) {
    switch (state) {
        case NEW:        return "New";
        case READY:      return "Ready";
        case RUNNING:    return "Running";
        case WAITING:    return "Waiting";
        case TERMINATED: return "Terminated";
        default:         return "Unknown";
    }
}

/* ============================================================
 * PROCESS CREATION
 * ============================================================ */

/**
 * Create a new process with specified parameters
 * 
 * Steps:
 * 1. Check if process table has space
 * 2. Generate new PID (starts at 101)
 * 3. Initialize PCB with provided values
 * 4. Add to process table
 * 5. Log and output creation message
 * 
 * Returns: PID on success, -1 if table is full
 */
int create_process_with_params(const char* name, int priority, int burst_time, int memory_required) {
    /* Check if process table has capacity */
    if (process_count >= MAX_PROCESSES) {
        output("Process table full. Cannot create more.\n");
        return -1;
    }
    
    /* Create and populate the new Process Control Block */
    PCB new_process;
    new_process.pid = total_created_processes + 101;  /* PIDs start at 101 */
    total_created_processes++;
    strcpy(new_process.name, name);
    new_process.priority = priority;
    new_process.burst_time = burst_time;
    new_process.memory_required = memory_required;
    new_process.arrival_time = arrival_counter++;     /* Auto-increment arrival time */
    new_process.waiting_time = 0;
    new_process.turnaround_time = 0;
    new_process.state = NEW;                          /* New processes start in NEW state */
    
    /* Add to process table */
    process_table[process_count++] = new_process;
    
    /* Log the creation event */
    char msg[200];
    sprintf(msg, "Process %s created | PID: %d | Priority: %d | Memory: %d KB | State: NEW\n", 
            name, new_process.pid, priority, memory_required);
    output(msg);
    log_event(msg);
    
    PAUSE_SCREEN();
    return new_process.pid;
}

/**
 * Legacy function - creates a default AMBULANCE process
 * @deprecated Use create_process_with_params instead
 */
void create_process() {
    printf("------------------Process Creation------------------\n");
    printf("Enter process name (e.g., AMBULANCE): ");
    char name[30];
    scanf("%29s", name);
    int priority = getPositiveInt(1,3,"Enter priority(1=Highest, 3=Lowest): ");
    int burst_time = getPositiveInt(1,100,"Enter burst time(ms): ");
    int memory_required = getPositiveInt(1,512,"Enter memory required (KB): ");
    create_process_with_params(name, priority, burst_time, memory_required);
}

/* ============================================================
 * PROCESS TABLE DISPLAY
 * ============================================================ */

/* Display the entire process table with all PCB information */
void display_process_table() {
    if (process_count == 0) {
        output("No processes in the system.\n");
        return;
    }
    
    output("\n=== PROCESS TABLE ===\n\n");
    output("PID   Name            Priority  Burst  Memory(KB)  State\n");
    output("--------------------------------------------------------\n");
    
    for (int i = 0; i < process_count; i++) {
        char line[200];
        sprintf(line, "%-5d %-15s %-8d %-5d %-10d %s\n",
            process_table[i].pid,
            process_table[i].name,
            process_table[i].priority,
            process_table[i].burst_time,
            process_table[i].memory_required,
            state_to_string(process_table[i].state));
        output(line);
    }
    
    output("--------------------------------------------------------\n");
    char line[100];
    sprintf(line, "Total processes: %d / %d\n", process_count, MAX_PROCESSES);
    output(line);
}

/* ============================================================
 * PROCESS STATE MANAGEMENT
 * ============================================================ */

/**
 * Change the state of a process
 * 
 * Updates the process state and logs the transition
 * Used for state machine: NEW -> READY -> RUNNING -> TERMINATED
 *                      and RUNNING -> WAITING (suspended)
 *                      and WAITING -> READY (resumed)
 */
void change_state(int pid, ProcessState new_state) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            char msg[150];
            sprintf(msg, "Process %d state: %s -> %s\n", pid, 
                    state_to_string(process_table[i].state), 
                    state_to_string(new_state));
            output(msg);
            log_event(msg);
            process_table[i].state = new_state;
            return;
        }
    }
    char msg[100];
    sprintf(msg, "Process %d not found\n", pid);
    output(msg);
}

/* ============================================================
 * PROCESS TERMINATION
 * ============================================================ */

/**
 * Terminate a process and clean up its resources
 * 
 * Steps:
 * 1. Find process in table
 * 2. Change state to TERMINATED
 * 3. Free its allocated memory
 * 4. Remove from process table (shift remaining processes)
 */
void terminate_process(int pid) {
    /* Find the process in the table */
    int target_index = -1;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            target_index = i;
            break;
        }
    }
    
    if (target_index == -1) {
        char msg[100];
        sprintf(msg, "Process %d not found\n", pid);
        output(msg);
        return;
    }
    
    /* Mark as terminated and free memory */
    change_state(pid, TERMINATED);
    free_memory(pid);  /* Release allocated memory back to pool */
    
    char msg[100];
    sprintf(msg, "Process %d terminated\n", pid);
    output(msg);
    log_event(msg);
    
    /* Remove from process table by shifting remaining processes */
    for (int i = target_index; i < process_count - 1; i++) {
        process_table[i] = process_table[i + 1];
    }
    process_count--;
}

/* ============================================================
 * PROCESS SUSPENSION AND RESUMPTION
 * ============================================================ */

/**
 * Suspend a process (move to WAITING state)
 * 
 * Suspended processes are not eligible for CPU scheduling
 * until they are resumed. Used for manual process control.
 */
void suspend_process(int pid) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            /* Validate current state */
            if (process_table[i].state == WAITING) {
                output("Process already suspended\n");
                return;
            }
            if (process_table[i].state == TERMINATED) {
                output("Cannot suspend terminated process\n");
                return;
            }
            
            change_state(pid, WAITING);
            char msg[100];
            sprintf(msg, "Process %d suspended\n", pid);
            output(msg);
            return;
        }
    }
    char msg[100];
    sprintf(msg, "Process %d not found\n", pid);
    output(msg);
}

/**
 * Resume a suspended process (move to READY state)
 * 
 * Makes a WAITING process eligible for CPU scheduling again.
 * The process will be placed back in the ready queue.
 */
void resume_process(int pid) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            /* Verify process is actually suspended */
            if (process_table[i].state != WAITING) {
                output("Process is not suspended\n");
                return;
            }
            
            change_state(pid, READY);
            char msg[100];
            sprintf(msg, "Process %d resumed\n", pid);
            output(msg);
            return;
        }
    }
    char msg[100];
    sprintf(msg, "Process %d not found\n", pid);
    output(msg);
}

/* ============================================================
 * PROCESS LOOKUP
 * ============================================================ */

/**
 * Get pointer to PCB by process ID
 * 
 * Returns NULL if process not found.
 * Used by scheduler and other modules to access process data.
 */
PCB* get_process_by_pid(int pid) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            return &process_table[i];
        }
    }
    return NULL;
}