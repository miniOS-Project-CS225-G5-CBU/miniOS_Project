#ifndef DEADLOCK_H
#define DEADLOCK_H
#include "process.h"

#define NUM_RESOURCES 3 // Example: 3 types of resources vehicles, radios, medical kits
#define MAX_INSTANCES 5   // Max instances per resource type

//Resource names for display purposes
extern char resource_names[NUM_RESOURCES][20];

// Available units of each resource type
extern int available[NUM_RESOURCES];

// Reason for unsafe state
extern char unsafe_reason[256];

// How much each process has currently been allocated
// allocation[pid][resource_type] = units allocated
extern int allocation[MAX_PROCESSES][NUM_RESOURCES];

// Maximum units each process may need
// max_need[pid][resource_type] = max units process may request
extern int max_need[MAX_PROCESSES][NUM_RESOURCES];

// Function prototypes
void init_resources();
void request_resources(int pid, int request[]);
int try_request_resources(int pid, int request[]);
void set_max_need(int pid, int need[]);
// void release_resources(int pid, int release[]);
int is_safe_state();
void display_resource_table();

#endif