#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "scheduler.h"
#include "file_log.h"
#include "process.h"
#include "memory.h"
#include "deadlock.h"

SchedulingResult last_scheduling_result = {.count = 0};
/* Output callback */
static void (*output_callback)(const char*) = NULL;

void set_scheduler_output_callback(void (*callback)(const char*)) {
    output_callback = callback;
}

static void output(const char* msg) {
    if (output_callback) {
        output_callback(msg);
    } else {
        printf("%s", msg);
    }
}

/* ============================================================
 * GANTT CHART DISPLAY
 * ============================================================ */

/* Display a formatted Gantt chart */
void print_gantt_chart(PCB sorted[], int n) {
    if (n == 0) return;
    
    char line[256];
    char chart_output[4096] = {0};
    const int BOX_WIDTH = 16;  /* Width of each process box */
    
    sprintf(chart_output, "\n==================== GANTT CHART ====================\n");
    
    /* Top border */
    strcat(chart_output, " ");
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < BOX_WIDTH; j++) strcat(chart_output, "-");
        strcat(chart_output, " ");
    }
    strcat(chart_output, "\n");
    
    /* Process names (centered in boxes) */
    strcat(chart_output, "|");
    for (int i = 0; i < n; i++) {
        int len = strlen(sorted[i].name);
        int left_pad = (BOX_WIDTH - len) / 2;
        int right_pad = BOX_WIDTH - len - left_pad;
        
        for (int j = 0; j < left_pad; j++) strcat(chart_output, " ");
        strcat(chart_output, sorted[i].name);
        for (int j = 0; j < right_pad; j++) strcat(chart_output, " ");
        strcat(chart_output, "|");
    }
    strcat(chart_output, "\n");
    
    /* Bottom border */
    strcat(chart_output, " ");
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < BOX_WIDTH; j++) strcat(chart_output, "-");
        strcat(chart_output, " ");
    }
    strcat(chart_output, "\n");
    
    /* Time markers */
    int current_time = sorted[0].arrival_time;
    sprintf(line, "%d", current_time);
    strcat(chart_output, line);
    
    for (int i = 0; i < n; i++) {
        char prev_time_str[20];
        sprintf(prev_time_str, "%d", current_time);
        int prev_len = strlen(prev_time_str);
        
        current_time += sorted[i].burst_time;
        
        for (int j = 0; j < BOX_WIDTH + 1 - prev_len; j++) strcat(chart_output, " ");
        sprintf(line, "%d", current_time);
        strcat(chart_output, line);
    }
    
    strcat(chart_output, "\n=====================================================\n");
    output(chart_output);
}

/* ============================================================
 * SCHEDULING TABLE DISPLAY
 * ============================================================ */

/* Display table with waiting and turnaround times */
void display_scheduling_table(PCB sorted[], int n) {
    char table_output[4096] = {0};
    char line[256];
    
    sprintf(table_output, "\n%-15s %-10s %-8s %-10s %-15s\n",
           "Name", "Arrival", "Burst", "Waiting", "Turnaround");
    strcat(table_output, "------------------------------------------------------------\n");
    
    for (int i = 0; i < n; i++) {
        sprintf(line, "%-15s %-10d %-8d %-10d %-15d\n",
               sorted[i].name,
               sorted[i].arrival_time,
               sorted[i].burst_time,
               sorted[i].waiting_time,
               sorted[i].turnaround_time);
        strcat(table_output, line);
    }
    strcat(table_output, "------------------------------------------------------------\n");
    
    output(table_output);
}

/* ============================================================
 * PERFORMANCE METRICS
 * ============================================================ */

/* Calculate and display scheduling metrics */
void display_metrics(PCB sorted[], int n) {
    float total_waiting_time = 0;
    float total_turnaround_time = 0;
    int total_burst_time = 0;
    int start_time = sorted[0].arrival_time;
    int last_finish_time = start_time;
    
    for (int i = 0; i < n; i++) {
        total_waiting_time += sorted[i].waiting_time;
        total_turnaround_time += sorted[i].turnaround_time;
        total_burst_time += sorted[i].burst_time;
        last_finish_time += sorted[i].burst_time;
    }
    
    float avg_waiting = total_waiting_time / n;
    float avg_turnaround = total_turnaround_time / n;
    float cpu_utilization = ((float)total_burst_time / (last_finish_time - start_time)) * 100;
    
    char metrics_output[1024] = {0};
    char line[256];
    
    sprintf(metrics_output, "\n==================== METRICS ====================\n");
    sprintf(line, "Average Waiting Time    : %.2f ms\n", avg_waiting);
    strcat(metrics_output, line);
    sprintf(line, "Average Turnaround Time : %.2f ms\n", avg_turnaround);
    strcat(metrics_output, line);
    sprintf(line, "CPU Utilization         : %.2f%%\n", cpu_utilization);
    strcat(metrics_output, line);
    strcat(metrics_output, "=================================================\n");
    
    output(metrics_output);
}

