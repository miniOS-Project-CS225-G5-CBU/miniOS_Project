#include <stdio.h>
#include "scheduler.h"
#include "menus.h"
#include "file_log.h"
#include "process.h"
//#include <string.h>
#include <unistd.h>
#include "memory.h"

void run_fcfs() {
    
    // Step 1 - Copy only "New" or "Ready" processes to a local array for scheduling
    PCB sorted_processes[MAX_PROCESSES];
    int n = 0;

    for (int i = 0; i < process_count; i++) {
        if (process_table[i].state == READY) {
            sorted_processes[n] = process_table[i];
            n++;
        }
    }
    // Step 2 - Check if anything to schedule
    if (n==0) {
        printf("No processes available for scheduling.\n");
        PAUSE_SCREEN();
        CLEAR_SCREEN();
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
        // jump forward if cpu is idle before next process arrives
        if(current_time < sorted_processes[i].arrival_time){
            current_time = sorted_processes[i].arrival_time;
        }

        // Chech if allocated memroy
        // int has_memory = 0;
        // MemoryBlock *cur = memory_list;
        // while(cur != NULL){
        //     if(!cur->is_free && cur->pid == sorted_processes[i].pid){
        //         has_memory = 1;
        //         break;
        //     }
        // }
        // if(!has_memory){
        //     printf("Process %s (PID %d) has no memory allocated - skipping.\n", sorted_processes[i].name, sorted_processes[i].pid);
        //     char log_msg[100];
        //     sprintf(log_msg, "Scheduling Skipped | PID: %d | Reason: No memory allocated", sorted_processes[i].pid);
        //     log_event(log_msg);
        //     continue;
        // }

        //Calculate timing
        sorted_processes[i].waiting_time = current_time - sorted_processes[i].arrival_time;
        if(sorted_processes[i].waiting_time < 0) sorted_processes[i].waiting_time = 0; // No negative waiting time
        sorted_processes[i].turnaround_time = sorted_processes[i].waiting_time + sorted_processes[i].burst_time;

        //move to running state
        change_state(sorted_processes[i].pid, RUNNING);
        printf("Executing %s for %d ms..\n", sorted_processes[i].name, sorted_processes[i].burst_time);
        sleep(1); // Simulate CPU burst - 1 second per process for demo purposes

        //advance time
        current_time += sorted_processes[i].burst_time;
        //mark as terminated
        change_state(sorted_processes[i].pid, TERMINATED);
        free_memory_silent(sorted_processes[i].pid);

        //Update the original process table with the new timing and state 
        for(int k = 0; k < process_count; k++){
            if(process_table[k].pid == sorted_processes[i].pid){
                process_table[k].waiting_time = sorted_processes[i].waiting_time;
                process_table[k].turnaround_time = sorted_processes[i].turnaround_time;
                process_table[k].state = sorted_processes[i].state;
                
                // Remove the process from the table (shift subsequent processes)
                for (int j = k; j < process_count - 1; j++) {
                    process_table[j] = process_table[j + 1];
                }
                process_count--;
                break;
            }
        }
        
        char log_msg[100];
        sprintf(log_msg, "FCFS: %s executed | Waiting: %dms | Turnaround: %dms",
                sorted_processes[i].name,
                sorted_processes[i].waiting_time,
                sorted_processes[i].turnaround_time);
        log_event(log_msg); 
    }
    // Step 5 - Display results after functions have been implemented
    print_gantt_chart(sorted_processes, n);
    display_scheduling_table(sorted_processes, n);
    display_metrics(sorted_processes, n);
    log_event("FCFS scheduling completed.");
    PAUSE_SCREEN();
}

void print_gantt_chart(PCB sorted[], int n) {
    if (n == 0) return;
    printf("\n==================== GANTT CHART ====================\n");

    const int BOX_WIDTH = 16; // Fixed width for each process box

    // 1. Top border
    printf(" ");
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < BOX_WIDTH; j++) printf("-");
        printf(" ");
    }
    printf("\n");

    // 2. Process names (centered)
    printf("|");
    for (int i = 0; i < n; i++) {
        int len = strlen(sorted[i].name);
        int left_pad = (BOX_WIDTH - len) / 2;
        int right_pad = BOX_WIDTH - len - left_pad;
        
        for (int j = 0; j < left_pad; j++) printf(" ");
        printf("%s", sorted[i].name);
        for (int j = 0; j < right_pad; j++) printf(" ");
        printf("|");
    }
    printf("\n");

    // 3. Bottom border
    printf(" ");
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < BOX_WIDTH; j++) printf("-");
        printf(" ");
    }
    printf("\n");

    // 4. Time markers (aligned with box boundaries)
    int current_time = sorted[0].arrival_time;
    printf("%d", current_time);

    for (int i = 0; i < n; i++) {
        char prev_time_str[20];
        sprintf(prev_time_str, "%d", current_time);
        int prev_len = strlen(prev_time_str);

        current_time += sorted[i].burst_time;
        
        // The distance from the start of the previous time marker 
        // to the start of the next one is BOX_WIDTH + 1 (for the pipe)
        for (int j = 0; j < BOX_WIDTH + 1 - prev_len; j++) printf(" ");
        printf("%d", current_time);
    }
    printf("\n=====================================================\n");
}

