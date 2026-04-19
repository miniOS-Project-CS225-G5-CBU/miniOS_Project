#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h> // For system clear function
#include <time.h>
// #include <sys/_types/_pid_t.h>

#define MAX_PROCESSES 10    // Maximum number of processes in the system

//TO BE USED LATER!!
typedef enum{NEW, READY, RUNNING, WAITING, TERMINATED}ProcessState;

typedef struct              // Process Control Block (PCB) structure
{
    int pid;
    char name[30];
    int priority;
    int burst_time;
    int arrival_time;
    int waiting_time;
    int turnaround_time;
    char state[15];
    int memory_required;
    ProcessState states;
} PCB;

extern PCB process_table[MAX_PROCESSES]; // Array to store process control blocks
extern int process_count;   // Tracks the number of processes in the system
extern int total_created_processes; // Tracks total processes created for unique PID assignment 

void create_process();
void display_process_table();
void change_state(int pid, char *new_state);
void terminate_process(int pid);
void suspend_process(int pid);
void resume_process(int pid);

#endif