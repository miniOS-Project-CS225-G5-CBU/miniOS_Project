#include <stdio.h>
#include "menus.h"
#include "deadlock.h"
#include "file_log.h"
#include "process.h"

// ============================================================
// Global resource tracking arrays
// ============================================================
char resource_names[NUM_RESOURCES][20] = {"Vehicles", "Radios", "Medical Kits"};
int  available[NUM_RESOURCES];
int  allocation[MAX_PROCESSES][NUM_RESOURCES];
int  max_need[MAX_PROCESSES][NUM_RESOURCES];
char unsafe_reason[256] = "";

// ============================================================
// INIT RESOURCES
// ============================================================
void init_resources() {
    int initial[NUM_RESOURCES] = {5, 3, 4};

    for (int i = 0; i < NUM_RESOURCES; i++) {
        available[i] = initial[i];
    }

    for (int i = 0; i < MAX_PROCESSES; i++) {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            allocation[i][j] = 0;
            max_need[i][j]   = 0;
        }
    }

    log_event("Deadlock Handling module initialized | Vehicles=5 | Radios=3 | Medical Kits=4");
    printf("Resource pool initialized.\n");
    printf("Available: Vehicles=%d | Radios=%d | Medical Kits=%d\n",
           available[0], available[1], available[2]);
}

// ============================================================
// IS SAFE STATE
// Banker's Algorithm safety check
// Returns 1 if safe, 0 if unsafe
// ============================================================
int is_safe_state() {
    int work[NUM_RESOURCES];
    int finish[MAX_PROCESSES];

    for (int i = 0; i < NUM_RESOURCES; i++) work[i] = available[i];
    for (int i = 0; i < MAX_PROCESSES; i++) finish[i] = 0;

    // calculate need
    int need[MAX_PROCESSES][NUM_RESOURCES];
    for (int i = 0; i < MAX_PROCESSES; i++) {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            need[i][j] = max_need[i][j] - allocation[i][j];
        }
    }

    // mark empty slots as already finished so safety loop skips them
    for (int i = 0; i < MAX_PROCESSES; i++) {
        int found = 0;
        for (int k = 0; k < process_count; k++) {
            if (PID_TO_INDEX(process_table[k].pid) == i) {
                found = 1;
                break;
            }
        }
        if (!found) finish[i] = 1;
    }

    // safety algorithm loop
    int found;
    do {
        found = 0;
        for (int i = 0; i < MAX_PROCESSES; i++) {
            if (finish[i] == 0) {
                int can_allocate = 1;
                for (int j = 0; j < NUM_RESOURCES; j++) {
                    if (need[i][j] > work[j]) {
                        can_allocate = 0;
                        break;
                    }
                }
                if (can_allocate) {
                    for (int j = 0; j < NUM_RESOURCES; j++) {
                        work[j] += allocation[i][j];
                    }
                    finish[i] = 1;
                    found = 1;
                }
            }
        }
    } while (found);

    // check if all processes finished
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (finish[i] == 0) {
            for (int k = 0; k < process_count; k++) {
                if (PID_TO_INDEX(process_table[k].pid) == i) {
                    for (int j = 0; j < NUM_RESOURCES; j++) {
                        if (need[i][j] > work[j]) {
                            snprintf(unsafe_reason, sizeof(unsafe_reason), "%s needs %d %s (only %d %s avail)", 
                                process_table[k].name, need[i][j], resource_names[j], work[j], resource_names[j]);
                            return 0;
                        }
                    }
                }
            }
            snprintf(unsafe_reason, sizeof(unsafe_reason), "Deadlock risk detected");
            return 0;
        }
    }
    return 1;
}

// ============================================================
// SET MAX NEED (called by GUI at process creation)
// ============================================================
void set_max_need(int pid, int need[]) {
    int proc_index = PID_TO_INDEX(pid);
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) return;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        max_need[proc_index][j] = need[j];
    }
}