void display_metrics(PCB sorted[], int n){
    float total_waiting_time = 0;
    float total_turnaround_time = 0;
    int total_burst_time = 0;
    // int last_finish_time = 0;   
    int start_time = sorted[0].arrival_time;
    int last_finish_time = start_time; // Initialize to the arrival time of the first process

    for (int i = 0; i < n; i++){
        total_waiting_time += sorted[i].waiting_time;
        total_turnaround_time += sorted[i].turnaround_time;
        total_burst_time += sorted[i].burst_time;
        last_finish_time += sorted[i].burst_time; // Increment finish time by each process's burst time
    }
    // last finish time = last process's waiting time + burst time
    // last_finish_time = sorted[n-1].waiting_time + sorted[n-1].burst_time;
    
    float avg_waiting = total_waiting_time / n;
    float avg_turnaround = total_turnaround_time / n;
    float cpu_utilization = ((float)total_burst_time / (last_finish_time - start_time)) * 100; // Percentage of time CPU was busy vs idle time

    printf("\n==================== METRICS ====================\n");
    printf("Average Waiting Time    : %.2f ms\n", avg_waiting);
    printf("Average Turnaround Time : %.2f ms\n", avg_turnaround);
    printf("CPU Utilization         : %.2f%%\n",  cpu_utilization);
    printf("=================================================\n");

}

void display_scheduling_table(PCB sorted[], int n) {
    printf("\n%-15s %-10s %-8s %-10s %-15s\n",
           "Name", "Arrival", "Burst", "Waiting", "Turnaround");
    printf("------------------------------------------------------------\n");

    for (int i = 0; i < n; i++) {
        printf("%-15s %-10d %-8d %-10d %-15d\n",
               sorted[i].name,
               sorted[i].arrival_time,
               sorted[i].burst_time,
               sorted[i].waiting_time,
               sorted[i].turnaround_time);
    }
    printf("------------------------------------------------------------\n");
}

void run_priority() {
    // Step 1 - Copy only "New" or "Ready" processes to a local array for scheduling
    PCB sorted_processes[MAX_PROCESSES];
    int num_processes = 0;

    for (int i = 0; i < process_count; i++) {
        if (process_table[i].state == READY) {
            sorted_processes[num_processes] = process_table[i];
            num_processes++;
        }
    }
    // Step 2 - Check if anything to schedule
    if (num_processes==0) {
        printf("No processes available for scheduling.\n");
        PAUSE_SCREEN();
        CLEAR_SCREEN();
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
        // jump forward if cpu is idle before next process arrives
        if(current_time < sorted_processes[i].arrival_time){
            current_time = sorted_processes[i].arrival_time;
        }

        // Chech if allocated memroy
        int has_memory = 0;
        MemoryBlock *cur = memory_list;
        while(cur != NULL){
            if(!cur->is_free && cur->pid == sorted_processes[i].pid){
                has_memory = 1;
                break;
            }
        }
        
        if(!has_memory){
            printf("Process %s (PID %d) has no memory allocated - skipping.\n", sorted_processes[i].name, sorted_processes[i].pid);
            char log_msg[100];
            sprintf(log_msg, "Scheduling Skipped | PID: %d | Reason: No memory allocated", sorted_processes[i].pid);
            log_event(log_msg);
            continue;
        }

        //Calculate timing
        sorted_processes[i].waiting_time = current_time - sorted_processes[i].arrival_time;
        if(sorted_processes[i].waiting_time < 0) sorted_processes[i].waiting_time = 0; // No negative waiting time
        sorted_processes[i].turnaround_time = sorted_processes[i].waiting_time + sorted_processes[i].burst_time;

        //move to running state
        change_state(sorted_processes[i].pid, RUNNING);
        printf("\nExecuting %s for %d ms...\n", sorted_processes[i].name, sorted_processes[i].burst_time);
        sleep(1); // Simulate CPU burst - 1 second per process for demo purposes

        //advance time
        current_time += sorted_processes[i].burst_time;
        //mark as terminated
        change_state(sorted_processes[i].pid, TERMINATED);
        free_memory_silent(sorted_processes[i].pid);

        //Update the original process table with the new timing and state 
        
        for(int k = 0; k < process_count; k++){
            if(process_table[k].pid == sorted_processes[i].pid){
                process_table[k].waiting_time = sorted_processes[i].waiting_time;
                process_table[k].turnaround_time = sorted_processes[i].turnaround_time;
                // process_table[k].state = sorted_processes[i].state;

                // Remove the process from the table (shift subsequent processes)
                for (int j = k; j < process_count - 1; j++) {
                    process_table[j] = process_table[j + 1];
                }
                process_count--;
                break;
            }
        }
        //Log the scheduling event
        char log_msg[100];
        sprintf(log_msg, "Priority: %s executed | Waiting: %dms | Turnaround: %dms",
                sorted_processes[i].name,
                sorted_processes[i].waiting_time,
                sorted_processes[i].turnaround_time);
        log_event(log_msg); 
    }
    // Step 5 - Display results
    print_gantt_chart(sorted_processes, num_processes);
    display_scheduling_table(sorted_processes, num_processes);
    display_metrics(sorted_processes, num_processes);
    log_event("Priority scheduling completed."); 
    // PAUSE_SCREEN();
}