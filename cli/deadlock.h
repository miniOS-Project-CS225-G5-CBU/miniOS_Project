#ifndef DEADLOCK_H
#define DEADLOCK_H

#include "process.h"

/* ============================================================
 * CONSTANTS
 * ============================================================ */

#define NUM_RESOURCES 3     /* Vehicle, Radios, Medical Kits */
#define MAX_INSTANCES 5      /* Max instances per resource type */

/* ============================================================
 * GLOBAL VARIABLES
 * ============================================================ */

extern char resource_names[NUM_RESOURCES][20];      /* Display names */
extern int available_resources[NUM_RESOURCES];      /* Currently available */
extern int allocation[MAX_PROCESSES][NUM_RESOURCES]; /* Currently allocated */
extern int max_need[MAX_PROCESSES][NUM_RESOURCES];   /* Maximum claim */

/* ============================================================
 * FUNCTION PROTOTYPES
 * ============================================================ */

/* Initialize all resources to starting values (Vehicles=5, Radios=3, Kits=4) */
void init_resources(void);

/* Request resources using Banker's Algorithm (includes safety check) */
void request_resources(int pid, int request[]);

/* Release all resources held by a process */
void release_resources(int pid);

/* Check if current system state is safe (1=safe, 0=deadlock risk) */
int is_safe_state(void);

/* Display resource allocation table (Allocation, Max Need, Remaining Need) */
void display_resource_table(void);

#endif