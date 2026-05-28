#include "process.h"
#include "file_log.h"
#include "menus.h"
#include "memory.h"
#include "deadlock.h"
#include <string.h>

PCB process_table[MAX_PROCESSES]; // Array to store process control blocks
int process_count = 0; // Tracks the number of processes in the system
int total_created_processes = 0; // Tracks total processes created for unique PID assignment
int arrival_counter = 0;

int find_process_by_pid(int pid) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) return i;
    }
    return -1;
}

ProcessState get_process_state(int pid) {
    int idx = find_process_by_pid(pid);
    return idx != -1 ? process_table[idx].state : -1;
}

int get_process_memory(int pid) {
    int idx = find_process_by_pid(pid);
    return idx != -1 ? process_table[idx].memory_required : -1;
}

int get_remaining_burst_time(int pid) {
    int idx = find_process_by_pid(pid);
    return idx != -1 ? process_table[idx].remaining_burst_time : -1;
}

const char* state_to_string(ProcessState state) {
    switch (state) {
        case NEW: return "New";
        case READY: return "Ready";
        case RUNNING: return "Running";
        case WAITING: return "Waiting";
        case TERMINATED: return "Terminated";
        default: return "Unknown";
    }
}

int create_process(const char* name, int priority, int burst_time, int memory_required){
    PCB new_process;
    
    if (process_count >= MAX_PROCESSES) {
        error_output("Emergency table full. Cannot add more.\n");
        return -1;
    }
    
    new_process.pid = total_created_processes + 101;
    total_created_processes++;

    strncpy(new_process.name, name, 29);
    new_process.name[29] = '\0';
    new_process.priority = priority;
    new_process.burst_time = burst_time;
    new_process.remaining_burst_time = burst_time;
    new_process.memory_required = memory_required;
    
    new_process.arrival_time = arrival_counter;
    new_process.waiting_time = 0;
    new_process.turnaround_time = 0;
    new_process.state = NEW;

    process_table[process_count] = new_process;           
    process_count++;
    arrival_counter++;


    //Log the creation
    char log_msg[150];
    snprintf(log_msg, sizeof(log_msg), "Process %s created | PID: %d | Priority: %d | Burst Time: %d ms | Memory: %d KB", new_process.name, new_process.pid, new_process.priority, new_process.burst_time, new_process.memory_required);
    log_event(log_msg);

    printf(GRN"\nTask %s created successfully with PID %d. \n"RST, new_process.name, new_process.pid);
    printf("\nTotal emergencies created: %d\n", process_count);

    return new_process.pid;
}

void display_process_table(){
    if (process_count == 0){
        error_output("\nNo processes in the system.\n");
        return;
    }

    printf("\n====================== PROCESS TABLE =========================\n");
    printf("%-5s %-15s %-10s %-8s %-12s %-10s\n",
           "PID",
           "Name",
           "Priority",
           "Burst",
           "Memory(KB)",
           "State");
    printf("--------------------------------------------------------------\n");

    for (int i = 0; i < process_count; i++){
        printf("%-5d %-15s %-10d %-8d %-12d %-10s\n",
            process_table[i].pid,
            process_table[i].name,
            process_table[i].priority,
            process_table[i].burst_time,
            process_table[i].memory_required,
           state_to_string(process_table[i].state));
        printf("==============================================================\n");
    }
    printf("Total processes: %d / %d\n", process_count, MAX_PROCESSES);
}

void change_state(int pid, ProcessState new_state) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            char log_msg[150];
            snprintf(log_msg, sizeof(log_msg), "Process %s state changed: %s -> %s",
                    process_table[i].name,
                    state_to_string(process_table[i].state),
                    state_to_string(new_state));
            log_event(log_msg);

            process_table[i].state = new_state;
            printf("Process %d changed to state %s\n", pid, state_to_string(new_state));
            return;
        }
    }
    error_output("Process with PID %d not found.\n", pid);
}