/* ============================================================
 * FCFS SCHEDULING
 * ============================================================ */

/* Run First-Come, First-Served scheduling */
void run_fcfs() {
    PCB ready_processes[MAX_PROCESSES];
    int n = 0;
    
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].state == READY) {
            int proc_idx = process_table[i].pid - 101;
            int has_resources = 0;
            for (int j = 0; j < NUM_RESOURCES; j++) {
                if (allocation[proc_idx][j] > 0) {
                    has_resources = 1;
                    break;
                }
            }
            if (!has_resources) {
                char msg[200];
                sprintf(msg, "Process %d (%s) skipped - No resources allocated\n", 
                        process_table[i].pid, process_table[i].name);
                output(msg);
                continue;
            }
            ready_processes[n++] = process_table[i];
        }
    }
    
    if (n == 0) {
        output("No READY processes with resources available for FCFS scheduling.\n");
        last_scheduling_result.count = 0;
        return;
    }
    
    // Sort by arrival time
    for (int i = 0; i < n-1; i++) {
        for (int j = 0; j < n-i-1; j++) {
            if (ready_processes[j].arrival_time > ready_processes[j+1].arrival_time) {
                PCB temp = ready_processes[j];
                ready_processes[j] = ready_processes[j+1];
                ready_processes[j+1] = temp;
            }
        }
    }
    
    output("\n=== RUNNING FCFS SCHEDULING ===\n");
    output("Scheduling processes with memory AND resources:\n");
    for (int i = 0; i < n; i++) {
        char msg[100];
        sprintf(msg, "  - %s (PID: %d, Arrival: %d)\n", 
                ready_processes[i].name, ready_processes[i].pid, ready_processes[i].arrival_time);
        output(msg);
    }
    output("\n");
    
    // STORE RESULTS FOR GUI
    last_scheduling_result.count = n;
    for (int i = 0; i < n; i++) {
        strcpy(last_scheduling_result.process_names[i], ready_processes[i].name);
        last_scheduling_result.burst_times[i] = ready_processes[i].burst_time;
        last_scheduling_result.priorities[i] = ready_processes[i].priority;
    }
    
    int current_time = 0;
    float total_waiting = 0;
    float total_turnaround = 0;
    int total_burst = 0;
    int start_time = ready_processes[0].arrival_time;
    
    for (int i = 0; i < n; i++) {
        if (current_time < ready_processes[i].arrival_time) {
            current_time = ready_processes[i].arrival_time;
        }
        
        ready_processes[i].waiting_time = current_time - ready_processes[i].arrival_time;
        if (ready_processes[i].waiting_time < 0) ready_processes[i].waiting_time = 0;
        ready_processes[i].turnaround_time = ready_processes[i].waiting_time + ready_processes[i].burst_time;
        
        total_waiting += ready_processes[i].waiting_time;
        total_turnaround += ready_processes[i].turnaround_time;
        total_burst += ready_processes[i].burst_time;
        
        change_state(ready_processes[i].pid, RUNNING);
        char msg[100];
        sprintf(msg, "Executing %s for %d ms...\n", ready_processes[i].name, ready_processes[i].burst_time);
        output(msg);
        sleep(1);
        
        current_time += ready_processes[i].burst_time;
        change_state(ready_processes[i].pid, TERMINATED);
        free_memory_silent(ready_processes[i].pid);
        release_resources(ready_processes[i].pid);
        
        for (int k = 0; k < process_count; k++) {
            if (process_table[k].pid == ready_processes[i].pid) {
                process_table[k].waiting_time = ready_processes[i].waiting_time;
                process_table[k].turnaround_time = ready_processes[i].turnaround_time;
                for (int j = k; j < process_count - 1; j++) {
                    process_table[j] = process_table[j + 1];
                }
                process_count--;
                break;
            }
        }
        
        char log_msg[100];
        sprintf(log_msg, "FCFS: %s executed | Waiting: %dms | Turnaround: %dms",
                ready_processes[i].name, ready_processes[i].waiting_time, ready_processes[i].turnaround_time);
        log_event(log_msg);
    }
    
    // Calculate metrics
    last_scheduling_result.avg_waiting_time = total_waiting / n;
    last_scheduling_result.avg_turnaround_time = total_turnaround / n;
    last_scheduling_result.cpu_utilization = ((float)total_burst / (current_time - start_time)) * 100;
    
    print_gantt_chart(ready_processes, n);
    display_scheduling_table(ready_processes, n);
    display_metrics(ready_processes, n);
    output("FCFS scheduling completed.\n");
    log_event("FCFS scheduling completed.");
}

/* ============================================================
 * PRIORITY SCHEDULING
 * ============================================================ */

