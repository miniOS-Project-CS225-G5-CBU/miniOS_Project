#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

// Structure to store execution results
typedef struct {
    char process_names[MAX_PROCESSES][30];
    int burst_times[MAX_PROCESSES];
    int priorities[MAX_PROCESSES];
    int count;
    float avg_waiting_time;
    float avg_turnaround_time;
    float cpu_utilization;
} SchedulingResult;

extern SchedulingResult last_scheduling_result;

/* ============================================================
 * FUNCTION DECLARATIONS
 * ============================================================ */

/* Set callback for scheduler output (GUI integration) */
void set_scheduler_output_callback(void (*callback)(const char*));

/* Run First-Come, First-Served scheduling algorithm */
void run_fcfs(void);

/* Run Priority scheduling algorithm (lower number = higher priority) */
void run_priority(void);

/* Display Gantt chart for scheduled processes */
void print_gantt_chart(PCB sorted[], int n);

/* Display scheduling table with waiting and turnaround times */
void display_scheduling_table(PCB sorted[], int n);

/* Display performance metrics (avg waiting, avg turnaround, CPU utilization) */
void display_metrics(PCB sorted[], int n);

#endif