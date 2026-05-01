// #include "process.h"
#include <stdio.h>
#include "menus.h"
#include "scheduler_demo.c" // Include the implementation file to access its functions directly
                    // (Temporary for demonstration purposes)

#include "process_demo.c" // Include the implementation file to access its functions directly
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
            case 3:
                //memory_management(); TODO
                break;
            case 4:
                //handle_scheduler(); TODO
                break;
            case 5:
                // file_management(); TODO
                break;
            case 6:
                return 1;
                break;
            default: printf("Unknown Value.");
                break;          
        }
    }
}
