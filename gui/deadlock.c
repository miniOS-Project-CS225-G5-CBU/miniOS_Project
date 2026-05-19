#include <stdio.h>
#include <string.h>
#include "deadlock.h"
#include "file_log.h"
#include "process.h"

// Human-readable resource names
char resource_names[NUM_RESOURCES][20] = {"Vehicles", "Radios", "Medical Kits"};

// Current resource availability
int available[NUM_RESOURCES];

// Current allocations: allocation[process_index][resource_type]
int allocation[MAX_PROCESSES][NUM_RESOURCES];

// Maximum needs: max_need[process_index][resource_type]
int max_need[MAX_PROCESSES][NUM_RESOURCES];

// Output callback (NULL = use printf)
static void (*output_callback)(const char*) = NULL;

// Set the output callback function
void set_deadlock_output_callback(void (*callback)(const char*)) {
    output_callback = callback;
}

// Internal output function - routes to callback or stdout
static void output(const char* msg) {
    if (output_callback) {
        output_callback(msg);
    } else {
        printf("%s", msg);
    }
}

// Initialize resources: Vehicles=5, Radios=3, Medical Kits=4
void init_resources() {
    int initial[NUM_RESOURCES] = {5, 3, 4};
    for (int i = 0; i < NUM_RESOURCES; i++) {
        available[i] = initial[i];
    }
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            allocation[i][j] = 0;
            max_need[i][j] = 0;
        }
    }
    
    log_event("Deadlock Handling module initialized");
    char msg[100];
    sprintf(msg, "Resources initialized: Vehicles=5 Radios=3 Medical Kits=4\n");
    output(msg);
}

// Check if system is in a safe state (Banker's Algorithm)
// Returns 1 if safe, 0 if unsafe (deadlock possible)
int is_safe_state() {
    int work[NUM_RESOURCES];
    int finish[MAX_PROCESSES];
    
    // Initialize work = available
    for (int i = 0; i < NUM_RESOURCES; i++) {
        work[i] = available[i];
    }
    
    // Initialize finish flags
    for (int i = 0; i < MAX_PROCESSES; i++) {
        finish[i] = 0;
    }
    
    // Calculate need = max_need - allocation
    int need[MAX_PROCESSES][NUM_RESOURCES];
    for (int i = 0; i < MAX_PROCESSES; i++) {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            need[i][j] = max_need[i][j] - allocation[i][j];
        }
    }
    
    // Mark non-existent processes as finished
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
    
    // Find processes that can finish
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
    
    // If any process didn't finish, system is unsafe
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (finish[i] == 0) return 0;
    }
    return 1;
}

// Request resources for a process
// Returns 0 on success, negative error code on failure
int request_resources(int pid, int request[]) {
    int proc_index = pid - 101;
    
    // Validate PID
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) return -1;
    
    // Check if process exists
    int exists = 0;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            exists = 1;
            break;
        }
    }
    if (!exists) return -2;
    
    // Check if max need is set
    int max_set = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (max_need[proc_index][j] > 0) {
            max_set = 1;
            break;
        }
    }
    if (!max_set) return -3;
    
    // Calculate remaining need
    int need[NUM_RESOURCES];
    for (int j = 0; j < NUM_RESOURCES; j++) {
        need[j] = max_need[proc_index][j] - allocation[proc_index][j];
    }
    
    // Check if request exceeds need
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > need[j]) return -4;
    }
    
    // Check if request exceeds available
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > available[j]) return -5;
    }
    
    // Try to allocate (pretend)
    for (int j = 0; j < NUM_RESOURCES; j++) {
        available[j] -= request[j];
        allocation[proc_index][j] += request[j];
    }
    
    // Check if safe
    if (is_safe_state()) {
        char msg[150];
        sprintf(msg, "Request granted | PID: %d | V:%d R:%d K:%d\n", 
                pid, request[0], request[1], request[2]);
        output(msg);
        log_event(msg);
        return 0;
    } else {
        // Rollback if unsafe
        for (int j = 0; j < NUM_RESOURCES; j++) {
            available[j] += request[j];
            allocation[proc_index][j] -= request[j];
        }
        return -6;
    }
}

// Set maximum resource needs for a process
int set_max_need(int pid, int max_vehicles, int max_radios, int max_kits) {
    int proc_index = pid - 101;
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) return -1;
    
    max_need[proc_index][0] = max_vehicles;
    max_need[proc_index][1] = max_radios;
    max_need[proc_index][2] = max_kits;
    
    char msg[100];
    sprintf(msg, "Max need set for PID %d: V=%d R=%d K=%d\n", 
            pid, max_vehicles, max_radios, max_kits);
    output(msg);
    log_event(msg);
    return 0;
}

// Release all resources held by a process
void release_resources(int pid) {
    int proc_index = pid - 101;
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) return;
    
    // Check if holding any resources
    int holding = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (allocation[proc_index][j] > 0) holding = 1;
    }
    if (!holding) return;
    
    // Release all resources
    for (int j = 0; j < NUM_RESOURCES; j++) {
        available[j] += allocation[proc_index][j];
        allocation[proc_index][j] = 0;
        max_need[proc_index][j] = 0;
    }
    
    char msg[100];
    sprintf(msg, "Resources released from PID %d\n", pid);
    output(msg);
    log_event(msg);
}

// Display resource allocation table
void display_resource_table() {
    if (process_count == 0) {
        output("No processes in the system.\n");
        return;
    }
    
    char line[256];
    output("\n=== RESOURCE ALLOCATION ===\n\n");
    
    // Show current allocations
    output("ALLOCATION (Currently Holding):\n");
    sprintf(line, "%-15s %-10s %-8s %-12s\n", "Process", "Vehicles", "Radios", "Kits");
    output(line);
    output("-------------------------------------------\n");
    
    for (int i = 0; i < process_count; i++) {
        int idx = process_table[i].pid - 101;
        sprintf(line, "%-15s %-10d %-8d %-12d\n", process_table[i].name,
                allocation[idx][0], allocation[idx][1], allocation[idx][2]);
        output(line);
    }
    
    // Show maximum needs
    output("\nMAXIMUM NEED:\n");
    sprintf(line, "%-15s %-10s %-8s %-12s\n", "Process", "Vehicles", "Radios", "Kits");
    output(line);
    output("-------------------------------------------\n");
    
    for (int i = 0; i < process_count; i++) {
        int idx = process_table[i].pid - 101;
        sprintf(line, "%-15s %-10d %-8d %-12d\n", process_table[i].name,
                max_need[idx][0], max_need[idx][1], max_need[idx][2]);
        output(line);
    }
    
    // Show remaining needs
    output("\nREMAINING NEED:\n");
    sprintf(line, "%-15s %-10s %-8s %-12s\n", "Process", "Vehicles", "Radios", "Kits");
    output(line);
    output("-------------------------------------------\n");
    
    for (int i = 0; i < process_count; i++) {
        int idx = process_table[i].pid - 101;
        sprintf(line, "%-15s %-10d %-8d %-12d\n", process_table[i].name,
                max_need[idx][0] - allocation[idx][0],
                max_need[idx][1] - allocation[idx][1],
                max_need[idx][2] - allocation[idx][2]);
        output(line);
    }
    
    // Show available resources and safety status
    sprintf(line, "\nAVAILABLE: Vehicles=%d | Radios=%d | Kits=%d\n", 
            available[0], available[1], available[2]);
    output(line);
    sprintf(line, "SYSTEM STATE: %s\n\n", 
            is_safe_state() ? "SAFE" : "UNSAFE - Deadlock Risk");
    output(line);
}