/* Run Priority scheduling (lower number = higher priority) */
void run_priority() {
    PCB ready_processes[MAX_PROCESSES];
    int n = 0;
    
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].state == READY) {
            int proc_idx = process_table[i].pid - 101;
            int has_resources = 0;
            for (int j = 0; j < NUM_RESOURCES; j++) {
                if (allocation[proc_idx][j] > 0) {
                    has_resources = 1;
                    break;
                }
            }
            if (!has_resources) {
                char msg[200];
                sprintf(msg, "Process %d (%s) skipped - No resources allocated\n", 
                        process_table[i].pid, process_table[i].name);
                output(msg);
                continue;
            }
            ready_processes[n++] = process_table[i];
        }
    }
    
    if (n == 0) {
        output("No READY processes with resources available for Priority scheduling.\n");
        last_scheduling_result.count = 0;
        return;
    }
    
    // Sort by priority (lower number = higher priority)
    for (int i = 0; i < n-1; i++) {
        for (int j = 0; j < n-i-1; j++) {
            if (ready_processes[j].priority > ready_processes[j+1].priority ||
                (ready_processes[j].priority == ready_processes[j+1].priority && 
                 ready_processes[j].arrival_time > ready_processes[j+1].arrival_time)) {
                PCB temp = ready_processes[j];
                ready_processes[j] = ready_processes[j+1];
                ready_processes[j+1] = temp;
            }
        }
    }
    
    output("\n=== RUNNING PRIORITY SCHEDULING ===\n");
    output("Scheduling processes with memory AND resources (sorted by priority):\n");
    for (int i = 0; i < n; i++) {
        char msg[100];
        sprintf(msg, "  - %s (PID: %d, Priority: %d, Arrival: %d)\n", 
                ready_processes[i].name, ready_processes[i].pid, 
                ready_processes[i].priority, ready_processes[i].arrival_time);
        output(msg);
    }
    output("\n");
    
    // STORE RESULTS FOR GUI
    last_scheduling_result.count = n;
    for (int i = 0; i < n; i++) {
        strcpy(last_scheduling_result.process_names[i], ready_processes[i].name);
        last_scheduling_result.burst_times[i] = ready_processes[i].burst_time;
        last_scheduling_result.priorities[i] = ready_processes[i].priority;
    }
    
    int current_time = 0;
    float total_waiting = 0;
    float total_turnaround = 0;
    int total_burst = 0;
    int start_time = ready_processes[0].arrival_time;
    
    for (int i = 0; i < n; i++) {
        if (current_time < ready_processes[i].arrival_time) {
            current_time = ready_processes[i].arrival_time;
        }
        
        ready_processes[i].waiting_time = current_time - ready_processes[i].arrival_time;
        if (ready_processes[i].waiting_time < 0) ready_processes[i].waiting_time = 0;
        ready_processes[i].turnaround_time = ready_processes[i].waiting_time + ready_processes[i].burst_time;
        
        total_waiting += ready_processes[i].waiting_time;
        total_turnaround += ready_processes[i].turnaround_time;
        total_burst += ready_processes[i].burst_time;
        
        change_state(ready_processes[i].pid, RUNNING);
        char msg[100];
        sprintf(msg, "Executing %s (Priority %d) for %d ms...\n", 
                ready_processes[i].name, ready_processes[i].priority, ready_processes[i].burst_time);
        output(msg);
        sleep(1);
        
        current_time += ready_processes[i].burst_time;
        change_state(ready_processes[i].pid, TERMINATED);
        free_memory_silent(ready_processes[i].pid);
        release_resources(ready_processes[i].pid);
        
        for (int k = 0; k < process_count; k++) {
            if (process_table[k].pid == ready_processes[i].pid) {
                process_table[k].waiting_time = ready_processes[i].waiting_time;
                process_table[k].turnaround_time = ready_processes[i].turnaround_time;
                for (int j = k; j < process_count - 1; j++) {
                    process_table[j] = process_table[j + 1];
                }
                process_count--;
                break;
            }
        }
        
        char log_msg[100];
        sprintf(log_msg, "Priority: %s executed | Priority: %d | Waiting: %dms | Turnaround: %dms",
                ready_processes[i].name, ready_processes[i].priority, 
                ready_processes[i].waiting_time, ready_processes[i].turnaround_time);
        log_event(log_msg);
    }
    
    // Calculate metrics
    last_scheduling_result.avg_waiting_time = total_waiting / n;
    last_scheduling_result.avg_turnaround_time = total_turnaround / n;
    last_scheduling_result.cpu_utilization = ((float)total_burst / (current_time - start_time)) * 100;
    
    print_gantt_chart(ready_processes, n);
    display_scheduling_table(ready_processes, n);
    display_metrics(ready_processes, n);
    output("Priority scheduling completed.\n");
    log_event("Priority scheduling completed.");
}