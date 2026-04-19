#include <stdio.h>
#include "scheduler.h"
#include "menus.h"
#include "file_log.h"
#include "process.h"
#include <string.h>
#include <unistd.h>


void run_fcfs() {
    // Step 1 - Copy only "New" or "Ready" processes to a local array for scheduling
    PCB sorted_processes[MAX_PROCESSES];
    int n = 0;

    for (int i = 0; i < process_count; i++) {
        if (strcmp(process_table[i].state, "New") == 0 || strcmp(process_table[i].state, "Ready") == 0) {
            sorted_processes[n] = process_table[i];
            n++;
        }
    }
    // Step 2 - Check if anything to schedule
    if (n==0) {
        printf("No processes available for scheduling.\n");
        return;
    }

    // Step 3 - Bubble sort by arrval time smallest first
    for(int i = 0; i < n-1; i++){
        for(int j = 0; j < n-i-1; j++){
            if(sorted_processes[j].arrival_time > sorted_processes[j+1].arrival_time){
                PCB temp = sorted_processes[j];
                sorted_processes[j] = sorted_processes[j+1];
                sorted_processes[j+1] = temp;
            }
        }
    }
    // Step 4 - Execute each process in order
    printf("\n--- Running FCFS Scheduling ---\n");
    int current_time = 0;
    for(int i = 0; i < n; i++){
        //Calculate timing
        sorted_processes[i].waiting_time = current_time - sorted_processes[i].arrival_time;
        if(sorted_processes[i].waiting_time < 0) sorted_processes[i].waiting_time = 0; // No negative waiting time
        sorted_processes[i].turnaround_time = sorted_processes[i].waiting_time + sorted_processes[i].burst_time;

        //move to running state
        change_state(sorted_processes[i].pid, "Running");
        printf("Executing %s fir %d ms...\n", sorted_processes[i].name, sorted_processes[i].burst_time);
        sleep(1); // Simulate CPU burst - 1 second per process for demo purposes

        //advance time
        current_time += sorted_processes[i].burst_time;
        //mark as terminated
        change_state(sorted_processes[i].pid, "Terminated");

        //Update the original process table with the new timing and state 
        for(int k = 0; k < process_count; k++){
            if(process_table[k].pid == sorted_processes[i].pid){
                process_table[k].waiting_time = sorted_processes[i].waiting_time;
                process_table[k].turnaround_time = sorted_processes[i].turnaround_time;
                // strcpy(process_table[k].state, sorted_processes[i].state); 
                break;

            }
        }
        //Log the scheduling event
        char log_msg[100];
        sprintf(log_msg, "FCFS: %s executed | Waiting: %dms | Turnaround: %dms",
                sorted_processes[i].name,
                sorted_processes[i].waiting_time,
                sorted_processes[i].turnaround_time);
        // log_event(log_msg); TODO: Missing log_event() implementation
    }
    // Step 5 - Display results after functions have been implemented
    // print_gantt_chart(sorted_processes, n);
    // display_scheduling_table(sorted_processes, n);
    // display_metrics(sorted_processes, n);
    // log_event("FCFS scheduling completed."); TODO: Missing log_event() implementation
}

void print_gantt_chart(PCB sorted[], int n) {
    if (n == 0) return;

    printf("\n--- Gantt Chart ---\n");
    
    int bar_positions[MAX_PROCESSES + 1];
    bar_positions[0] = 0;

    // Top border row (Process names)
    int current_col = 0;
    for (int i = 0; i < n; i++) {
        int width = sorted[i].burst_time;
        int len = strlen(sorted[i].name);
        if (width < len) width = len;

        printf("|");
        current_col++; // for '|'
        
        int padding = width - len;
        int left_pad = padding / 2;
        int right_pad = padding - left_pad;
        
        for (int j = 0; j < left_pad + 1; j++) { printf(" "); current_col++; }
        printf("%s", sorted[i].name); current_col += len;
        for (int j = 0; j < right_pad + 1; j++) { printf(" "); current_col++; }
        
        bar_positions[i+1] = current_col;
    }
    printf("|\n");

    // Bottom time marker row
    int current_time = 0;
    printf("%d", current_time);
    int printed_cols = snprintf(NULL, 0, "%d", current_time);
    
    for (int i = 0; i < n; i++) {
        current_time += sorted[i].burst_time;
        char time_str[20];
        sprintf(time_str, "%d", current_time);
        int time_len = strlen(time_str);
        
        int target_col = bar_positions[i+1]; // Align left of the number to the '|'
        
        while (printed_cols < target_col) {
            printf(" ");
            printed_cols++;
        }
        
        printf("%s", time_str);
        printed_cols += time_len;
    }
    printf("\n\n");
}

