#ifndef DEADLOCK_H
#define DEADLOCK_H
#include "process.h"

#define NUM_RESOURCES 3
#define MAX_INSTANCES 5

extern char resource_names[NUM_RESOURCES][20];
extern int available[NUM_RESOURCES];
extern int allocation[MAX_PROCESSES][NUM_RESOURCES];
extern int max_need[MAX_PROCESSES][NUM_RESOURCES];

// Callback for GUI output
void set_deadlock_output_callback(void (*callback)(const char*));

void init_resources();
int request_resources(int pid, int request[]);
int set_max_need(int pid, int max_vehicles, int max_radios, int max_kits);
void release_resources(int pid);
int is_safe_state();
void display_resource_table();  // Now outputs via callback
int get_available_resources(int resource_index);
int get_allocation(int pid, int resource_index);

#endif