// ============================================================
// TRY REQUEST RESOURCES (non-blocking, used by GUI)
// Returns: 1 = granted (safe), 0 = denied (would deadlock), -1 = error
// ============================================================
int try_request_resources(int pid, int request[]) {
    int proc_index = PID_TO_INDEX(pid);

    if (proc_index < 0 || proc_index >= MAX_PROCESSES) {
        error_output("Error: PID %d is out of bounds.\n", pid);
        log_event("Resource request failed: PID out of bounds");
        return -1;
    }

    int exists = 0;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) { exists = 1; break; }
    }
    if (!exists) {
        error_output("Error: Process PID %d not found.\n", pid);
        log_event("Resource request failed: Process not found");
        return -1;
    }

    int max_set = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (max_need[proc_index][j] > 0) { max_set = 1; break; }
    }
    if (!max_set) {
        error_output("Error: Max need not declared for PID %d.\n", pid);
        log_event("Resource request failed: Max need not declared");
        return -1;
    }

    int need[NUM_RESOURCES];
    for (int j = 0; j < NUM_RESOURCES; j++) {
        need[j] = max_need[proc_index][j] - allocation[proc_index][j];
    }

    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > need[j]) {
            error_output("Error: Request exceeds maximum need for %s.\n", resource_names[j]);
            char log_msg[150];
            snprintf(log_msg, sizeof(log_msg), "Resource request failed | PID: %d | Exceeds max need for %s", pid, resource_names[j]);
            log_event(log_msg);
            return -1;
        }
    }

    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > available[j]) {
            error_output("Error: Not enough %s available.\n", resource_names[j]);
            char log_msg[150];
            snprintf(log_msg, sizeof(log_msg), "Resource request failed | PID: %d | Not enough %s available", pid, resource_names[j]);
            log_event(log_msg);
            return 0;
        }
    }

    for (int j = 0; j < NUM_RESOURCES; j++) {
        available[j]              -= request[j];
        allocation[proc_index][j] += request[j];
    }

    if (is_safe_state()) {
        char log_msg[150];
        snprintf(log_msg, sizeof(log_msg), "Resource request granted | PID: %d | Vehicles: %d | Radios: %d | Kits: %d",
                pid, request[0], request[1], request[2]);
        log_event(log_msg);
        return 1;
    } else {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            available[j]              += request[j];
            allocation[proc_index][j] -= request[j];
        }
        error_output("Error: Granting request for PID %d would cause deadlock.\n", pid);
        char log_msg[150];
        snprintf(log_msg, sizeof(log_msg), "Resource request denied | PID: %d | Would cause deadlock", pid);
        log_event(log_msg);
        return 0;
    }
}

// ============================================================
// REQUEST RESOURCES (console version with blocking I/O)
// ============================================================
void release_all_resources(int pid) {
    int proc_index = PID_TO_INDEX(pid);
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) {
        char log_msg[150];
        snprintf(log_msg, sizeof(log_msg), "Attempt to release resources failed: PID %d out of bounds", pid);
        log_event(log_msg);
        return;
    }

    int released[NUM_RESOURCES];
    for (int j = 0; j < NUM_RESOURCES; j++) {
        released[j] = allocation[proc_index][j];
        available[j] += allocation[proc_index][j];
        allocation[proc_index][j] = 0;
        max_need[proc_index][j] = 0;
    }

    char log_msg[150];
    snprintf(log_msg, sizeof(log_msg), "All resources released for PID %d | Vehicles: %d | Radios: %d | Kits: %d",
            pid, released[0], released[1], released[2]);
    log_event(log_msg);
}

