#include "process.h"
#include "file_log.h"
#include "memory.h"
#include <string.h>
#include <stdio.h>

PCB process_table[MAX_PROCESSES];
int process_count = 0;
int total_created_processes = 0;
int arrival_counter = 0;

static void (*output_callback)(const char*) = NULL;

void set_process_output_callback(void (*callback)(const char*)) {
    output_callback = callback;
}

static void output(const char* msg) {
    if (output_callback) {
        output_callback(msg);
    } else {
        printf("%s", msg);
    }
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

int create_process_with_params(const char* name, int priority, int burst_time, int memory_required) {
    if (process_count >= MAX_PROCESSES) {
        output("Process table full. Cannot create more.\n");
        return -1;
    }
    
    PCB new_process;
    new_process.pid = total_created_processes + 101;
    total_created_processes++;
    strcpy(new_process.name, name);
    new_process.priority = priority;
    new_process.burst_time = burst_time;
    new_process.memory_required = memory_required;
    new_process.arrival_time = arrival_counter++;
    new_process.waiting_time = 0;
    new_process.turnaround_time = 0;
    new_process.state = NEW;
    process_table[process_count++] = new_process;
    
    char msg[200];
    sprintf(msg, "Process %s created | PID: %d | Priority: %d | Memory: %d KB | State: NEW\n", 
            name, new_process.pid, priority, memory_required);
    output(msg);
    log_event(msg);
    return new_process.pid;
}

void create_process() {
    create_process_with_params("AMBULANCE", 1, 10, 100);
}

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

void change_state(int pid, ProcessState new_state) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            char msg[150];
            sprintf(msg, "Process %d state: %s -> %s\n", pid, 
                    state_to_string(process_table[i].state), state_to_string(new_state));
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

void terminate_process(int pid) {
    int target_index = -1;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) { target_index = i; break; }
    }
    if (target_index == -1) {
        char msg[100];
        sprintf(msg, "Process %d not found\n", pid);
        output(msg);
        return;
    }
    
    change_state(pid, TERMINATED);
    free_memory(pid);
    
    char msg[100];
    sprintf(msg, "Process %d terminated\n", pid);
    output(msg);
    log_event(msg);
    
    for (int i = target_index; i < process_count - 1; i++) {
        process_table[i] = process_table[i + 1];
    }
    process_count--;
}

void suspend_process(int pid) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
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

void resume_process(int pid) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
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

PCB* get_process_by_pid(int pid) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) return &process_table[i];
    }
    return NULL;
}