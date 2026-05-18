#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

typedef struct {
    float avg_wait;
    float avg_turnaround;
    float cpu_util;
    int total_burst;
} SchedMetrics;

void run_fcfs();
void run_priority();
void print_gantt_chart(PCB sorted[], int n);
void display_scheduling_table(PCB sorted[], int n);
void display_metrics(PCB sorted[], int n);
SchedMetrics compute_sched_metrics(PCB sorted[], int n);

#endif