void terminate_process(int pid) {
    CLEAR_SCREEN();
    int target_index = -1;
    int memory_to_free = 0;

    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            target_index = i;
            memory_to_free = process_table[i].memory_required;
            break;
        }
    }

    if (target_index == -1) {
        error_output("Error: No process found with PID %d.\n", pid);
        PAUSE_SCREEN();
        return;
    }

    if (process_table[target_index].state == TERMINATED) {
        error_output("Process %d is already terminated.\n", pid);
        PAUSE_SCREEN();
        return;
    }

    change_state(pid, TERMINATED);
    free_memory(pid);
    release_all_resources(pid);

    char log_msg[100];
    snprintf(log_msg, sizeof(log_msg), "Process PID %d terminated | Memory freed: %d KB", pid, memory_to_free);
    log_event(log_msg);

    for (int i = target_index; i < process_count - 1; i++) {
        process_table[i] = process_table[i + 1];
    }

    process_count--;
    printf(GRN"Success: Process %d has been terminated.\n"RST, pid);
}

void suspend_process(int pid) {
    CLEAR_SCREEN();
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            if (process_table[i].state == WAITING) {
                error_output("Process %d is already suspended.\n", pid);
                PAUSE_SCREEN();
                return;
            }
            if (process_table[i].state == TERMINATED) {
                error_output("Process %d is TERMINATED and cannot be suspended.\n", pid);
                PAUSE_SCREEN();
                return;
            }
            if (process_table[i].state == NEW) {
                error_output("Process %d not yet in READY queue (Memory Manager has not allocated memory).\n", pid);
                PAUSE_SCREEN();
                return;
            }
            change_state(pid, WAITING);
            printf(GRN"Process %d suspended successfully.\n"RST, pid);
            PAUSE_SCREEN();
            return;
        }
    }
    error_output("Error: Process %d not found.\n", pid);
    PAUSE_SCREEN();
}

void resume_process(int pid) {
    CLEAR_SCREEN();
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            if (process_table[i].state != WAITING) {
                error_output("Error: Process %d is not suspended.\n", pid);
                PAUSE_SCREEN();
                return;
            }
            change_state(pid, READY);
            printf(GRN"Process %d resumed successfully.\n"RST, pid);
            PAUSE_SCREEN();
            return;
        }
    }
    error_output("Error: Process %d not found.\n", pid);
    PAUSE_SCREEN();
}

void split_burst(int pid) {
    int idx = find_process_by_pid(pid);
    if (idx == -1) {
        error_output("Process with PID %d not found.\n", pid);
        return;
    }
    if (process_table[idx].state != RUNNING) {
        error_output("Process with PID %d is not in RUNNING state.\n", pid);
        return;
    }

    // Check if process has no resource needs OR already has all resources
    int has_no_resources = 1;
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (max_need[PID_TO_INDEX(pid)][i] > 0) {
            has_no_resources = 0;
            break;
        }
    }

    if (has_no_resources || has_all_resources(pid)) {
        // No resources needed or all resources available - run to completion
        process_table[idx].remaining_burst_time = 0;
        return;
    }

    // Calculate total allocated and total requested resources
    int total_allocated = 0;
    int total_requested = 0;
    for (int i = 0; i < NUM_RESOURCES; i++) {
        total_allocated += allocation[PID_TO_INDEX(pid)][i];
        total_requested += max_need[PID_TO_INDEX(pid)][i];
    }

    // Calculate the percentage of resources allocated
    double resource_percentage = 0.0;
    if (total_requested > 0) {
        resource_percentage = (double)total_allocated / (double)total_requested;
    }

    // Calculate the burst slice to use (resource_percentage * remaining_burst_time)
    int burst_slice = (int)(resource_percentage * process_table[idx].remaining_burst_time);
    if (burst_slice < 1) burst_slice = 1; // Ensure at least 1ms runs

    // Subtract the calculated slice from remaining burst time
    process_table[idx].remaining_burst_time -= burst_slice;

    printf("[LOG] Event: 1 vehicle has been dispatched.\n");
    change_state(pid, WAITING);
}