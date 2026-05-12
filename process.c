#include "process.h"
#include "file_log.h"
#include "menus.h"
#include "memory.h"
#include <string.h>
#include "deadlock.h"

PCB process_table[MAX_PROCESSES]; // Array to store process control blocks
int process_count = 0; // Tracks the number of processes in the system
int total_created_processes = 0; // Tracks total processes created for unique PID assignment
int arrival_counter = 0;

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

void create_process(){
    PCB new_process;
    
    if (process_count >= MAX_PROCESSES) {
        printf(RED"Emergency table full. Cannot add more.\n"RST);
        return;
    }
    
    CLEAR_SCREEN();
    new_process.pid = total_created_processes + 101;
    total_created_processes++;

    printf("Choose an Emergency task:\n");
    printf("1. AMBULANCE \n2. POLICE UNIT \n3. FIRE BRIGADE\n");
    int name_choice = validateInput(1, 3);
    if(name_choice == 1) strcpy(new_process.name, "AMBULANCE");
    else if(name_choice == 2) strcpy(new_process.name, "POLICE UNIT");
    else if(name_choice == 3) strcpy (new_process.name, "FIRE BRIGADE");
    
    new_process.priority = getPositiveInt(1, 3, "Enter Priority level [1 = Highest, 3 = Lowest]: ");
    new_process.burst_time = getPositiveInt(1, 100, "Enter response time (ms): ");
    new_process.memory_required = getPositiveInt(1, 2046, "Enter required memory(KB): ");
    
    new_process.arrival_time = arrival_counter;
    new_process.waiting_time = 0;
    new_process.turnaround_time = 0;

    // Check if memory and other resources are allocated before making it READY
    if (alloc_memory(new_process.pid, new_process.memory_required) != -1) {
        init_page_table(new_process.pid);
        new_process.state = READY;
    } else {
        printf(RED "Resource allocation failed for PID %d. Process marked as NEW.\n" RST, new_process.pid);
        new_process.state = NEW;
    }

    process_table[process_count] = new_process;           
    process_count++;
    arrival_counter++;


    //Log the creation
    char log_msg[150];
    sprintf(log_msg, "Process %s created | PID: %d | Priority: %d | Burst Time: %d ms | Memory: %d KB", new_process.name, new_process.pid, new_process.priority, new_process.burst_time, new_process.memory_required);
    log_event(log_msg);

    printf(GRN"\nTask %s created successfully with PID %d. \n"RST, new_process.name, new_process.pid);
    printf("\nTotal emergencies created: %d\n", process_count);
    usleep(1000000);
    CLEAR_SCREEN();
}

void display_process_table(){
    if (process_count == 0){
        printf(RED"\nNo processes in the system.\n"RST);
        return;
    }

    printf("\n======================== PROCESS TABLE ===========================\n");
    printf("%-5s %-15s %-10s %-8s %-12s %-10s\n",
           "PID",
           "Name",
           "Priority",
           "Burst",
           "Memory(KB)",
           "State");
    printf("-------------------------------------------------------------------\n");

    for (int i = 0; i < process_count; i++){
        printf("%-5d %-15s %-10d %-8d %-12d %-10s\n",
            process_table[i].pid,
            process_table[i].name,
            process_table[i].priority,
            process_table[i].burst_time,
            process_table[i].memory_required,
           state_to_string(process_table[i].state));
        printf("==================================================================\n");
    }
    printf("Total processes: %d / %d\n", process_count, MAX_PROCESSES);
}

void change_state(int pid, ProcessState new_state) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            char log_msg[150];
            sprintf(log_msg, "Process %s state changed: %s -> %s",
                    process_table[i].name,
                    state_to_string(process_table[i].state),
                    state_to_string(new_state));
            log_event(log_msg);

            process_table[i].state = new_state;
            printf("Process %d changed to state %s\n", pid, state_to_string(new_state));
            return;
        }
    }
    printf(RED"Process with PID %d not found.\n"RST, pid);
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
        printf(RED"Error: No process found with PID %d.\n"RST, pid);
        return;
    }

    if (process_table[target_index].state == TERMINATED) {
        printf(RED"Process %d is already terminated.\n"RST, pid);
        return;
    }

    change_state(pid, TERMINATED);
    free_memory(pid);
    release_resources(pid);

    char log_msg[100];
    sprintf(log_msg, "Process PID %d terminated | Memory freed: %d KB", pid, memory_to_free);
    log_event(log_msg);

    for (int i = target_index; i < process_count - 1; i++) {
        process_table[i] = process_table[i + 1];
    }

    process_count--;
    printf(GRN"Success: Process %d has been terminated.\n"RST, pid);
    usleep(1000000);
    CLEAR_SCREEN();
}

void suspend_process(int pid) {
    CLEAR_SCREEN();
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            if (process_table[i].state == WAITING) {
                printf(RED"Process %d is already suspended.\n"RST, pid);
                char log_msg[100];
                sprintf(log_msg, "Suspension Failed | PID: %d | Reason: Already suspended", pid);
                log_event(log_msg);
                return;
            }
            if (process_table[i].state == TERMINATED) {
                printf(RED"Process %d is terminated and cannot be suspended.\n"RST, pid);
                char log_msg[100];
                sprintf(log_msg, "Suspension Failed | PID: %d | Reason: Process terminated", pid);
                log_event(log_msg);
                return;
            }
            change_state(pid, WAITING);
            printf(GRN"Process %d suspended successfully.\n"RST, pid);
            usleep(1000000);
            CLEAR_SCREEN();
            return;
        }
    }
    printf(RED"Error: Process %d not found.\n"RST, pid);
}

void resume_process(int pid) {
    CLEAR_SCREEN();
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            if (process_table[i].state != WAITING) {
                printf(RED"Error: Process %d is not suspended.\n"RST, pid);
                return;
            }
            change_state(pid, READY);
            printf(GRN"Process %d resumed successfully.\n"RST, pid);
            usleep(1000000);
            CLEAR_SCREEN();
            return;
        }
    }
    printf(RED"Error: Process %d not found.\n"RST, pid);
}