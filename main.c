// #include "process.h"
#include <stdio.h>
#include "menus.h"
#include "deadlock.h"
#include "file_management.h"
#include "scheduler.h"

#include "process.h"

#include "file_log.h"
#include "memory.h"
                    
int main(){
    int pid;
    int choice;
    init_logger();
    init_memory();
    init_paging();
    //init_resources(); Waiting for deadlock handling module
    init_file_management();
    while(1){
        choice = main_menu();

        switch(choice){
            case 1: {
                int process_menu_choice = process_management();
                if(process_menu_choice == 1){
                    system("cls");
                    create_process();
                    break;
                }
                else if(process_menu_choice == 2){
                    printf("Enter PID to suspend: ");
                    if(scanf("%d", &pid) == 1){
                        clear_input_buffer();
                        suspend_process(pid);  
                        system("pause");
                    }
                    break;
                }else if(process_menu_choice == 3){
                    printf("Enter PID to resume: ");
                    if(scanf("%d", &pid) == 1){
                        clear_input_buffer();
                        resume_process(pid);           
                        system("pause");
                    }
                    break;
                }else if(process_menu_choice == 4){
                    printf("Enter PID to terminate: ");
                    if(scanf("%d", &pid) == 1){
                        clear_input_buffer();
                        terminate_process(pid);
                        system("pause");
                    }
                    break;
                }else if(process_menu_choice == 5){
                    system("cls");
                    display_process_table();           
                    break;
                }else if(process_menu_choice == 6){
                    main_menu();
                    break;
                }
                break;
            }
            case 2: {
                int cpu_scheduling_choice = cpu_scheduler_menu();
                if(cpu_scheduling_choice == 1){
                    run_fcfs();
                    // system("pause");
                }else if(cpu_scheduling_choice == 2){
                    run_priority();
                    // system("pause");
                }else if(cpu_scheduling_choice == 3){
                    main_menu();
                }
                break;
            }
            case 3:{
                int memory_menu_choice = memory_management_menu();
                if(memory_menu_choice == 1){
                    int pid_free;
                    printf("Enter PID to free memory: ");
                    if(scanf("%d", &pid_free) == 1){
                        clear_input_buffer();
                        free_memory(pid_free);
                        system("pause");
                    }
                } else if(memory_menu_choice == 2){
                    system("cls");
                    display_memory_map();
                    system("pause");
                } else if(memory_menu_choice == 3){
                    system("cls");
                    get_usage_stats();
                    system("pause");
                } else if(memory_menu_choice == 4){
                    system("cls");
                    printf("Choose Allocation Strategy:\n1. First Fit\n2. Best Fit\n3. Worst Fit\n");
                    int strategy = validateInput(1, 3);
                    set_algorithm((allocStrategies)(strategy - 1));
                    system("pause");
                } else if(memory_menu_choice == 5){
                    // Return to main menu
                }
                break;
            }
            /*case 4:{
                int deadlock_choice = deadlock_handling_menu();
                if(deadlock_choice == 1){
                    printf("Enter PID requesting resources: ");
                    int pid; scanf("%d", &pid);
                    int request[NUM_RESOURCES];
                    printf("Enter units requested for each resource: \n");
                    for(int i = 0; i < NUM_RESOURCES; i++){
                        printf(" %s: ", resource_names[i]);
                        scanf("%d", &request[i]);
                    }
                    request_resources(pid, request);
                }else if(deadlock_choice == 2){
                    display_resource_status();
                }else if(deadlock_choice == 3){
                    main_menu();
                }
                break;
            }*/
            case 5:{
                int file_log_choice = file_log_menu();
                if(file_log_choice == 1){
                    view_log();
                }else if(file_log_choice == 2){
                    clear_log();
                }else if(file_log_choice == 3){
                    main_menu();
                }
                break;
            }
            case 6:{
                printf("Exiting the system. Goodbye!\n");
                log_event("System exited by user.");
                return 0;
                break;
            }
            default: printf("Unknown Value.");
                break;          
        }
    }
}