#ifndef DEADLOCK_H
#define DEADLOCK_H

#include "process.h"

#define NUM_RESOURCES 3
#define MAX_INSTANCES 5

// Resource type names: Vehicles, Radios, Medical Kits
extern char resource_names[NUM_RESOURCES][20];

// Current available resources
extern int available[NUM_RESOURCES];

// Currently allocated resources per process
extern int allocation[MAX_PROCESSES][NUM_RESOURCES];

// Maximum resources each process may request
extern int max_need[MAX_PROCESSES][NUM_RESOURCES];

// Set callback for GUI output
void set_deadlock_output_callback(void (*callback)(const char*));

// Initialize all resources (start with Vehicles=5, Radios=3, Kits=4)
void init_resources(void);

// Request resources using Banker's Algorithm
// Returns: 0=success, -1=invalid PID, -2=process not found, -3=max need not set,
//          -4=exceeds max need, -5=insufficient resources, -6=would cause deadlock
int request_resources(int pid, int request[]);

// Set maximum resource needs for a process (call before requesting)
int set_max_need(int pid, int max_vehicles, int max_radios, int max_kits);

// Release all resources held by a process
void release_resources(int pid);

// Check if current system state is safe (1=safe, 0=deadlock risk)
int is_safe_state(void);

// Display resource allocation table
void display_resource_table(void);

// Get available count for a resource type (0=Vehicles,1=Radios,2=Kits)
int get_available_resources(int resource_index);

// Get allocated amount for a process and resource
int get_allocation(int pid, int resource_index);

#endif