#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

/* ============================================================
 * FUNCTION PROTOTYPES
 * ============================================================ */

/* Run First-Come, First-Served scheduling algorithm */
void run_fcfs(void);

/* Run Priority scheduling (lower number = higher priority) */
void run_priority(void);

/* Display Gantt chart for scheduled processes */
void print_gantt_chart(PCB sorted[], int n);

/* Display scheduling table with waiting and turnaround times */
void display_scheduling_table(PCB sorted[], int n);

/* Display performance metrics (avg waiting, avg turnaround, CPU utilization) */
void display_metrics(PCB sorted[], int n);

#endif