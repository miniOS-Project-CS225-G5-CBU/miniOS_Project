#include <stdio.h>
#include <string.h>
#include "deadlock.h"
#include "file_log.h"
#include "process.h"

char resource_names[NUM_RESOURCES][20] = {"Vehicles", "Radios", "Medical Kits"};
int available[NUM_RESOURCES];
int allocation[MAX_PROCESSES][NUM_RESOURCES];
int max_need[MAX_PROCESSES][NUM_RESOURCES];

static void (*output_callback)(const char*) = NULL;

void set_deadlock_output_callback(void (*callback)(const char*)) {
    output_callback = callback;
}

static void output(const char* msg) {
    if (output_callback) {
        output_callback(msg);
    } else {
        printf("%s", msg);
    }
}

void init_resources() {
    int initial[NUM_RESOURCES] = {5, 3, 4};
    for (int i = 0; i < NUM_RESOURCES; i++) available[i] = initial[i];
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

int is_safe_state() {
    int work[NUM_RESOURCES];
    int finish[MAX_PROCESSES];
    for (int i = 0; i < NUM_RESOURCES; i++) work[i] = available[i];
    for (int i = 0; i < MAX_PROCESSES; i++) finish[i] = 0;
    
    int need[MAX_PROCESSES][NUM_RESOURCES];
    for (int i = 0; i < MAX_PROCESSES; i++) {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            need[i][j] = max_need[i][j] - allocation[i][j];
        }
    }
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        int found = 0;
        for (int k = 0; k < process_count; k++) {
            if ((process_table[k].pid - 101) == i) { found = 1; break; }
        }
        if (!found) finish[i] = 1;
    }
    
    int found;
    do {
        found = 0;
        for (int i = 0; i < MAX_PROCESSES; i++) {
            if (finish[i] == 0) {
                int can_allocate = 1;
                for (int j = 0; j < NUM_RESOURCES; j++) {
                    if (need[i][j] > work[j]) { can_allocate = 0; break; }
                }
                if (can_allocate) {
                    for (int j = 0; j < NUM_RESOURCES; j++) work[j] += allocation[i][j];
                    finish[i] = 1;
                    found = 1;
                }
            }
        }
    } while (found);
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (finish[i] == 0) return 0;
    }
    return 1;
}

int request_resources(int pid, int request[]) {
    int proc_index = pid - 101;
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) return -1;
    
    int exists = 0;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) { exists = 1; break; }
    }
    if (!exists) return -2;
    
    int max_set = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (max_need[proc_index][j] > 0) { max_set = 1; break; }
    }
    if (!max_set) return -3;
    
    int need[NUM_RESOURCES];
    for (int j = 0; j < NUM_RESOURCES; j++) need[j] = max_need[proc_index][j] - allocation[proc_index][j];
    
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > need[j]) return -4;
    }
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (request[j] > available[j]) return -5;
    }
    
    for (int j = 0; j < NUM_RESOURCES; j++) {
        available[j] -= request[j];
        allocation[proc_index][j] += request[j];
    }
    
    if (is_safe_state()) {
        char msg[150];
        sprintf(msg, "Request granted | PID: %d | V:%d R:%d K:%d\n", pid, request[0], request[1], request[2]);
        output(msg);
        log_event(msg);
        return 0;
    } else {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            available[j] += request[j];
            allocation[proc_index][j] -= request[j];
        }
        return -6;
    }
}

int set_max_need(int pid, int max_vehicles, int max_radios, int max_kits) {
    int proc_index = pid - 101;
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) return -1;
    max_need[proc_index][0] = max_vehicles;
    max_need[proc_index][1] = max_radios;
    max_need[proc_index][2] = max_kits;
    char msg[100];
    sprintf(msg, "Max need set for PID %d: V=%d R=%d K=%d\n", pid, max_vehicles, max_radios, max_kits);
    output(msg);
    log_event(msg);
    return 0;
}

void release_resources(int pid) {
    int proc_index = pid - 101;
    if (proc_index < 0 || proc_index >= MAX_PROCESSES) return;
    int holding = 0;
    for (int j = 0; j < NUM_RESOURCES; j++) {
        if (allocation[proc_index][j] > 0) holding = 1;
    }
    if (!holding) return;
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

void display_resource_table() {
    if (process_count == 0) {
        output("No processes in the system.\n");
        return;
    }
    
    char line[256];
    output("\n=== RESOURCE ALLOCATION ===\n\n");
    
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
    
    sprintf(line, "\nAVAILABLE: Vehicles=%d | Radios=%d | Kits=%d\n", available[0], available[1], available[2]);
    output(line);
    sprintf(line, "SYSTEM STATE: %s\n\n", is_safe_state() ? "SAFE" : "UNSAFE - Deadlock Risk");
    output(line);
}

int get_available_resources(int resource_index) {
    if (resource_index >= 0 && resource_index < NUM_RESOURCES) return available[resource_index];
    return -1;
}

int get_allocation(int pid, int resource_index) {
    int proc_index = pid - 101;
    if (proc_index >= 0 && proc_index < MAX_PROCESSES && resource_index >= 0 && resource_index < NUM_RESOURCES)
        return allocation[proc_index][resource_index];
    return -1;
}