void run_priority() {
    // Step 1 - Copy only "New" or "Ready" processes to a local array for scheduling
    PCB sorted_processes[MAX_PROCESSES];
    int num_processes = 0;

    for (int i = 0; i < process_count; i++) {
        if (strcmp(process_table[i].state, "New") == 0 || strcmp(process_table[i].state, "Ready") == 0) {
            sorted_processes[num_processes] = process_table[i];
            num_processes++;
        }
    }
    // Step 2 - Check if anything to schedule
    if (num_processes==0) {
        printf("No processes available for scheduling.\n");
        return;
    }

    // Step 3 - Bubble sort by priority smallest first (1 runs before 2). Use arrival_time as tiebreaker
    for(int i = 0; i < num_processes-1; i++){
        for(int j = 0; j < num_processes-i-1; j++){
            if(sorted_processes[j].priority > sorted_processes[j+1].priority || 
              (sorted_processes[j].priority == sorted_processes[j+1].priority && sorted_processes[j].arrival_time > sorted_processes[j+1].arrival_time)){
                PCB temp = sorted_processes[j];
                sorted_processes[j] = sorted_processes[j+1];
                sorted_processes[j+1] = temp;
            }
        }
    }
    // Step 4 - Execute each process in order
    printf("\n--- Running Priority Scheduling ---\n");
    int current_time = 0;
    for(int i = 0; i < num_processes; i++){
        //Calculate timing
        sorted_processes[i].waiting_time = current_time - sorted_processes[i].arrival_time;
        if(sorted_processes[i].waiting_time < 0) sorted_processes[i].waiting_time = 0; // No negative waiting time
        sorted_processes[i].turnaround_time = sorted_processes[i].waiting_time + sorted_processes[i].burst_time;

        //move to running state
        change_state(sorted_processes[i].pid, "Running");
        printf("Executing %s for %d ms...\n", sorted_processes[i].name, sorted_processes[i].burst_time);
        sleep(1); // Simulate CPU burst - 1 second per process for demo purposes

        //advance time
        current_time += sorted_processes[i].burst_time;
        //mark as terminated
        change_state(sorted_processes[i].pid, "Terminated");

        //Update the original process table with the new timing and state 
        for(int k = 0; k < process_count; k++){
            if(process_table[k].pid == sorted_processes[i].pid){
                process_table[k].waiting_time = sorted_processes[i].waiting_time;
                process_table[k].turnaround_time = sorted_processes[i].turnaround_time;
                // strcpy(process_table[k].state, sorted_processes[i].state); 
                break;
            }
        }
        //Log the scheduling event
        char log_msg[100];
        sprintf(log_msg, "Priority: %s executed | Waiting: %dms | Turnaround: %dms",
                sorted_processes[i].name,
                sorted_processes[i].waiting_time,
                sorted_processes[i].turnaround_time);
        // log_event(log_msg); TODO: Missing log_event() implementation
    }
    // Step 5 - Display results
    print_gantt_chart(sorted_processes, num_processes);
    // display_scheduling_table(sorted_processes, n);
    // display_metrics(sorted_processes, n);
    // log_event("Priority scheduling completed."); TODO: Missing log_event() implementation
}