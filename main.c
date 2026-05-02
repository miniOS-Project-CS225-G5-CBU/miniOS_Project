// #include "process.h"
#include <stdio.h>
#include "menus.h"
#include "deadlock.h"
#include "scheduler.c" // Include the implementation file to access its functions directly
                    // (Temporary for demonstration purposes)

#include "process.c" // Include the implementation file to access its functions directly
                    // (Temporary for demonstration purposes)

#include "file_log.c" // Include the implementation file to access its functions directly
                    // (Temporary for demonstration purposes)
                    
int main(){
    int pid;
    int choice;
    init_logger();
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
                // display_memory_map();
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