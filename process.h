#ifndef PROCESS_H
#define PROCESS_H

#define MAX_PROCESSES 10

typedef struct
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
} PCB;

extern PCB process_table[MAX_PROCESSES];
extern int process_count;

void create_process();
void display_process_table();
void change_state(int pid, char *new_state);
void terminate_process(int pid);

#endif