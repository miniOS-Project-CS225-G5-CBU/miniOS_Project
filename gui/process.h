#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#define MAX_PROCESSES 10

typedef enum {NEW, READY, RUNNING, WAITING, TERMINATED} ProcessState;

typedef struct {
    int pid;
    char name[30];
    int priority;
    int burst_time;
    int arrival_time;
    int waiting_time;
    int turnaround_time;
    int memory_required;
    ProcessState state;
} PCB;

extern PCB process_table[MAX_PROCESSES];
extern int process_count;
extern int total_created_processes;
extern int arrival_counter;

void set_process_output_callback(void (*callback)(const char*));
const char* state_to_string(ProcessState state);
int create_process_with_params(const char* name, int priority, int burst_time, int memory_required);
void create_process();
void display_process_table();
void change_state(int pid, ProcessState new_state);
void terminate_process(int pid);
void suspend_process(int pid);
void resume_process(int pid);
PCB* get_process_by_pid(int pid);

#endif