void request_resources(int pid, int request[]) {
    int proc_index = PID_TO_INDEX(pid);

    if (proc_index < 0 || proc_index >= MAX_PROCESSES) {
        error_output("Error: PID %d is out of bounds.\n", pid);
        log_event("Resource request failed: PID out of bounds");
        PAUSE_SCREEN(); CLEAR_SCREEN();
        return;
    }

    int exists = 0;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) { exists = 1; break; }
    }
    if (!exists) {
        error_output("Error: Process PID %d not found.\n", pid);
        log_event("Resource request failed: Process not found");
        PAUSE_SCREEN(); CLEAR_SCREEN();
        return;
    }

    int max_set = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (max_need[proc_index][j] > 0) { max_set = 1; break; }
    }
    if (!max_set) {
        printf("\nProcess PID %d has not declared its maximum resource need yet.\n", pid);
        printf("Declare the maximum units this process will EVER need:\n");
        for (int j = 0; j < NUM_RESOURCES; j++) {
            printf("  Max %s: ", resource_names[j]);
            scanf("%d", &max_need[proc_index][j]);
        }
    }

    int result = try_request_resources(pid, request);

    if (result == 1) {
        printf("Request granted. System is in a safe state.\n");
    } else if (result == 0) {
        printf("Request denied - granting this would cause a deadlock.\n");
        printf("Process PID %d must wait.\n", pid);
    }
    PAUSE_SCREEN();
    CLEAR_SCREEN();
}

// ============================================================
// DISPLAY RESOURCE TABLE
// ============================================================
void display_resource_table() {
    if (process_count == 0) {
        printf("No processes in the system.\n");
        return;
    }

    printf("\n==================== RESOURCE ALLOCATION TABLE ====================\n");

    // allocation table
    printf("\n-- Allocation (currently holding) --\n");
    printf("%-15s", "Process");
    for (int j = 0; j < NUM_RESOURCES; j++) printf("%-15s", resource_names[j]);
    printf("\n");
    for (int i = 0; i < process_count; i++) {
        int idx = PID_TO_INDEX(process_table[i].pid);
        printf("%-15s", process_table[i].name);
        for (int j = 0; j < NUM_RESOURCES; j++) {
            printf("%-15d", allocation[idx][j]);
        }
        printf("\n");
    }

    // max need table
    printf("\n-- Maximum Need --\n");
    printf("%-15s", "Process");
    for (int j = 0; j < NUM_RESOURCES; j++) printf("%-15s", resource_names[j]);
    printf("\n");
    for (int i = 0; i < process_count; i++) {
        int idx = PID_TO_INDEX(process_table[i].pid);
        printf("%-15s", process_table[i].name);
        for (int j = 0; j < NUM_RESOURCES; j++) {
            printf("%-15d", max_need[idx][j]);
        }
        printf("\n");
    }

    // remaining need table
    printf("\n-- Remaining Need (Max - Allocated) --\n");
    printf("%-15s", "Process");
    for (int j = 0; j < NUM_RESOURCES; j++) printf("%-15s", resource_names[j]);
    printf("\n");
    for (int i = 0; i < process_count; i++) {
        int idx = PID_TO_INDEX(process_table[i].pid);
        printf("%-15s", process_table[i].name);
        for (int j = 0; j < NUM_RESOURCES; j++) {
            printf("%-15d", max_need[idx][j] - allocation[idx][j]);
        }
        printf("\n");
    }

    // available row
    printf("\n-- Available Resources --\n");
    printf("%-15s", "Available");
    for (int j = 0; j < NUM_RESOURCES; j++) printf("%-15d", available[j]);
    printf("\n");

    // system state
    printf("\n--------------------------------------------------------------------\n");
    if (is_safe_state()) {
        printf("System State: SAFE\n");
    } else {
        printf("System State: UNSAFE — %s\n", unsafe_reason);
    }
    printf("====================================================================\n");
}

int has_all_resources(int pid) {
    int idx = PID_TO_INDEX(pid);
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (allocation[idx][i] < max_need[idx][i]) {
            return 0;  // Not all resources allocated
        }
    }
    return 1;  // All resources fully allocated
}