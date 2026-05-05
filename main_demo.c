// #include "process.h"
#include <stdio.h>
#include "menus.h"
#include "deadlock.h"
#include "file_management.h"
#include "scheduler.h"
#include "process.h"
#include "file_log.h"
#include "memory_demo.h"

int main(){
    int pid;
    int choice;
    init_logger();
    init_memory();
    // init_paging();
    init_resources();
    // init_file_management();
    
    while(1){
        choice = main_menu();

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
                            clear_input_buffer();
                            CLEAR_SCREEN();
                            suspend_process(pid);  
                            PAUSE_SCREEN();
                        }
                    }else if(process_menu_choice == 3){
                        printf("Enter PID to resume: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            CLEAR_SCREEN();
                            resume_process(pid);           
                            PAUSE_SCREEN();
                        }
                    }else if(process_menu_choice == 4){
                        printf("Enter PID to terminate: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            CLEAR_SCREEN();
                            terminate_process(pid);
                            PAUSE_SCREEN();
                        }
                    }else if(process_menu_choice == 5){
                        CLEAR_SCREEN();
                        display_process_table();           
                        PAUSE_SCREEN();
                    }else if(process_menu_choice == 6){
                        break; // Exit to Main Menu
                    }
                }
                break;
            }
            case 2: { // CPU Scheduler
                while(1){
                    int cpu_scheduling_choice = cpu_scheduler_menu();
                    if(cpu_scheduling_choice == 1){
                        CLEAR_SCREEN();
                        run_fcfs();
                        PAUSE_SCREEN();
                    }else if(cpu_scheduling_choice == 2){
                        CLEAR_SCREEN();
                        run_priority();
                        PAUSE_SCREEN();
                    }else if(cpu_scheduling_choice == 3){
                        break; // Exit to Main Menu
                    }
                }
                break;
            }
            case 3: { // Memory Management
                while(1){
                    int memory_menu_choice = my_memory_management_menu();
                    if(memory_menu_choice == 1){
                        CLEAR_SCREEN();
                        display_memory_map();
                    }else if(memory_menu_choice == 2){
                        CLEAR_SCREEN();
                        printf("Choose allocation strategy:\n1. First Fit\n2. Best Fit\n");
                        int strategy_choice = validateInput(1, 2);
                        if(strategy_choice == 1){
                            CLEAR_SCREEN();
                            display_process_table();
                            printf("Enter PID to allocate memory for(First Fit): ");
                            int apid; scanf("%d", &apid);
                            // look up memory_required from process_table
                            int amem = -1;
                            for (int i = 0; i < process_count; i++) {
                                if (process_table[i].pid == apid) {
                                    amem = process_table[i].memory_required;
                                    break;
                                }
                            }
                            if (amem == -1) printf("PID %d not found.\n", apid);
                            else allocate_first_fit(apid, amem);
                            break;
                        } else if(strategy_choice == 2){
                            CLEAR_SCREEN();
                            display_process_table();
                            printf("Enter PID to allocate memory for(Best Fit): ");
                            int bpid; scanf("%d", &bpid);
                            // look up memory_required from process_table
                            int bmem = -1;
                            for (int i = 0; i < process_count; i++) {
                                if (process_table[i].pid == bpid) {
                                    bmem = process_table[i].memory_required;
                                    break;
                                }
                            }
                            if (bmem == -1) printf("PID %d not found.\n", bpid);
                            else allocate_best_fit(bpid, bmem);
                            break; 
                        }
                    }else if(memory_menu_choice == 3){
                        printf("Enter PID to deallocate memory for: ");
                        int dealloc_pid;
                        if(scanf("%d", &dealloc_pid) == 1){
                            clear_input_buffer();
                            deallocate_memory(dealloc_pid);
                            PAUSE_SCREEN();
                        }
                    }else{
                        break; // Exit to Main Menu
                    }
                }
                break;
            }
            case 4: { // Deadlock Handling
                while(1){
                    int deadlock_choice = deadlock_handling_menu();
                    if(deadlock_choice == 1){
                        printf("Enter PID requesting resources: ");
                        int d_pid; 
                        if (scanf("%d", &d_pid) == 1) {
                            
                            // find process index
                            int proc_index = -1;
                            for(int i = 0; i < process_count; i++){
                                if (process_table[i].pid == d_pid){ proc_index = i; break;}
                            }
                            if (proc_index == -1){ printf("PID %d not found.\n"); break; }

                            // set max need if not already set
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

                            // now get the actual request
                            int request[NUM_RESOURCES];
                            printf("Enter units to request:\n");
                            for(int j = 0; j < NUM_RESOURCES; j++){
                                printf("%s: ", resource_names[j]);
                                scanf("%d", &request[j]);
                            }
                            request_resources(d_pid, request);
                            PAUSE_SCREEN();
                            break;
                        }
                    }else if(deadlock_choice == 2){
                        CLEAR_SCREEN();
                        display_resource_table();
                        PAUSE_SCREEN();
                    }else if(deadlock_choice == 3){
                        break; // Exit to Main Menu
                    }
                }
                break;
            }
            case 5: { // File Management / Logs
                while(1){
                    int file_log_choice = file_log_menu();
                    if(file_log_choice == 1){
                        CLEAR_SCREEN();
                        view_log();
                        PAUSE_SCREEN();
                    }else if(file_log_choice == 2){
                        CLEAR_SCREEN();
                        clear_log();
                        PAUSE_SCREEN();
                    }else if(file_log_choice == 3){
                        break; // Exit to Main Menu
                    }
                }
                break;
            }
            case 6: { // Exit
                CLEAR_SCREEN();
                printf("Exiting the system. Goodbye!\n");
                log_event("System exited by user.");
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