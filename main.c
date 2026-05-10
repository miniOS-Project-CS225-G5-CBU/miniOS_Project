// #include "process.h"
#include <stdio.h>
#include "menus.h"             // Menu display and input validation
#include "deadlock.h"          // Deadlock detection (Banker's Algorithm)
#include "file_management.h"   // Simulated File System
#include "scheduler.h"         // CPU Scheduling Algorithms
#include "process.h"           // PCB and Process control
#include "file_log.h"          // Event logging system
#include "memory.h"            // Memory allocation and paging

int main(){
    int pid;    // Temporary storage for Process ID input
    int choice; // Main menu selection

    // --- System Initialization Phase ---
    init_logger();           // Set up the log file (emergency.log)
    init_memory();           // Partition memory and set up linked list
    init_paging();           // Clear all page tables
    //init_resources();      // Optional: Pre-allocate resources for deadlock module
    init_file_management();  // Reset simulated disk space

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
                        printf("Enter PID to suspend: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer(); // Clear any trailing newline chars
                            suspend_process(pid);  
                        }
                    }else if(process_menu_choice == 3){
                        printf("Enter PID to resume: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            resume_process(pid);           
                        }
                    }else if(process_menu_choice == 4){
                        printf("Enter PID to terminate: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            terminate_process(pid);
                        }
                    }else if(process_menu_choice == 5){
                        CLEAR_SCREEN();
                        display_process_table();           
                        PAUSE_SCREEN(); // Keep the table on screen until Enter is pressed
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
                        run_fcfs();
                        PAUSE_SCREEN();
                    }else if(cpu_scheduling_choice == 2){ // Priority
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
                    if(memory_menu_choice == 1){ // Deallocate
                        int pid_free;
                        printf("Enter PID to free memory: ");
                        if(scanf("%d", &pid_free) == 1){
                            clear_input_buffer();
                            free_memory(pid_free);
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
                        CLEAR_SCREEN();
                        printf("Choose Allocation Strategy:\n1. First Fit\n2. Best Fit\n");
                        int strategy = validateInput(1, 3);
                        set_algorithm((allocStrategies)(strategy - 1));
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
                        printf("Enter PID requesting resources: ");
                        int d_pid; 
                        if (scanf("%d", &d_pid) == 1) {
                            
                            // 1. Find process in table
                            int proc_index = -1;
                            for(int i = 0; i < process_count; i++){
                                if (process_table[i].pid == d_pid){ proc_index = i; break;}
                            }
                            if (proc_index == -1){ 
                                printf("PID %d not found.\n", d_pid); 
                                usleep(1000000);
                                CLEAR_SCREEN();
                                break; 
                            }

                            // 2. Initialize max need if needed
                            int max_set = 0;
                            for(int j = 0; j < NUM_RESOURCES; j++){
                                if (max_need[proc_index][j] > 0){ max_set = 1; break;}
                            }
                            if(!max_set){
                                printf("Set maximum need for this process:\n");
                                for(int j = 0; j < NUM_RESOURCES; j++){
                                    printf( "Max %s: ", resource_names[j]);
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
                    if(file_log_choice == 1){ // Create File
                        char file_name[64];
                        int size = 0;
                        printf("Enter file name: ");
                        scanf("%s", file_name);
                        printf("Enter file size KB: ");
                        scanf("%d", &size);
                        create_file(file_name, size);
                    }else if(file_log_choice == 2){ // Delete File
                        char file_name[64];
                        printf("Enter file name to delete: ");
                        scanf("%s", file_name);
                        delete_file(file_name);
                    }else if(file_log_choice == 3){ // List
                        view_files();
                        get_disk_usage();
                        PAUSE_SCREEN();
                    }else if(file_log_choice == 4){ // View Logs
                        view_log();
                        PAUSE_SCREEN();
                    }else if(file_log_choice == 5){ // Clear Logs
                        clear_log();
                    }else if(file_log_choice == 0){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 6: { // --- Exit Sequence ---
                dbzSpinnerLoading(); // Display "Shutting down" animation and exit
                return 0;
            }
            default: 
                printf("Unknown Value.\n");
                PAUSE_SCREEN();
                break;          
        }
    }
    return 0;
}