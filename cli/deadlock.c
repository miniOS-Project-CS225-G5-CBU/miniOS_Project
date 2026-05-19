#include <stdio.h>
#include "menus.h"
#include "deadlock.h"
#include "file_log.h"
#include "process.h"

/* ============================================================
 * GLOBAL VARIABLES
 * ============================================================ */

char resource_names[NUM_RESOURCES][20] = {"Vehicles", "Radios", "Medical Kits"};
int available[NUM_RESOURCES];
int allocation[MAX_PROCESSES][NUM_RESOURCES];
int max_need[MAX_PROCESSES][NUM_RESOURCES];

/* ============================================================
 * INITIALIZATION
 * ============================================================ */

/* Initialize resource pool: Vehicles=5, Radios=3, Medical Kits=4 */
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

/* ============================================================
 * SAFETY ALGORITHM (Banker's Algorithm)
 * ============================================================ */

/* Check if current allocation state is safe - returns 1 if safe, 0 if unsafe */
int is_safe_state() {
    int work[NUM_RESOURCES];
    int finish[MAX_PROCESSES];

    /* Initialize work = available, finish = false */
    for (int i = 0; i < NUM_RESOURCES; i++) work[i] = available[i];
    for (int i = 0; i < MAX_PROCESSES; i++) finish[i] = 0;

    /* Calculate need = max_need - allocation */
    int need[MAX_PROCESSES][NUM_RESOURCES];
    for (int i = 0; i < MAX_PROCESSES; i++) {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            need[i][j] = max_need[i][j] - allocation[i][j];
        }
    }

    /* Mark empty process slots as finished so safety loop skips them */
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

    /* Safety algorithm - find processes that can finish */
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

    /* If any process didn't finish, system is unsafe */
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (finish[i] == 0) return 0;
    }
    return 1;
}

/* ============================================================
 * RESOURCE REQUEST HANDLING
 * ============================================================ */

/* Request resources using Banker's Algorithm - validates and checks safety */
void request_resources(int pid, int request[]) {
    int proc_index = pid - 101;

    /* Validate PID range */
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) {
        printf("Error: PID %d is out of bounds.\n", pid);
        char log_msg[100];
        sprintf(log_msg, "Resource request failed | PID: %d | Reason: Out of bounds", pid);
        log_event(log_msg);
        PAUSE_SCREEN();
        CLEAR_SCREEN();
        return;
    }

    /* Verify process exists in process table */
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

    /* Check if max need has been declared - if not, prompt user */
    int max_set = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (max_need[proc_index][j] > 0) {
            max_set = 1;
            break;
        }
    }

    if (!max_set) {
        printf("\nProcess PID %d has not declared its maximum resource need yet.\n", pid);
        printf("Declare the maximum units this process will EVER need:\n");
        for (int j = 0; j < NUM_RESOURCES; j++) {
            printf("  Max %s: ", resource_names[j]);
            scanf("%d", &max_need[proc_index][j]);
        }
    }

    /* Calculate remaining need = max_need - allocation */
    int need[NUM_RESOURCES];
    for (int j = 0; j < NUM_RESOURCES; j++) {
        need[j] = max_need[proc_index][j] - allocation[proc_index][j];
    }

    /* Rule 1: Request cannot exceed declared maximum need */
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > need[j]) {
            printf("Error: Request exceeds maximum need for %s.\n", resource_names[j]);
            char log_msg[150];
            sprintf(log_msg, "Resource request failed | PID: %d | Reason: Exceeds max need for %s",
                    pid, resource_names[j]);
            log_event(log_msg);
            PAUSE_SCREEN();
            CLEAR_SCREEN();
            return;
        }
    }

    /* Rule 2: Request cannot exceed currently available resources */
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > available[j]) {
            printf("Error: Not enough %s available. Process must wait.\n", resource_names[j]);
            char log_msg[150];
            sprintf(log_msg, "Resource request failed | PID: %d | Reason: Not enough %s available",
                    pid, resource_names[j]);
            log_event(log_msg);
            PAUSE_SCREEN();
            CLEAR_SCREEN();
            return;
        }
    }

    /* Pretend to allocate the resources */
    for (int j = 0; j < NUM_RESOURCES; j++) {
        available[j]              -= request[j];
        allocation[proc_index][j] += request[j];
    }

    /* Check if pretend state is safe */
    if (is_safe_state()) {
        char log_msg[150];
        sprintf(log_msg, "Resource request granted | PID: %d | Vehicles: %d | Radios: %d | Kits: %d",
                pid, request[0], request[1], request[2]);
        log_event(log_msg);
        printf("Request granted. System is in a safe state.\n");
        PAUSE_SCREEN();
        CLEAR_SCREEN();
    } else {
        /* Unsafe - rollback the pretend allocation */
        for (int j = 0; j < NUM_RESOURCES; j++) {
            available[j]              += request[j];
            allocation[proc_index][j] -= request[j];
        }
        char log_msg[150];
        sprintf(log_msg, "Resource request denied | PID: %d | Reason: Would cause deadlock", pid);
        log_event(log_msg);
        printf("Request denied — granting this would cause a deadlock.\n");
        printf("Process PID %d must wait.\n", pid);
        PAUSE_SCREEN();
        CLEAR_SCREEN();
    }
}

/* ============================================================
 * RESOURCE RELEASE
 * ============================================================ */

/* Release all resources held by a process back to available pool */
void release_resources(int pid) {
    int proc_index = pid - 101;
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) return;

    /* Check if process is holding any resources */
    int holding = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (allocation[proc_index][j] > 0) {
            holding = 1;
            break;
        }
    }
    if (!holding) return;  /* No resources to release */

    /* Return all resources to available pool */
    for (int j = 0; j < NUM_RESOURCES; j++) {
        available[j] += allocation[proc_index][j];
        allocation[proc_index][j] = 0;
        max_need[proc_index][j] = 0;
    }
    
    char log_msg[150];
    sprintf(log_msg, "Resources Released | PID: %d returned to available pool", pid);
    log_event(log_msg);
    printf("Resources released from PID %d back to available pool.\n", pid);
}

/* ============================================================
 * DISPLAY FUNCTIONS
 * ============================================================ */

/* Display complete resource allocation table */
void display_resource_table() {
    if (process_count == 0) {
        printf("No processes in the system.\n");
        return;
    }

    printf("\n==================== RESOURCE ALLOCATION TABLE ====================\n");

    /* Allocation table - what each process currently holds */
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

    /* Max Need table - maximum claim per process */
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

    /* Remaining Need table - what each process still needs */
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

    /* Available resources and system state */
    printf("\n-- Available Resources --\n");
    printf("%-15s", "Available");
    for (int j = 0; j < NUM_RESOURCES; j++) printf("%-15d", available[j]);
    printf("\n");

    printf("\n--------------------------------------------------------------------\n");
    if (is_safe_state()) {
        printf("System State: SAFE\n");
    } else {
        printf("System State: UNSAFE — Deadlock risk detected\n");
    }
    printf("====================================================================\n");
}