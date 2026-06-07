/* ============================================================
 * EMERGENCY RESPONSE CENTRE OS SIMULATOR - CLI MAIN ENTRY POINT
 * 
 * Complete OS simulator with:
 * - Process management (create, suspend, resume, terminate)
 * - Memory management with paging (First Fit/Best Fit)
 * - Deadlock detection/prevention (Banker's Algorithm)
 * - CPU Scheduling (FCFS and Priority)
 * - File-based logging system
 * 
 * Compile: gcc -o os_cli main.c process.c memory.c deadlock.c scheduler.c file_log.c ui_comp.c -I. -lm
 * ============================================================ */

#include <stdio.h>
#include "menus.h"             // Menu display and input validation
#include "deadlock.h"          // Deadlock detection (Banker's Algorithm)
#include "scheduler.h"         // CPU Scheduling Algorithms
#include "process.h"           // PCB and Process control
#include "file_log.h"          // Event logging system
#include "memory.h"            // Memory allocation and paging

/* ============================================================
 * CONSOLE OUTPUT CALLBACK (for GUI compatibility)
 * ============================================================ */

/* Simple console output function - prints directly to terminal */
void console_output(const char *msg) {
    printf("%s", msg);
}

/* ============================================================
 * MAIN FUNCTION
 * ============================================================ */

