#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

void set_scheduler_output_callback(void (*callback)(const char*));
void run_fcfs();
void run_priority();
void print_gantt_chart(PCB sorted[], int n);
void display_scheduling_table(PCB sorted[], int n);
void display_metrics(PCB sorted[], int n);

#endif