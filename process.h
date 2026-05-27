#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h> // For system clear function
#include <time.h>
#include <unistd.h>
// #include <sys/_types/_pid_t.h>

#define MAX_PROCESSES 10    // Maximum number of processes in the system


typedef enum{NEW, READY, RUNNING, WAITING, TERMINATED}ProcessState;

typedef struct              // Process Control Block (PCB) structure
{
    int pid;
    char name[30];
    int priority;
    int burst_time;
    int remaining_burst_time;
    int arrival_time;
    int waiting_time;
    int turnaround_time;
    int memory_required;
    ProcessState state;
} PCB;

extern PCB process_table[MAX_PROCESSES]; // Array to store process control blocks
extern int process_count;   // Tracks the number of processes in the system
extern int total_created_processes; // Tracks total processes created for unique PID assignment 
extern int arrival_counter; // Global counter to assign arrival times sequentially


const char* state_to_string(ProcessState state);

int find_process_by_pid(int pid);
ProcessState get_process_state(int pid);
int get_process_memory(int pid);
int get_remaining_burst_time(int pid);
int create_process(const char* name, int priority, int burst_time, int memory_required);
void display_process_table();
void change_state(int pid, ProcessState new_state);
void terminate_process(int pid);
void suspend_process(int pid);
void resume_process(int pid);
void split_burst(int pid, int slice);

#endif