int main(){
    int pid;    // Temporary storage for Process ID input
    int choice; // Main menu selection

    // --- Set up output callbacks (redirects module output to console) ---
    set_process_output_callback(console_output);
    set_memory_output_callback(console_output);
    set_deadlock_output_callback(console_output);
    set_scheduler_output_callback(console_output);
    // Note: file_log.c does not have a callback; it writes directly to file

    // --- System Initialization Phase ---
    init_logger();           // Set up the log file (emergency.log)
    init_memory();           // Partition memory and set up linked list
    init_paging();           // Clear all page tables
    init_resources();        // Initialize resources for deadlock module

    // Main Control Loop - keeps the system running until the user selects "Exit"
    while(1){
        choice = main_menu(); // Display main menu and get validated input

        switch(choice){
            case 1: { // Process Management
                while(1){
                    int process_menu_choice = process_management();
                    if(process_menu_choice == 1){
                        CLEAR_SCREEN();
                        create_process();
                    }
                    else if(process_menu_choice == 2){
                        CLEAR_SCREEN();
                        display_process_table();
                        printf("\nEnter PID to suspend: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            suspend_process(pid);  
                        }
                    }else if(process_menu_choice == 3){
                        CLEAR_SCREEN();
                        display_process_table();
                        printf("\nEnter PID to resume: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            resume_process(pid);           
                        }
                    }else if(process_menu_choice == 4){
                        CLEAR_SCREEN();
                        display_process_table();
                        printf("\nEnter PID to terminate: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            terminate_process(pid);
                        }
                    }else if(process_menu_choice == 5){
                        CLEAR_SCREEN();
                        display_process_table();           
                        PAUSE_SCREEN();
                    }else if(process_menu_choice == 6){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 2: { // CPU Scheduler
                while(1){
                    int cpu_scheduling_choice = cpu_scheduler_menu();
                    if(cpu_scheduling_choice == 1){ // FCFS
                        CLEAR_SCREEN();
                        run_fcfs();
                        PAUSE_SCREEN();
                    }else if(cpu_scheduling_choice == 2){ // Priority
                        CLEAR_SCREEN();
                        run_priority();
                        PAUSE_SCREEN();
                    }else if(cpu_scheduling_choice == 3){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 3: { // Memory Management
                while(1){
                    int memory_menu_choice = memory_management_menu();
                    if(memory_menu_choice == 1){ // Allocate memory
                        CLEAR_SCREEN();
                        int pid_alloc;
                        display_process_table();
                        printf("\nEnter PID to allocate memory for: ");
                        if(scanf("%d", &pid_alloc) == 1){
                            clear_input_buffer();
                            
                            // Find the process
                            int proc_idx = -1;
                            for(int i = 0; i < process_count; i++){
                                if(process_table[i].pid == pid_alloc){
                                    proc_idx = i;
                                    break;
                                }
                            }
                            
                            if(proc_idx == -1){
                                printf(RED"Process with PID %d not found.\n"RST, pid_alloc);
                            } else if(process_table[proc_idx].state != NEW){
                                printf(RED"Process %d already allocated to memory. Current state: %s\n"RST, 
                                       pid_alloc, state_to_string(process_table[proc_idx].state));
                            } else {
                                // Choose strategy then allocate
                                printf("\nChoose Strategy for this allocation:\n1. First Fit\n2. Best Fit");
                                int strat = validateInput(1, 2);
                                set_algorithm((allocStrategies)(strat - 1));
                                
                                if(alloc_memory(pid_alloc, process_table[proc_idx].memory_required) != -1){
                                    init_page_table(pid_alloc);
                                    process_table[proc_idx].state = READY;
                                    printf(GRN"Process %d is now READY.\n"RST, pid_alloc);
                                } else {
                                    printf(RED"Allocation failed. Process %d remains in NEW state.\n"RST, pid_alloc);
                                }
                            }
                        }
                    } else if(memory_menu_choice == 2){
                        CLEAR_SCREEN();
                        display_memory_map();
                        PAUSE_SCREEN();
                    } else if(memory_menu_choice == 3){
                        CLEAR_SCREEN();
                        get_usage_stats();
                        PAUSE_SCREEN();
                    } else if(memory_menu_choice == 4){
                        int pid_free;
                        CLEAR_SCREEN();
                        display_process_table();
                        printf("Enter PID to free memory: ");
                        if(scanf("%d", &pid_free) == 1){
                            clear_input_buffer();
                            free_memory(pid_free);
                            
                            // Return process to NEW state if it exists
                            for(int i = 0; i < process_count; i++){
                                if(process_table[i].pid == pid_free){
                                    process_table[i].state = NEW;
                                    printf(GRN"Process %d state returned to NEW.\n"RST, pid_free);
                                    break;
                                }
                            }
                            PAUSE_SCREEN();
                        }
                    } else if(memory_menu_choice == 5){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 4: { // Deadlock Handling
                while(1){
                    int deadlock_choice = deadlock_handling_menu();
                    if(deadlock_choice == 1){ // Request
                        CLEAR_SCREEN(); 
                        display_process_table();
                        printf("Enter PID requesting resources: ");
                        int d_pid; 
                        if (scanf("%d", &d_pid) == 1) {
                            clear_input_buffer();
                            
                            // 1. Find process in table
                            int proc_index = -1;
                            for(int i = 0; i < process_count; i++){
                                if (process_table[i].pid == d_pid){ 
                                    proc_index = i; 
                                    break;
                                }
                            }
                            if (proc_index == -1){ 
                                printf(RED"PID %d not found.\n"RST, d_pid); 
                                char log_msg[100];
                                sprintf(log_msg, "Resource request failed | PID: %d | Reason: Process not found", d_pid);
                                log_event(log_msg);
                                PAUSE_SCREEN();
                                CLEAR_SCREEN();
                                break; 
                            }              

                            // 2. Initialize max need if needed
                            int max_set = 0;
                            for(int j = 0; j < NUM_RESOURCES; j++){
                                if (max_need[proc_index][j] > 0){ 
                                    max_set = 1; 
                                    break;
                                }
                            }
                            if(!max_set){
                                printf("Set maximum need for this process:\n");
                                for(int j = 0; j < NUM_RESOURCES; j++){
                                    printf("Max %s: ", resource_names[j]);
                                    scanf("%d", &max_need[proc_index][j]);
                                }
                            }
                            // 3. Process the actual resource request
                            int request[NUM_RESOURCES];
                            printf("Enter units to request:\n");
                            for(int j = 0; j < NUM_RESOURCES; j++){
                                printf("%s: ", resource_names[j]);
                                scanf("%d", &request[j]);
                            }
                            request_resources(d_pid, request);
                            break;
                        }
                    }else if(deadlock_choice == 2){
                        CLEAR_SCREEN();
                        display_resource_table();
                        PAUSE_SCREEN();
                    }else if(deadlock_choice == 3){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 5: { // File Management / Logs
                while(1){
                    int file_log_choice = file_management_menu();
                    if(file_log_choice == 1){ // View Logs
                        CLEAR_SCREEN();
                        view_log();
                        PAUSE_SCREEN();
                    }else if(file_log_choice == 2){ // Clear Logs
                        clear_log();
                    }else if(file_log_choice == 3){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 6: { // --- Exit Sequence ---
                printf(GRN"\nShutting down Emergency Response Centre OS Simulator...\n"RST);
                log_event("System shutdown by user");
                return 0;
            }
            default: 
                printf("Error.\n");
                PAUSE_SCREEN();
                break;          
        }
    }
    return 0;
}