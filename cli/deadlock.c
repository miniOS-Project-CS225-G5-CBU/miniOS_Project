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
            if ((process_table[k].pid - 101) == i) {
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
        if (finish[i] == 0) return 0;
    }
    return 1;
}

// ============================================================
// REQUEST RESOURCES
// ============================================================
void request_resources(int pid, int request[]) {
    // derive index directly from PID
    int proc_index = pid - 101;

    // validate range
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) {
        printf("Error: PID %d is out of bounds.\n", pid);
        char log_msg[100];
        sprintf(log_msg, "Resource request failed | PID: %d | Reason: Out of bounds", pid);
        log_event(log_msg);
        PAUSE_SCREEN();
        CLEAR_SCREEN();
        return;
    }

    // verify process exists in process_table
    int exists = 0;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            exists = 1;
            break;
        }
    }

    if (!exists) {
        printf("Error: Process PID %d not found.\n", pid);
        char log_msg[100];
        sprintf(log_msg, "Resource request failed | PID: %d | Reason: Process not found", pid);
        log_event(log_msg);
        PAUSE_SCREEN();
        CLEAR_SCREEN();
        return;
    }

    // check if max need has been declared yet
    int max_set = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (max_need[proc_index][j] > 0) {
            max_set = 1;
            break;
        }
    }

    // if not set yet prompt user to declare it
    if (!max_set) {
        printf("\nProcess PID %d has not declared its maximum resource need yet.\n", pid);
        printf("Declare the maximum units this process will EVER need:\n");
        for (int j = 0; j < NUM_RESOURCES; j++) {
            printf("  Max %s: ", resource_names[j]);
            scanf("%d", &max_need[proc_index][j]);
        }
    }

    // calculate need = max_need - allocation
    int need[NUM_RESOURCES];
    for (int j = 0; j < NUM_RESOURCES; j++) {
        need[j] = max_need[proc_index][j] - allocation[proc_index][j];
    }

    // step 1 — check if request exceeds need
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > need[j]) {
            printf("Error: Request exceeds maximum need for %s.\n", resource_names[j]);
            char log_msg[150];
            sprintf(log_msg,
                    "Resource request failed | PID: %d | Reason: Exceeds max need for %s",
                    pid, resource_names[j]);
            log_event(log_msg);
            PAUSE_SCREEN();
            CLEAR_SCREEN();
            return;
        }
    }

    // step 2 — check if request exceeds available
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > available[j]) {
            printf("Error: Not enough %s available. Process must wait.\n", resource_names[j]);
            char log_msg[150];
            sprintf(log_msg,
                    "Resource request failed | PID: %d | Reason: Not enough %s available",
                    pid, resource_names[j]);
            log_event(log_msg);
            PAUSE_SCREEN();
            CLEAR_SCREEN();
            return;
        }
    }

    // step 3 — pretend to grant
    for (int j = 0; j < NUM_RESOURCES; j++) {
        available[j]              -= request[j];
        allocation[proc_index][j] += request[j];
    }

    // step 4 — run safety check
    if (is_safe_state()) {
        char log_msg[150];
        sprintf(log_msg,
                "Resource request granted | PID: %d | Vehicles: %d | Radios: %d | Kits: %d",
                pid, request[0], request[1], request[2]);
        log_event(log_msg);
        printf("Request granted. System is in a safe state.\n");
        PAUSE_SCREEN();
        CLEAR_SCREEN();
    } else {
        // roll back
        for (int j = 0; j < NUM_RESOURCES; j++) {
            available[j]              += request[j];
            allocation[proc_index][j] -= request[j];
        }
        char log_msg[150];
        sprintf(log_msg,
                "Resource request denied | PID: %d | Reason: Would cause deadlock",
                pid);
        log_event(log_msg);
        printf("Request denied — granting this would cause a deadlock.\n");
        printf("Process PID %d must wait.\n", pid);
        PAUSE_SCREEN();
        CLEAR_SCREEN();
    }
}
// ============================================================
// DISPLAY RESOURCE TABLE
// ===========================================================
void release_resources(int pid){
    int proc_index = pid - 101;
    if(proc_index < 0 || proc_index >= MAX_PROCESSES) return;

    // check if this process is holding anything
    int holding = 0;
    for (int j = 0; j < NUM_RESOURCES; j++){
        if (allocation[proc_index][j] > 0){
            holding = 1;
            break;
        }
    }
    if(!holding) return; // process had no resources - nothing to release

    // release all resources back to available
    for(int j = 0; j < NUM_RESOURCES; j++){
        available[j] += allocation[proc_index][j];
        allocation[proc_index][j] = 0;
        max_need[proc_index][j] = 0;
    }
    char log_msg[150];
    sprintf(log_msg, "Resources Released | PID: %d | Vehicles: %d | Radios: %d | Medical Kits: %d returned to available",
                    pid,
                    allocation[proc_index][0],
                    allocation[proc_index][1],
                    allocation[proc_index][2]);
    log_event(log_msg);

    printf("Resources released from PID %d back to available pool.\n", pid);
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
        int idx = process_table[i].pid - 101;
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
        int idx = process_table[i].pid - 101;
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
        int idx = process_table[i].pid - 101;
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
        printf("System State: UNSAFE — Deadlock risk detected\n");
    }
    printf("====================================================================\n");
}