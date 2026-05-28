#include <stdio.h>
#include "scheduler.h"
#include "menus.h"
#include "file_log.h"
#include "process.h"
//#include <string.h>
#include <unistd.h>
#include "memory.h"
#include "deadlock.h"

void run_fcfs() {
    // Step 1 - Copy only "New" or "Ready" processes to a local array for scheduling
    PCB sorted_processes[MAX_PROCESSES];
    int n = 0;

    for (int i = 0; i < process_count; i++) {
        if (process_table[i].state == READY || process_table[i].state == WAITING) {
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
        // Find the process in the original table so we can update remaining_burst_time
        int k = -1;
        for (int idx = 0; idx < process_count; idx++) {
            if (process_table[idx].pid == sorted_processes[i].pid) {
                k = idx;
                break;
            }
        }
        if (k == -1) continue;

        //Calculate timing
        sorted_processes[i].waiting_time = current_time - sorted_processes[i].arrival_time;
        if(sorted_processes[i].waiting_time < 0) sorted_processes[i].waiting_time = 0; // No negative waiting time

        //move to running state
        change_state(sorted_processes[i].pid, RUNNING);
        
        // Call split_burst to calculate and run appropriate slice
        int original_burst = sorted_processes[i].burst_time;
        split_burst(sorted_processes[i].pid);
        int executed_time = original_burst - process_table[k].remaining_burst_time;
        usleep(executed_time * 1000); // Simulate CPU burst in microseconds

        // Check if remaining burst time is <= 0 to terminate, else wait
        if (process_table[k].remaining_burst_time <= 0) {
            // Terminate if done
            change_state(sorted_processes[i].pid, TERMINATED);
            free_memory_silent(sorted_processes[i].pid);
            release_all_resources(sorted_processes[i].pid);
            
            // Update the original process table
            process_table[k].waiting_time = sorted_processes[i].waiting_time;
            process_table[k].turnaround_time = sorted_processes[i].waiting_time + sorted_processes[i].burst_time;
            int saved_turnaround = process_table[k].turnaround_time;
            
            // Remove from table
            for (int j = k; j < process_count - 1; j++) {
                process_table[j] = process_table[j + 1];
            }
            process_count--;
            
            // Log termination
            char log_msg[100];
            snprintf(log_msg, sizeof(log_msg), "FCFS: %s executed | Waiting: %dms | Turnaround: %dms",
                    sorted_processes[i].name,
                    sorted_processes[i].waiting_time,
                    saved_turnaround);
            log_event(log_msg);
        } else {
            // Still has remaining burst time - update waiting/turnaround but leave in WAITING
            process_table[k].waiting_time = sorted_processes[i].waiting_time;
            char log_msg[100];
            snprintf(log_msg, sizeof(log_msg), "FCFS: %s moved to WAITING | Remaining burst: %dms",
                    sorted_processes[i].name,
                    process_table[k].remaining_burst_time);
            log_event(log_msg);
        }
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
        snprintf(prev_time_str, sizeof(prev_time_str), "%d", current_time);
        int prev_len = strlen(prev_time_str);

        current_time += sorted[i].burst_time;
        
        // The distance from the start of the previous time marker 
        // to the start of the next one is BOX_WIDTH + 1 (for the pipe)
        for (int j = 0; j < BOX_WIDTH + 1 - prev_len; j++) printf(" ");
        printf("%d", current_time);
    }
    printf("\n=====================================================\n");
}

SchedMetrics compute_sched_metrics(PCB sorted[], int n){
    SchedMetrics m = {0, 0, 0, 0};
    if (n == 0) return m;

    float total_waiting_time = 0, total_turnaround_time = 0;
    int total_burst_time = 0;
    int start_time = sorted[0].arrival_time;
    int last_finish_time = start_time;

    for (int i = 0; i < n; i++){
        total_waiting_time += sorted[i].waiting_time;
        total_turnaround_time += sorted[i].turnaround_time;
        total_burst_time += sorted[i].burst_time;
        last_finish_time += sorted[i].burst_time;
    }

    m.avg_wait = total_waiting_time / n;
    m.avg_turnaround = total_turnaround_time / n;
    float span = (float)(last_finish_time - start_time);
    m.cpu_util = (span > 0) ? ((float)total_burst_time / span) * 100.0f : 0.0f;
    m.total_burst = total_burst_time;
    return m;
}

void display_metrics(PCB sorted[], int n){
    SchedMetrics m = compute_sched_metrics(sorted, n);

    printf("\n==================== METRICS ====================\n");
    printf("Average Waiting Time    : %.2f ms\n", m.avg_wait);
    printf("Average Turnaround Time : %.2f ms\n", m.avg_turnaround);
    printf("CPU Utilization         : %.2f%%\n",  m.cpu_util);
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
        if (process_table[i].state == READY || process_table[i].state == WAITING) {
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
        // Find the process in the original table
        int k = -1;
        for (int idx = 0; idx < process_count; idx++) {
            if (process_table[idx].pid == sorted_processes[i].pid) {
                k = idx;
                break;
            }
        }
        if (k == -1) continue;

        //Calculate timing
        sorted_processes[i].waiting_time = current_time - sorted_processes[i].arrival_time;
        if(sorted_processes[i].waiting_time < 0) sorted_processes[i].waiting_time = 0; // No negative waiting time

        //move to running state
        change_state(sorted_processes[i].pid, RUNNING);
        
        // Call split_burst to calculate and run appropriate slice
        int original_burst = sorted_processes[i].burst_time;
        split_burst(sorted_processes[i].pid);
        printf("\nExecuting %s...\n", sorted_processes[i].name);
        int executed_time = original_burst - process_table[k].remaining_burst_time;
        usleep(executed_time * 1000); // Simulate CPU burst in microseconds

        // Check if remaining burst time is <= 0
        if (process_table[k].remaining_burst_time <= 0) {
            // Terminate if done
            change_state(sorted_processes[i].pid, TERMINATED);
            free_memory_silent(sorted_processes[i].pid);
            release_all_resources(sorted_processes[i].pid);
            
            // Update original table
            process_table[k].waiting_time = sorted_processes[i].waiting_time;
            process_table[k].turnaround_time = sorted_processes[i].waiting_time + sorted_processes[i].burst_time;
            int saved_turnaround = process_table[k].turnaround_time;
            
            // Remove from table
            for (int j = k; j < process_count - 1; j++) {
                process_table[j] = process_table[j + 1];
            }
            process_count--;
            
            // Log termination
            char log_msg[100];
            snprintf(log_msg, sizeof(log_msg), "Priority: %s executed | Waiting: %dms | Turnaround: %dms",
                    sorted_processes[i].name,
                    sorted_processes[i].waiting_time,
                    saved_turnaround);
            log_event(log_msg);
        } else {
            // Still has remaining time - update waiting time and leave in WAITING
            process_table[k].waiting_time = sorted_processes[i].waiting_time;
            char log_msg[100];
            snprintf(log_msg, sizeof(log_msg), "Priority: %s moved to WAITING | Remaining burst: %dms",
                    sorted_processes[i].name,
                    process_table[k].remaining_burst_time);
            log_event(log_msg);
        }
    }
    // Step 5 - Display results
    print_gantt_chart(sorted_processes, num_processes);
    display_scheduling_table(sorted_processes, num_processes);
    display_metrics(sorted_processes, num_processes);
    log_event("Priority scheduling completed."); 
    PAUSE_SCREEN();
}

